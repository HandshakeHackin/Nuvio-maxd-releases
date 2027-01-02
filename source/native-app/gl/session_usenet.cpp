// Profile-local Usenet settings. Secrets are never prefilled, synced or logged.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "../ui/i18n.hpp"
#include "session.hpp"
#include <charconv>
namespace sx {
namespace {
bool integer(const std::string &text, int &n) {
  auto s = trim(text);
  auto r = std::from_chars(s.data(), s.data() + s.size(), n);
  return !s.empty() && r.ec == std::errc{} && r.ptr == s.data() + s.size();
}
} // namespace
void Session::usenet_load() {
  usenet_settings_ = profile_dir_.empty()
                         ? usenet::Settings{}
                         : usenet::load(profile_dir_ + "/usenet.json");
  ++usenet_generation_;
  usenet_->configure(usenet_settings_);
}
bool Session::usenet_save(const usenet::Settings &next) {
  if (!profile_ready_ || profile_dir_.empty())
    return false;
  if (!usenet::save(profile_dir_ + "/usenet.json", next)) {
    say(i18n::tr("Could not save Usenet settings."), 7, true);
    return false;
  }
  if (watching && (w_stream_.usenet_source || !w_stream_.nzb_url.empty()))
    watch_stop(false);
  usenet_settings_ = next;
  ++usenet_generation_;
  usenet_->configure(next);
  detail_preparation_cancel();
  next_preparation_cancel();
  stream_result_cache_.clear();
  refresh_settings();
  if (d_open_ && !d_video_id_.empty())
    detail_reload_streams();
  return true;
}
void Session::usenet_menu() {
  const auto generation = usenet_generation_;
  std::vector<std::string> rows{
      i18n::tr("Usenet streaming") + std::string(": ") +
          (usenet_settings_.enabled ? i18n::tr("On") : i18n::tr("Off")),
      i18n::tr("Add NNTP provider"), i18n::tr("Add Newznab indexer"),
      i18n::tr("About Usenet streaming")};
  for (size_t i = 0; i < usenet_settings_.providers.size(); ++i)
    rows.push_back("NNTP " + std::to_string(i + 1) + ": " +
                   usenet_settings_.providers[i].host);
  for (size_t i = 0; i < usenet_settings_.indexers.size(); ++i)
    rows.push_back("Newznab " + std::to_string(i + 1));
  open_dropdown(
      i18n::tr("Usenet streaming"), rows, 0, [this, generation](int choice) {
        if (generation != usenet_generation_)
          return;
        if (choice == 0) {
          auto next = usenet_settings_;
          if (next.enabled) {
            next.enabled = false;
            usenet_save(next);
            usenet_menu();
            return;
          }
          if (next.accepted) {
            next.enabled = true;
            usenet_save(next);
            usenet_menu();
            return;
          }
          open_dropdown(i18n::tr("Usenet uses your own accounts"),
                        {i18n::tr("Cancel"), i18n::tr("Accept and enable")}, 0,
                        [this, generation](int i) {
                          if (i != 1 || generation != usenet_generation_)
                            return;
                          auto next = usenet_settings_;
                          next.accepted = true;
                          next.enabled = true;
                          usenet_save(next);
                          usenet_menu();
                        });
          say(i18n::tr("Use only content you may access. Your PS5 connects "
                       "directly to your provider and indexer. Accounts may "
                       "cost money. Nuvio Max'd supplies no accounts or "
                       "content. Plaintext connections expose credentials. "
                       "Settings stay in this profile."),
              20);
        } else if (choice == 1) {
          if (usenet_settings_.providers.size() >= 8) {
            say(i18n::tr("Up to eight providers or indexers are supported."),
                6);
            return;
          }
          ask_text(
              [this, generation](const auto &value) {
                if (generation != usenet_generation_ || trim(value).empty())
                  return;
                usenet::Provider p;
                p.host = trim(value);
                if (!usenet::valid(p, false)) {
                  say(i18n::tr(
                          "Enter a server hostname without a URL or path."),
                      7, true);
                  return;
                }
                auto next = usenet_settings_;
                next.providers.push_back(p);
                const auto at = next.providers.size() - 1;
                if (usenet_save(next))
                  usenet_provider_menu(at);
              },
              i18n::tr("NNTP server hostname"));
        } else if (choice == 2) {
          if (usenet_settings_.indexers.size() >= 8) {
            say(i18n::tr("Up to eight providers or indexers are supported."),
                6);
            return;
          }
          ask_text(
              [this, generation](const auto &value) {
                if (generation != usenet_generation_ || trim(value).empty())
                  return;
                usenet::Indexer i;
                i.url = trim(value);
                if (!usenet::valid(i, false)) {
                  say(i18n::tr("Enter an HTTP or HTTPS indexer URL without an "
                               "API key or query."),
                      8, true);
                  return;
                }
                auto next = usenet_settings_;
                next.indexers.push_back(i);
                const auto at = next.indexers.size() - 1;
                if (usenet_save(next))
                  usenet_indexer_menu(at);
              },
              i18n::tr("Newznab indexer URL"));
        } else if (choice == 3) {
          say(i18n::tr(
                  "Add your NNTP host, TLS port, username and password, then a "
                  "Newznab URL, API path and key. Enable Usenet to show search "
                  "results on movie and episode pages. This test supports "
                  "direct yEnc videos and stored RAR4/5; compressed or "
                  "password-protected archives are not supported. Playback "
                  "uses a 32 MiB RAM cache, with no video disk reservation."),
              25);
        } else {
          const auto at = size_t(choice - 4);
          if (at < usenet_settings_.providers.size())
            usenet_provider_menu(at);
          else
            usenet_indexer_menu(at - usenet_settings_.providers.size());
        }
      });
}
void Session::usenet_provider_menu(size_t index) {
  if (index >= usenet_settings_.providers.size())
    return;
  const auto p = usenet_settings_.providers[index];
  const int generation = usenet_generation_;
  open_dropdown(
      "NNTP " + std::to_string(index + 1),
      {i18n::tr("Enabled") + std::string(": ") +
           (p.enabled ? i18n::tr("On") : i18n::tr("Off")),
       std::string(i18n::tr("Server")) + ": " + p.host,
       std::string(i18n::tr("Port")) + ": " + std::to_string(p.port),
       "TLS: " + std::string(p.tls ? i18n::tr("On") : i18n::tr("Off")),
       i18n::tr("Set username"), i18n::tr("Set password"),
       std::string(i18n::tr("Priority")) + ": " + std::to_string(p.priority),
       i18n::tr("Test connection"), i18n::tr("Remove provider")},
      0, [this, index, generation, p](int choice) {
        if (generation != usenet_generation_ ||
            index >= usenet_settings_.providers.size())
          return;
        auto next = usenet_settings_;
        auto &target = next.providers[index];
        if (choice == 0) {
          target.enabled = !target.enabled;
          if (usenet_save(next))
            usenet_provider_menu(index);
        } else if (choice == 3) {
          if (p.tls) {
            open_dropdown(i18n::tr("Plaintext NNTP exposes credentials"),
                          {i18n::tr("Keep TLS"), i18n::tr("Use plaintext")}, 0,
                          [this, index, generation](int i) {
                            if (i != 1 || generation != usenet_generation_)
                              return;
                            auto n = usenet_settings_;
                            n.providers[index].tls = false;
                            n.providers[index].password.clear();
                            if (usenet_save(n))
                              usenet_provider_menu(index);
                          });
          } else {
            target.tls = true;
            target.password.clear();
            if (usenet_save(next))
              usenet_provider_menu(index);
          }
        } else if (choice == 1 || choice == 2 || choice == 4 || choice == 5 ||
                   choice == 6) {
          const std::string title =
              choice == 1   ? i18n::tr("NNTP server hostname")
              : choice == 2 ? std::string(i18n::tr("Port"))
              : choice == 4 ? i18n::tr("Username")
              : choice == 5 ? i18n::tr("Password")
                            : i18n::tr("Priority (1 to 100)");
          ask_text(
              [this, index, generation, choice](const auto &value) {
                if (generation != usenet_generation_ || value.empty())
                  return;
                auto n = usenet_settings_;
                auto &v = n.providers[index];
                if (choice == 1) {
                  v.host = trim(value);
                  v.password.clear();
                } else if (choice == 2) {
                  if (!integer(value, v.port))
                    return;
                  v.password.clear();
                } else if (choice == 4) {
                  v.user = trim(value);
                  v.password.clear();
                } else if (choice == 5)
                  v.password = value;
                else if (!integer(value, v.priority))
                  return;
                if (!usenet::valid(v, false)) {
                  say(i18n::tr("Invalid Usenet provider settings."), 7, true);
                  return;
                }
                if (usenet_save(n))
                  usenet_provider_menu(index);
              },
              title, choice == 4 || choice == 5);
        } else if (choice == 7) {
          say(i18n::tr("Checking Usenet connection..."));
          const auto service = usenet_;
          bg<std::string>([service, p] { return service->test(p); },
                          [this, generation](auto &error) {
                            if (generation != usenet_generation_)
                              return;
                            say(error.empty()
                                    ? i18n::tr("Usenet connection succeeded.")
                                    : error,
                                8, !error.empty());
                          });
        } else if (choice == 8) {
          open_dropdown(i18n::tr("Remove provider?"),
                        {i18n::tr("Keep"), i18n::tr("Remove")}, 0,
                        [this, index, generation](int i) {
                          if (i != 1 || generation != usenet_generation_)
                            return;
                          auto n = usenet_settings_;
                          n.providers.erase(n.providers.begin() + index);
                          if (usenet_save(n))
                            usenet_menu();
                        });
        }
      });
}
void Session::usenet_indexer_menu(size_t index) {
  if (index >= usenet_settings_.indexers.size())
    return;
  const auto p = usenet_settings_.indexers[index];
  const int generation = usenet_generation_;
  open_dropdown(
      "Newznab " + std::to_string(index + 1),
      {i18n::tr("Enabled") + std::string(": ") +
           (p.enabled ? i18n::tr("On") : i18n::tr("Off")),
       i18n::tr("Set indexer URL"),
       std::string(i18n::tr("API path")) + ": " + p.path,
       i18n::tr("Set API key"),
       std::string(i18n::tr("Priority")) + ": " + std::to_string(p.priority),
       i18n::tr("Test connection"), i18n::tr("Remove indexer")},
      0, [this, index, generation, p](int choice) {
        if (generation != usenet_generation_ ||
            index >= usenet_settings_.indexers.size())
          return;
        auto next = usenet_settings_;
        auto &target = next.indexers[index];
        if (choice == 0) {
          target.enabled = !target.enabled;
          if (usenet_save(next))
            usenet_indexer_menu(index);
        } else if (choice >= 1 && choice <= 4) {
          const std::string title =
              choice == 1   ? i18n::tr("Newznab indexer URL")
              : choice == 2 ? std::string(i18n::tr("API path"))
              : choice == 3 ? i18n::tr("API key")
                            : i18n::tr("Priority (1 to 100)");
          ask_text(
              [this, index, generation, choice](const auto &value) {
                if (generation != usenet_generation_ || value.empty())
                  return;
                auto n = usenet_settings_;
                auto &i = n.indexers[index];
                if (choice == 1) {
                  i.url = trim(value);
                  i.key.clear();
                } else if (choice == 2) {
                  i.path = trim(value);
                  i.key.clear();
                } else if (choice == 3)
                  i.key = trim(value);
                else if (!integer(value, i.priority))
                  return;
                if (!usenet::valid(i, false)) {
                  say(i18n::tr("Invalid Newznab indexer settings."), 7, true);
                  return;
                }
                if (usenet_save(n))
                  usenet_indexer_menu(index);
              },
              title, choice == 3);
        } else if (choice == 5) {
          say(i18n::tr("Checking Usenet connection..."));
          const auto service = usenet_;
          bg<std::string>([service, p] { return service->test(p); },
                          [this, generation](auto &error) {
                            if (generation != usenet_generation_)
                              return;
                            say(error.empty()
                                    ? i18n::tr("Usenet connection succeeded.")
                                    : error,
                                8, !error.empty());
                          });
        } else if (choice == 6) {
          open_dropdown(i18n::tr("Remove indexer?"),
                        {i18n::tr("Keep"), i18n::tr("Remove")}, 0,
                        [this, index, generation](int i) {
                          if (i != 1 || generation != usenet_generation_)
                            return;
                          auto n = usenet_settings_;
                          n.indexers.erase(n.indexers.begin() + index);
                          if (usenet_save(n))
                            usenet_menu();
                        });
        }
      });
}
} // namespace sx
