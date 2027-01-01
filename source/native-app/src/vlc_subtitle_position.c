// Live subtitle positioning for the pinned static VLC integration.
// Uses held input/vout references; no private struct layout or runtime lookup.
// API references: VideoLAN VLC 3.0.24 lib/video.c and video_output/vout_intf.c.
// SPDX-License-Identifier: GPL-3.0-or-later
#ifdef NUVIO_TEST_VLC_SUBTITLE_BOUNDARY
#include "vlc_subtitle_position_boundary.h"
#else
#ifdef HAVE_CONFIG_H
#include "config.h"
#endif
#include <vlc_common.h>
#include <vlc_input.h>
#include <vlc_variables.h>
#include <vlc_vout.h>
#include "libvlc_internal.h"
#include "media_player_internal.h"
#endif
#include <stdlib.h>
int nuvio_vlc_set_subtitle_margin(libvlc_media_player_t* player,int margin) {
 if(!player || margin < -216 || margin > 216)return -1;
 if(!var_Type(player,"sub-margin"))var_Create(player,"sub-margin",VLC_VAR_INTEGER|VLC_VAR_DOINHERIT);
 var_SetInteger(player,"sub-margin",margin);
 input_thread_t* input=libvlc_get_input_thread(player);
 if(!input)return -1;
 if(!var_Type(input,"sub-margin"))var_Create(input,"sub-margin",VLC_VAR_INTEGER|VLC_VAR_DOINHERIT);
 var_SetInteger(input,"sub-margin",margin);
 vout_thread_t** outputs=NULL;size_t count=0;
 const int result=input_Control(input,INPUT_GET_VOUTS,&outputs,&count);
 vlc_object_release(input);
 if(result!=0)return -1;
 for(size_t n=0;n<count;++n) {
  var_SetInteger(outputs[n],"sub-margin",margin);
  vlc_object_release(outputs[n]);
 }
 free(outputs);
 return count?0:-1;
}
