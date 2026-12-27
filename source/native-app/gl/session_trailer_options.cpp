// Official public trailer link fallback; never exports a stream URL or token.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "session.hpp"
#include "trailers.h"
#include "qrcodegen.h"
namespace sx {
bool Session::detail_trailer_unavailable(const std::string& youtube_id){
 const auto url=trailers::youtube_watch_url(youtube_id);
 if(url.empty()||!profile_ready_||!d_open_||watching||resuming_||sign_in_open)return false;
 const auto generation=d_meta_gen_;const auto profile=profile_generation_;const auto cancel=d_cancel_;
 open_dropdown(i18n::tr("Trailer options"),{i18n::tr("Watch on phone"),i18n::tr("Choose another trailer"),i18n::tr("Cancel")},0,[this,generation,profile,cancel,url](int pick){
  if(!profile_ready_||!d_open_||watching||resuming_||sign_in_open||generation!=d_meta_gen_||profile!=profile_generation_||*cancel)return;
  if(pick==1){detail_trailers();return;}
  if(pick!=0)return;
  SignInState state;state.link_only=true;state.title=i18n::tr("Watch trailer");state.cancel_label=i18n::tr("Close");state.link=url;
  uint8_t temp[qrcodegen_BUFFER_LEN_MAX],qr[qrcodegen_BUFFER_LEN_MAX];
  if(!qrcodegen_encodeText(url.c_str(),temp,qr,qrcodegen_Ecc_MEDIUM,1,20,qrcodegen_Mask_AUTO,true)){
   say(i18n::tr("Could not create the trailer QR code."),7,true);return;
  }
  state.qr_size=qrcodegen_getSize(qr);state.qr_modules.resize(state.qr_size*state.qr_size);
  for(int y=0;y<state.qr_size;++y)for(int x=0;x<state.qr_size;++x)state.qr_modules[y*state.qr_size+x]=qrcodegen_getModule(qr,x,y);
  sign_in=std::move(state);sign_in_open=true;
 });
 dropdown.wide=true;dropdown.message=i18n::tr("YouTube playback is unavailable for this trailer on PS5. Scan the official link on your phone, or choose another trailer.");
 return true;
}
}
