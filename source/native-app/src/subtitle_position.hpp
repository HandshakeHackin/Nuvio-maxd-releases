// Shared 1080-line subtitle offsets. Default preserves the authored layout.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
namespace subtitle_position {
inline constexpr int default_index=2;
inline constexpr std::array<const char*,5> labels{"Lowest","Lower","Default","Higher","Highest"};
inline constexpr std::array<int,5> offsets{86,54,0,-54,-108};
inline constexpr int normalize(int value){return value>=0 && value<int(offsets.size())?value:default_index;}
inline constexpr int offset(int value){return offsets[normalize(value)];}
inline int translation(int64_t top,int64_t bottom,int position,int height=1080) {
 if(normalize(position)==default_index || height<48 || height>8192 || top>bottom || top < -int64_t(height) || bottom > int64_t(height)*2)return 0;
 const auto lo=24ll-top,hi=static_cast<long long>(height)-24-bottom;
 if(lo>hi)return 0;
 return int(std::clamp(static_cast<long long>(offset(position)),lo,hi));
}
inline float baseline(float original,float raise,float size,int position,int height=1080) {
 if(!std::isfinite(original)||!std::isfinite(raise)||!std::isfinite(size)||height<48)return 0;
 return std::clamp(original+float(offset(position))-raise,std::max(24.0f,size),
                   std::max(std::max(24.0f,size),float(height)-24.0f-size*.25f));
}
inline constexpr int vlc_margin(int value){return -offset(value);}
}
