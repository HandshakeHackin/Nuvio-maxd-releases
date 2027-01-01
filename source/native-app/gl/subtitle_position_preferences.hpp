// Subtitle position is private profile state; it never migrates from a global setting.
#pragma once
#include "../src/subtitle_position.hpp"
#include "json.hpp"
namespace subtitle_position {
inline int load(const nlohmann::json& settings) {
 const auto i=settings.find("subtitle_position");
 if(i==settings.end() || !i->is_number_integer() || *i<0 || *i>=int(offsets.size()))return default_index;
 return i->get<int>();
}
inline void save(nlohmann::json& settings,int position) {settings["subtitle_position"]=normalize(position);}
}
