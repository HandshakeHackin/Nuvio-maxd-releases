// SPDX-License-Identifier: GPL-3.0-or-later
#include "i18n.hpp"
#include "providers.h"
#include "session.hpp"
#include <algorithm>
#include <ctime>
namespace sx {
bool Session::picker_prepare() {
  if (!profile_ready_ || !picker_content.has_pick || picker_content.busy ||
      page_ != Page::pick_for_me)
    return false;
  if (picker_filters_.unwatched)
    for (const auto &alias : picker_result_.aliases)
      if (watched_.count(alias)) {
        picker_content.has_pick = false;
        picker_content.status =
            i18n::tr("This movie is now marked watched. Pick again.");
        changed_ |= kPicker;
        return false;
      }
  detail_seed_ = picker_result_.item;
  return true;
}
void Session::picker_cancel() {
  if (picker_cancel_)
    picker_cancel_->store(true);
  ++picker_generation_;
  picker_content.busy = false;
}
void Session::picker_clear() {
  picker_cancel();
  picker_filters_ = {};
  picker_sources_.clear();
  picker_source_ = 0;
  picker_recent_.clear();
  picker_result_ = {};
  picker_content = {};
  changed_ |= kPicker;
}
void Session::picker_build() {
  const auto &f = picker_filters_;
  picker_content.filters = {
      {i18n::tr("Movie source"),
       picker_sources_.empty() ? i18n::tr("Discover")
                               : picker_sources_[size_t(picker_source_)].label},
      {i18n::tr("Genre"), i18n::tr(movie_picker::genres[f.genre].name)},
      {i18n::tr("Era"), i18n::tr(movie_picker::eras[f.era])},
      {i18n::tr("Maximum age rating (US)"),
       movie_picker::ratings[f.rating] == std::string("Any rating")
           ? i18n::tr("Any rating")
           : movie_picker::ratings[f.rating]},
      {i18n::tr("Skip known watched movies"),
       i18n::tr(f.unwatched ? "On" : "Off")}};
  changed_ |= kPicker;
}
void Session::picker_enter() {
  if (!profile_ready_) {
    picker_build();
    picker_content.status = i18n::tr("Choose a profile first.");
    changed_ |= kPicker;
    return;
  }
  const auto old_source =
      picker_source_ >= 0 && picker_source_ < int(picker_sources_.size())
          ? picker_sources_[size_t(picker_source_)]
          : PickerSource{};
  picker_cancel();
  picker_sources_.clear();
  picker_sources_.push_back({i18n::tr("Discover"), {}, true, false});
  picker_sources_.push_back({i18n::tr("My movie library"), {}, false, true});
  for (const auto &a : addons_)
    for (const auto &c : a->catalogs) {
      if (picker_sources_.size() >= 82)
        break;
      if (c.type != "movie" || c.requires_other_than(""))
        continue;
      PickerSource source;
      source.label = a->name + " / " + (c.name.empty() ? c.id : c.name);
      if (source.label.size() > 240) {
        auto limit = size_t(240);
        while (limit &&
               (static_cast<unsigned char>(source.label[limit]) & 0xc0) == 0x80)
          --limit;
        source.label.resize(limit);
      }
      if (c.extra("skip")) {
        const auto skip = 100 * (1 + (now_epoch_ms() / 1000) % 10);
        source.urls.push_back(a->resource_url("catalog", c.type, c.id,
                                              "skip=" + std::to_string(skip)));
      }
      source.urls.push_back(a->resource_url("catalog", c.type, c.id));
      picker_sources_.push_back(std::move(source));
    }
  picker_source_ = 0;
  for (size_t n = 0; n < picker_sources_.size(); ++n) {
    const auto &next = picker_sources_[n];
    if ((old_source.library && next.library) ||
        (!old_source.urls.empty() && !next.urls.empty() &&
         old_source.urls.back() == next.urls.back())) {
      picker_source_ = int(n);
      break;
    }
  }

  if (picker_content.has_pick && picker_filters_.unwatched)
    for (const auto &alias : picker_result_.aliases)
      if (watched_.count(alias)) {
        picker_content.has_pick = false;
        picker_result_ = {};
        break;
      }
  if (!picker_content.has_pick)
    picker_content.status =
        i18n::tr("Choose a source and filters, then pick a movie. Watched "
                 "filtering uses this profile's known history.");
  picker_build();
}
void Session::picker_activate(int index) {
  if (!profile_ready_ || page_ != Page::pick_for_me)
    return;
  if (index == 5) {
    if (picker_content.busy) {
      picker_cancel();
      picker_content.status = i18n::tr("Movie pick cancelled.");
      changed_ |= kPicker;
    } else
      picker_pick();
    return;
  }
  if (index == 7) {
    picker_cancel();
    const auto before = picker_filters_;
    const int old_source = picker_source_;
    picker_filters_ = {};
    picker_source_ = 0;
    if (!picker_save_filter(before)) {
      picker_source_ = old_source;
      picker_build();
      return;
    }
    picker_recent_.clear();
    picker_content = {};
    picker_enter();
    return;
  }
  if (index == 6 || index < 0 || index > 4)
    return;
  if (index == 4) {
    picker_cancel();
    const auto before = picker_filters_;
    picker_filters_.unwatched = !picker_filters_.unwatched;
    picker_save_filter(before);
    return;
  }
  if (index == 0)
    picker_enter();
  std::vector<std::string> values;
  int selected = 0;
  if (index == 0) {
    for (const auto &source : picker_sources_)
      values.push_back(source.label);
    selected = picker_source_;
  }
  if (index == 1) {
    for (const auto &g : movie_picker::genres)
      values.push_back(i18n::tr(g.name));
    selected = picker_filters_.genre;
  }
  if (index == 2) {
    for (const auto era : movie_picker::eras)
      values.push_back(i18n::tr(era));
    selected = picker_filters_.era;
  }
  if (index == 3) {
    for (const auto rating : movie_picker::ratings)
      values.push_back(i18n::tr(rating));
    selected = picker_filters_.rating;
  }
  const auto profile = profile_generation_, request = picker_generation_;
  const auto title = picker_content.filters[size_t(index)].label;
  open_dropdown(
      title, values, selected, [this, index, profile, request](int choice) {
        if (profile != profile_generation_ || request != picker_generation_ ||
            !profile_ready_ || page_ != Page::pick_for_me || choice < 0)
          return;
        auto before = picker_filters_;
        const int source_before = picker_source_;
        picker_cancel();
        if (index == 0 && choice < int(picker_sources_.size()))
          picker_source_ = choice;
        else if (index == 1 && choice < int(std::size(movie_picker::genres)))
          picker_filters_.genre = choice;
        else if (index == 2 && choice < int(std::size(movie_picker::eras)))
          picker_filters_.era = choice;
        else if (index == 3 && choice < int(std::size(movie_picker::ratings)))
          picker_filters_.rating = choice;
        else
          return;
        if (!picker_save_filter(before))
          picker_source_ = source_before;
        picker_build();
      });
}
bool Session::picker_save_filter(const movie_picker::Filters &before) {
  save_profile_settings();
  json stored;
  if (!load_json(profile_dir_ + "/profile-settings.json", stored) ||
      movie_picker::save(movie_picker::load(jobj(stored, "movie_picker"))) !=
          movie_picker::save(picker_filters_)) {
    picker_filters_ = before;
    say(i18n::tr("Could not save movie filters. Try again."), 7, true);
    picker_build();
    return false;
  }
  picker_result_ = {};
  picker_content.has_pick = false;
  picker_content.status = i18n::tr("Filters updated. Pick a movie when ready.");
  picker_build();
  return true;
}
void Session::picker_pick() {
  if (!profile_ready_ || watching || resuming_ || page_ != Page::pick_for_me ||
      picker_content.busy)
    return;
  if (picker_sources_.empty())
    picker_enter();
  if (picker_sources_.empty())
    return;
  if (picker_sources_[size_t(picker_source_)].library && signed_in() &&
      !library_loaded_) {
    if (!library_loading_)
      load_library();
    picker_content.status =
        i18n::tr("Your movie library is still loading. Try again shortly.");
    changed_ |= kPicker;
    return;
  }
  picker_cancel();
  const auto cancel = std::make_shared<std::atomic<bool>>(false);
  picker_cancel_ = cancel;
  const auto profile = profile_generation_, generation = picker_generation_;
  movie_picker::Request request;
  request.filters = picker_filters_;
  request.watched = watched_;
  request.recent = picker_recent_;
  request.language = i18n::metadata_language();
  request.seed =
      uint64_t(now_epoch_ms()) ^ (uint64_t(generation) * 0x9e3779b97f4a7c15ULL);
  std::time_t now = std::time(nullptr);
  std::tm utc{};
  gmtime_r(&now, &utc);
  char date[11];
  std::strftime(date, sizeof(date), "%Y-%m-%d", &utc);
  request.today = date;
  const auto &source = picker_sources_[size_t(picker_source_)];
  request.discover = source.discover;
  request.catalog_urls = source.urls;
  if (source.library) {
    std::vector<std::pair<const std::string *, const json *>> rows;
    size_t inspected = 0;
    for (const auto &[id, li] : library_) {
      if (++inspected > 10000)
        break;
      if (!jbool(li, "removed") && !jbool(li, "temp") &&
          jstr(li, "type") == "movie")
        rows.push_back({&id, &li});
    }
    for (auto n : movie_picker::sample_indices(rows.size(), request.seed)) {
      const auto &[id, row] = rows[n];
      const auto &li = *row;
      Item i;
      i.id = *id;
      i.type = "movie";
      i.name = jstr(li, "name");
      i.poster = jstr(li, "poster");
      i.release_info = jstr(li, "year");
      apply_meta(i);
      request.library.push_back(std::move(i));
    }
    if (!signed_in() && request.library.empty()) {
      std::vector<std::pair<const std::string *, const Progress *>> guest;
      inspected = 0;
      for (const auto &[id, p] : progress_) {
        if (++inspected > 10000)
          break;
        if (p.type == "movie")
          guest.push_back({&id, &p});
      }
      for (auto n : movie_picker::sample_indices(guest.size(), request.seed)) {
        const auto &[id, row] = guest[n];
        Item i;
        i.id = *id;
        i.type = "movie";
        i.name = row->name;
        i.poster = row->poster;
        apply_meta(i);
        request.library.push_back(std::move(i));
      }
    }
  }
  picker_content.busy = true;
  picker_content.has_pick = false;
  picker_result_ = {};
  picker_content.status = i18n::tr("Finding your next movie...");
  changed_ |= kPicker;
  bg<movie_picker::Result>(
      [request = std::move(request), cancel] {
        return movie_picker::choose(request, providers::movie_metadata,
                                    cancel.get());
      },
      [this, profile, generation, cancel](auto &result) {
        if (profile != profile_generation_ ||
            generation != picker_generation_ || cancel->load() ||
            !profile_ready_ || page_ != Page::pick_for_me)
          return;
        picker_content.busy = false;
        if (result.selected && picker_filters_.unwatched)
          for (const auto &alias : result.aliases)
            if (watched_.count(alias)) {
              result.selected = false;
              result.error = "History changed while choosing. Pick again.";
              break;
            }
        if (!result.selected) {
          picker_content.status = i18n::tr(result.error.c_str());
          changed_ |= kPicker;
          return;
        }
        picker_result_ = result;
        for (const auto &alias : result.aliases)
          picker_recent_.insert(alias);
        if (picker_recent_.size() > 100) {
          picker_recent_.clear();
          picker_recent_.insert(result.aliases.begin(), result.aliases.end());
        }
        picker_content.movie = make_title(result.item, false);
        picker_content.movie.certification =
            result.rating.empty() ? "" : "US " + result.rating;
        picker_content.has_pick = true;
        picker_content.status = i18n::tr(
            result.broadened ? "Broadened the score and vote-count range. Your "
                               "other filters stayed the same."
                             : "View the movie to choose a source, or pick "
                               "again. Availability depends on your addons.");
        art_dirty_ = true;
        changed_ |= kPicker;
      },
      false);
}
} // namespace sx
