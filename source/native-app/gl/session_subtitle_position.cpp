// Private, live subtitle-position preference with profile/playback guards.
#include "session.hpp"
#include "subtitle_position_preferences.hpp"
namespace sx {
bool Session::subtitle_position_save(int position) {
 if(!profile_ready_ || profile_dir_.empty() || position!=subtitle_position::normalize(position))return false;
 const int before=prefs_.subtitle_style.position;
 prefs_.subtitle_style.position=position;
 save_profile_settings();
 json persisted;
 if(!load_json(profile_dir_+"/profile-settings.json",persisted) ||
    !persisted.contains("subtitle_position") || subtitle_position::load(persisted)!=position) {
  prefs_.subtitle_style.position=before;
  say(i18n::tr("Could not save subtitle position."),8,true);
  refresh_settings();return false;
 }
 playing.subtitle_style=prefs_.subtitle_style;
 refresh_settings();return true;
}
void Session::subtitle_position_menu(bool in_player) {
 if(!profile_ready_ || (in_player&&!watching))return;
 const auto profile=profile_generation_;const int generation=w_gen_;
 std::vector<std::string> labels;for(const auto* label:subtitle_position::labels)labels.emplace_back(i18n::tr(label));
 open_dropdown(i18n::tr("Subtitle position"),labels,subtitle_position::normalize(prefs_.subtitle_style.position),
  [this,profile,generation,in_player](int value) {
   if(!profile_ready_ || profile!=profile_generation_ || (in_player&&(!watching||generation!=w_gen_)))return;
   if(value<0 || value>=int(subtitle_position::labels.size()))return;
   if(subtitle_position_save(value) && in_player)watch_style();
  });
 dropdown.message=i18n::tr("Move subtitles lower or higher. Saved for this profile.");
}
}
