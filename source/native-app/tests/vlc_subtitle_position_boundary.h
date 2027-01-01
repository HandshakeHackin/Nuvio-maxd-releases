#pragma once
#include <stddef.h>
#include <stdint.h>
typedef struct position_object {int known,margin,creates,releases;} position_object;
typedef position_object libvlc_media_player_t;
typedef position_object input_thread_t;
typedef position_object vout_thread_t;
#define VLC_VAR_INTEGER 1
#define VLC_VAR_DOINHERIT 2
#define INPUT_GET_VOUTS 9
#ifdef __cplusplus
extern "C" {
#endif
int var_Type(void*,const char*);
int var_Create(void*,const char*,int);
int var_SetInteger(void*,const char*,int64_t);
input_thread_t* libvlc_get_input_thread(libvlc_media_player_t*);
int input_Control(input_thread_t*,int,...);
void vlc_object_release(void*);
int nuvio_vlc_set_subtitle_margin(libvlc_media_player_t*,int);
#ifdef __cplusplus
}
#endif
