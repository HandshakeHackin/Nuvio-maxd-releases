#include "pcm_out.h"
#include "packet_storage.h"
#include "subtitle_renderer.h"
#include "subtitles.h"
#include "util.h"
#include <functional>
#include <stdexcept>
void require(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
template<class F> void test(const char* name,F f) { f(); std::printf("Playback quality: %s passed\n",name); }
extern "C" {
#include <libavcodec/avcodec.h>
}
#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <chrono>
#include <cstdio>
#include <cmath>
#include <fstream>
#include <unistd.h>
static std::atomic<int> mode{0},format_seen{-1},submitted{0};
static std::atomic<bool> nonzero{false};
extern "C" int sceAudioOutInit(){return 0;}
extern "C" int sceAudioOutOpen(int,int,int,unsigned frames,unsigned rate,unsigned format) {
    require(frames==256 && rate==48000,"audio grain/rate changed");
    format_seen=format; return mode==1 && format!=1 ? -1 : 42;
}
extern "C" int sceAudioOutOutput(int,const void* data) {
    if(data) { const auto* p=static_cast<const unsigned char*>(data); for(int i=0;i<256*4;++i) if(p[i]) nonzero=true; ++submitted; }
    std::this_thread::sleep_for(std::chrono::milliseconds(5)); return 0;
}
extern "C" int sceAudioOutClose(int){return 0;}
static void wait_for(const std::function<bool()>& f) {
    for(int i=0;i<200 && !f();++i) std::this_thread::sleep_for(std::chrono::milliseconds(2));
    require(f(),"audio worker did not advance");
}
#ifdef NUVIO_SUBTITLE_TEST_HOOK
static std::atomic<bool> hold_subtitle_render{false},subtitle_render_entered{false},release_subtitle_render{false};
void subtitle_render_test_boundary() {
    if(!hold_subtitle_render)return;
    subtitle_render_entered=true;
    while(!release_subtitle_render)std::this_thread::sleep_for(std::chrono::milliseconds(1));
}
#endif
int main(int argc,char** argv) try {
    require(argc==2,"font dir missing");
#ifdef NUVIO_SUBTITLE_TEST_HOOK
    test("subtitle packets do not block behind libass rendering",[&]{
        SubtitleRenderer renderer;renderer.configure(argv[1]);
        auto* par=avcodec_parameters_alloc();par->codec_id=AV_CODEC_ID_ASS;renderer.add_track(0,par,"eng");avcodec_parameters_free(&par);
        hold_subtitle_render=true;release_subtitle_render=false;subtitle_render_entered=false;
        std::thread render([&]{renderer.render(0,1,1920,1080,1,0);});
        wait_for([]{return subtitle_render_entered.load();});
        std::atomic<bool> ingested{false};
        std::thread ingest([&]{AVPacket p{};std::string text="0,0,Default,,0,0,0,,Reader remains responsive";p.data=reinterpret_cast<uint8_t*>(text.data());p.size=int(text.size());renderer.packet(0,&p,0,5,nullptr);ingested=true;});
        for(int i=0;i<1000 && !ingested;++i)std::this_thread::sleep_for(std::chrono::milliseconds(2));
        const bool independent=ingested;
        release_subtitle_render=true;render.join();ingest.join();hold_subtitle_render=false;
        require(independent,"subtitle render mutex blocked the media reader");
        renderer.seek();renderer.render(0,1,1920,1080,1,0);
    });
#endif
    test("surround negotiates S16 PCM, consumes media samples, and holds during pause",[]{
        PcmOut out; require(out.open(true),"audio open failed");
        require(out.channels()==8 && !out.floating_point() && format_seen==2,"S16 surround not selected");
        std::vector<int16_t> pcm(2048*8,8192); require(out.queue(pcm.data(),pcm.size()*2),"queue rejected PCM");
        require(out.played_frames()==0,"paused audio clock advanced"); out.pause(false);
        wait_for([&]{return out.played_frames()>=1024;}); out.pause(true);
        std::this_thread::sleep_for(std::chrono::milliseconds(10)); auto held=out.played_frames();
        std::this_thread::sleep_for(std::chrono::milliseconds(20)); require(out.played_frames()==held,"pause clock advanced");
        out.clear(); require(out.played_frames()==0 && out.queued_bytes()==0,"seek did not reset PCM epoch");
        require(nonzero,"audio submitted silence instead of PCM"); out.close();
    });
    test("refused surround/float output falls back to stereo S16",[]{
        mode=1; PcmOut out; require(out.open(true),"fallback failed");
        require(out.channels()==2 && !out.floating_point() && format_seen==1,"fallback format incorrect"); out.close(); mode=0;
    });
    test("fixed PCM ring wraps and rejects overflow without discarding samples",[]{
        PcmOut out; require(out.open(false),"stereo open failed");
        std::vector<uint8_t> pcm(PcmOut::kRate*out.bytes_per_frame()*2,7);
        require(out.queue(pcm.data(),pcm.size()),"capacity refused"); require(!out.queue(pcm.data(),8),"overflow grew ring");
        out.pause(false); wait_for([&]{return out.played_frames()>=1024;}); out.pause(true);
        require(out.queue(pcm.data(),512*out.bytes_per_frame()),"wrapped ring refused available space"); out.close();
    });
    test("packet slab preserves codec references across flush and destruction",[]{
        AVPacket* p=av_packet_alloc(); av_new_packet(p,800); memset(p->data,0x4a,800); p->pts=123; p->flags=AV_PKT_FLAG_KEY;
        AVPacket* held=av_packet_alloc();
        {
            PacketStorage pool(1024); require(pool.store(p),"packet not pooled");
            require(p->pts==123 && p->flags==AV_PKT_FLAG_KEY,"packet metadata changed");
            for(int i=0;i<AV_INPUT_BUFFER_PADDING_SIZE;++i) require(p->data[800+i]==0,"decoder padding missing");
            av_packet_ref(held,p); av_packet_unref(p); av_new_packet(p,800); memset(p->data,1,800);
            require(!pool.store(p),"live codec reference overwritten"); require(held->data[0]==0x4a,"live packet changed");
        }
        require(held->data[799]==0x4a,"slab freed before codec reference"); av_packet_free(&held); av_packet_free(&p);
    });
    test("packet slab reuses coalesced free blocks and preserves fallback data",[]{
        PacketStorage pool(4096);
        AVPacket *a=av_packet_alloc(),*b=av_packet_alloc(); av_new_packet(a,1000); av_new_packet(b,1000);
        require(pool.store(a)&&pool.store(b),"initial slab packets refused"); av_packet_unref(a); av_packet_unref(b);
        av_new_packet(a,3000); require(pool.store(a),"released regions were not coalesced"); av_packet_free(&a); av_packet_free(&b);
    });
    test("automatic subtitles wait for embedded metadata and preserve manual choices",[]{
        std::vector<SubtitleCandidate> tracks={{false,"eng",false,false,false},{true,"eng",true,false,false}};
        require(default_subtitle(tracks,{"eng"},false,false)==-1,"addon won before file metadata");
        require(default_subtitle(tracks,{"eng"},true,false)==1,"matching embedded track did not win");
        require(default_subtitle(tracks,{"eng"},true,true)==-1,"manual choice or Off was overwritten");
    });
    test("embedded source priority respects preferred languages and addon fallback",[]{
        std::vector<SubtitleCandidate> tracks={{false,"eng",false,false,false},{true,"ell",false,false,false}};
        require(default_subtitle(tracks,{"eng","ell"},true,false)==1,"embedded preferred-language fallback lost to addon");
        require(default_subtitle(tracks,{"eng"},true,false)==0,"matching addon fallback ignored");
        require(default_subtitle(tracks,{"fra"},true,false)==-1,"random foreign subtitle selected");
        require(default_subtitle(tracks,{},true,false)==-1,"no-language preference selected a random track");
    });
    test("embedded caption roles prefer full default tracks and handle untagged defaults",[]{
        std::vector<SubtitleCandidate> tracks={{true,"eng",true,true,false},{true,"eng",false,false,false},{true,"eng",true,false,false}};
        require(default_subtitle(tracks,{"eng"},true,false)==2,"full default caption track not selected");
        tracks={{true,"spa",true,false,false},{true,"und",true,false,false}};
        require(default_subtitle(tracks,{"eng"},true,false)==1,"file-declared untagged default ignored");
        tracks.push_back({false,"eng",false,false,false});
        require(default_subtitle(tracks,{"eng"},true,false)==1,"declared file default lost to addon");
        tracks.pop_back();
        tracks[1].is_default=false;
        require(default_subtitle(tracks,{"eng"},true,false)==-1,"untagged non-default track guessed");
    });
    test("multilingual embedded subtitle bursts preserve the current cue",[&]{
        SubtitleRenderer renderer; renderer.configure(argv[1]);
        auto* par=avcodec_parameters_alloc(); par->codec_id=AV_CODEC_ID_SUBRIP;
        for(int id=0;id<24;++id) renderer.add_track(id,par,"eng");
        avcodec_parameters_free(&par);
        // Matroska can deliver many languages together during read-ahead or a
        // seek. The first currently visible cue must survive later packets.
        for(int cue=0;cue<20;++cue) for(int id=0;id<24;++id) {
            std::string text=std::to_string(cue)+",0,Default,,0,0,0,,Embedded caption";
            AVSubtitleRect rect{}; rect.type=SUBTITLE_ASS; rect.ass=text.data();
            AVSubtitleRect* rects[]={&rect};
            AVSubtitle decoded{}; decoded.num_rects=1; decoded.rects=rects; decoded.end_display_time=1500;
            AVPacket packet{};
            renderer.packet(id,&packet,cue*2,1.5,&decoded);
        }
        auto o=renderer.render(0,.5,1920,1080,1,0);
        require(o.supported && !o.rgba.empty(),"read-ahead discarded the current embedded caption");
        o=renderer.render(0,1.6,1920,1080,1,0);
        require(o.changed && o.rgba.empty(),"caption did not clear at its authored end");
        o=renderer.render(0,2.2,1920,1080,1,0);
        require(o.changed && !o.rgba.empty(),"next embedded caption disappeared");
        o=renderer.render(23,.5,1920,1080,1,0);
        require(o.changed && !o.rgba.empty(),"switching languages lost buffered captions");
        renderer.seek(); o=renderer.render(0,.5,1920,1080,1,0);
        require(o.changed && o.rgba.empty(),"seek retained captions from the old timeline");
    });
    test("dense embedded ASS signs never flush the visible dialogue",[&]{
        SubtitleRenderer renderer; renderer.configure(argv[1]);
        const std::string header="[Script Info]\nScriptType: v4.00+\nPlayResX: 1920\nPlayResY: 1080\n[V4+ Styles]\nFormat: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding\nStyle: Default,Inter,40,&H00FFFFFF,&H00FFFFFF,&H00000000,&H80000000,0,0,0,0,100,100,0,0,1,2,0,2,10,10,10,1\n[Events]\nFormat: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n";
        auto* par=avcodec_parameters_alloc(); par->codec_id=AV_CODEC_ID_ASS;
        par->extradata=static_cast<uint8_t*>(av_mallocz(header.size()+AV_INPUT_BUFFER_PADDING_SIZE));
        require(par->extradata,"ASS header allocation failed");
        std::memcpy(par->extradata,header.data(),header.size());par->extradata_size=int(header.size());
        renderer.add_track(0,par,"eng");avcodec_parameters_free(&par);
        const auto packet=[&](int order,double start,double duration,const std::string& text) {
            std::string data=std::to_string(order)+",0,Default,,0,0,0,,"+text;
            AVPacket p{};p.data=reinterpret_cast<uint8_t*>(data.data());p.size=int(data.size());
            renderer.packet(0,&p,start,duration,nullptr);
        };
        bool visible=false;
        const auto render=[&](double time) {
            auto o=renderer.render(0,time,1920,1080,1,0);
            if(o.changed)visible=!o.rgba.empty();
        };
        packet(0,0,10,"Dialogue must remain visible");render(.5);require(visible,"initial dialogue missing");
        // Animated sign tracks can contain thousands of tiny positioned events.
        // Drain in batches below the independent pending-packet bound.
        for(int n=1;n<=10040;++n) {
            packet(n,20+n*.001,.01,"{\\pos(200,200)}Sign");
            if(n%500==0)render(.5);
        }
        render(.5);require(visible,"dense read-ahead flushed the active dialogue");
        require(renderer.external(-2,"1\n00:05:00,000 --> 00:05:03,000\nExternal timebase\n","eng"),"external sync fixture failed");
        renderer.render(-2,300.5,1920,1080,1,0,1,0,1,0,1,.5);
        render(.5);require(visible,"external subtitle sync pruned the source's current embedded dialogue");
        render(11);require(!visible,"dialogue failed to clear at its authored end");
        // Once old events expire, space must be reclaimed for later dialogue.
        render(60);packet(20000,60,3,"Dialogue after dense signs");render(61);
        require(visible,"expired signs prevented later dialogue");
        renderer.seek();render(61);require(!visible,"seek did not clear dense ASS events");
        std::string external=header+"Dialogue: 0,0:00:00.00,0:00:00.10,Default,,0,0,0,,First external cue\n";
        for(int n=0;n<10001;++n)external+="Dialogue: 0,0:00:01.00,0:00:01.01,Default,,0,0,0,,Sign\n";
        require(renderer.external(-2,external,"eng"),"dense external ASS load failed");
        renderer.render(-2,11,1920,1080,1,0);renderer.seek();
        auto restored=renderer.render(-2,.05,1920,1080,1,0);
        require(!restored.rgba.empty(),"embedded-event pruning erased external subtitles before backward seek");
    });
    test("ASS read-ahead at the event bound retains later dialogue",[&]{
        SubtitleRenderer renderer; renderer.configure(argv[1]);
        const std::string header="[Script Info]\nScriptType: v4.00+\nPlayResX: 1920\nPlayResY: 1080\n[V4+ Styles]\nFormat: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding\nStyle: Default,Inter,40,&H00FFFFFF,&H00FFFFFF,&H00000000,&H80000000,0,0,0,0,100,100,0,0,1,2,0,2,10,10,10,1\n[Events]\nFormat: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n";
        auto* par=avcodec_parameters_alloc(); par->codec_id=AV_CODEC_ID_ASS;
        par->extradata=static_cast<uint8_t*>(av_mallocz(header.size()+AV_INPUT_BUFFER_PADDING_SIZE));
        require(par->extradata,"ASS header allocation failed");
        std::memcpy(par->extradata,header.data(),header.size()); par->extradata_size=int(header.size());
        renderer.add_track(0,par,"eng"); renderer.add_track(1,par,"eng"); avcodec_parameters_free(&par);
        const auto packet=[&](int track,int order,double start,double duration,const std::string& text) {
            std::string data=std::to_string(order)+",0,Default,,0,0,0,,"+text;
            AVPacket p{}; p.data=reinterpret_cast<uint8_t*>(data.data()); p.size=int(data.size());
            renderer.packet(track,&p,start,duration,nullptr);
        };
        bool visible=false;
        const auto render=[&](int track,double time) {
            auto o=renderer.render(track,time,1920,1080,1,0);
            if(o.changed)visible=!o.rgba.empty();
        };
        packet(0,0,0,3,"First dialogue"); render(0,.5); require(visible,"first dialogue missing");
        // A short, densely layered sign fills libass during read-ahead. The
        // next dialogue packet arrives before those sign events have expired.
        for(int n=1;n<10000;++n) {
            packet(0,n,1,.01,"{\\pos(200,200)}Sign");
            if(n%500==0)render(0,.5);
        }
        render(0,.5);
        packet(0,10000,4,3,"Dialogue after sign"); render(0,.75);
        require(visible,"full ASS track erased active dialogue");
        packet(1,0,0,2,"Another language"); render(1,.75);
        require(visible,"deferred track blocked another language");
        render(0,3.5); require(!visible,"expired dialogue failed to clear");
        render(0,4.5); require(visible,"event bound permanently discarded later dialogue");
        render(0,7.1); require(!visible,"retained dialogue exceeded its authored end");
        renderer.seek(); render(0,4.5); require(!visible,"seek replayed stale deferred dialogue");
    });
    test("multi-rectangle captions defer intact near the event bound and seek clears pending work",[&]{
        SubtitleRenderer renderer; renderer.configure(argv[1]);
        auto* par=avcodec_parameters_alloc(); par->codec_id=AV_CODEC_ID_SUBRIP;
        renderer.add_track(0,par,"eng"); avcodec_parameters_free(&par);
        const auto decoded=[&](int first,int count,double start,double duration) {
            std::string texts[2]; AVSubtitleRect rects[2]{}; AVSubtitleRect* pointers[]={&rects[0],&rects[1]};
            for(int n=0;n<count;++n) {
                texts[n]=std::to_string(first+n)+",0,Default,,0,0,0,,{\\pos(400,"+std::to_string(200+600*n)+")}Caption";
                rects[n].type=SUBTITLE_ASS; rects[n].ass=texts[n].data();
            }
            AVSubtitle sub{}; sub.num_rects=count; sub.rects=pointers; sub.end_display_time=unsigned(duration*1000);
            AVPacket packet{}; renderer.packet(0,&packet,start,duration,&sub);
        };
        const auto fill=[&] {
            for(int n=0;n<9999;++n) {
                decoded(n,1,1,.01);
                if(n%500==0)renderer.render(0,.5,1920,1080,1,0);
            }
            renderer.render(0,.5,1920,1080,1,0);
        };
        fill(); decoded(9999,2,4,3); renderer.render(0,.75,1920,1080,1,0);
        renderer.render(0,2,1920,1080,1,0);
        auto o=renderer.render(0,4.5,1920,1080,1,0);
        require(o.changed && !o.rgba.empty() && o.y<300 && o.y+o.h>700,"event bound lost part of a decoded caption");
        renderer.seek(); fill(); decoded(9999,2,4,3); renderer.render(0,.75,1920,1080,1,0);
        renderer.seek(); o=renderer.render(0,4.5,1920,1080,1,0);
        require(o.rgba.empty(),"seek retained deferred packets from the old timeline");
        decoded(0,1,4,3); o=renderer.render(0,4.5,1920,1080,1,0);
        require(!o.rgba.empty(),"seek prevented newly read captions from rendering");
    });
    test("subtitle queue overflow preserves the imminent caption",[&]{
        SubtitleRenderer renderer; renderer.configure(argv[1]);
        auto* par=avcodec_parameters_alloc(); par->codec_id=AV_CODEC_ID_SUBRIP;
        renderer.add_track(0,par,"eng"); avcodec_parameters_free(&par);
        for(int n=0;n<5000;++n) {
            std::string text=std::to_string(n)+",0,Default,,0,0,0,,Caption";
            AVSubtitleRect rect{}; rect.type=SUBTITLE_ASS; rect.ass=text.data(); AVSubtitleRect* rects[]={&rect};
            AVSubtitle sub{}; sub.num_rects=1; sub.rects=rects; sub.end_display_time=1000;
            AVPacket packet{}; renderer.packet(0,&packet,n*2,1,&sub);
        }
        auto o=renderer.render(0,.5,1920,1080,1,0);
        require(o.supported && !o.rgba.empty(),"queue overflow evicted the imminent caption");
        o=renderer.render(0,1.5,1920,1080,1,0); require(o.changed && o.rgba.empty(),"overflow kept an expired cue visible");
        renderer.seek(); o=renderer.render(0,2.5,1920,1080,1,0); require(o.rgba.empty(),"seek retained the overflow queue");
    });
    test("styled ASS preserves positioned events and external cues survive a seek",[&]{
        SubtitleRenderer renderer; renderer.configure(argv[1]);
        const std::string ass="[Script Info]\nScriptType: v4.00+\nPlayResX: 1920\nPlayResY: 1080\n[V4+ Styles]\nFormat: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding\nStyle: Default,Inter,40,&H000000FF,&H00FFFFFF,&H00000000,&H80000000,0,0,0,0,100,100,0,0,1,2,0,2,10,10,10,1\n[Events]\nFormat: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\nDialogue: 0,0:00:01.00,0:00:03.00,Default,,0,0,0,,{\\pos(400,200)}Styled text\n";
        require(renderer.external(-2,ass,"eng"),"ASS failed to load");
        auto o=renderer.render(-2,2,3840,2160,1,0); require(o.supported && o.w>0 && o.y<250,"ASS positioning lost");
        renderer.seek(); o=renderer.render(-2,2,3840,2160,1,0); require(o.w>0,"seek erased external track");
        renderer.clear(); require(renderer.external(-2,ass,"eng"),"cached external track did not restore after input reopen");
        o=renderer.render(-2,2,3840,2160,1,0); require(o.w>0 && o.y<250,"external reopen lost styling/position");
        o=renderer.render(-2,4,3840,2160,1,0); require(o.changed && o.rgba.empty(),"expired ASS remained visible");
    });
    test("external subtitle sizing matches preview and supports 150/200 percent",[&]{
        SubtitleRenderer renderer; renderer.configure(argv[1]);
        require(renderer.external(-2,"1\n00:00:01,000 --> 00:00:09,000\nSubtitle size check\n","eng"),"SRT load failed");
        int widths[5]{};
        for(int size=0;size<5;++size) {
            auto o=renderer.render(-2,2,1920,1080,1,0,0,0,0,0,size);
            require(o.w>0 && o.h>0 && o.x>=0 && o.x+o.w<=1920 && o.y+o.h<=1080,"subtitle clipped or missing");
            widths[size]=o.w;
            if(size) require(widths[size]>widths[size-1],"larger setting did not increase rendered text");
        }
        require(widths[4]>widths[1]*1.9 && widths[4]<widths[1]*2.1,"200 percent did not double rendered size");
        auto large=renderer.render(-2,3,3840,2160,1,0,0,0,0,0,2);
        require(std::abs(large.w-widths[2])<=2,"4K source changed subtitle screen size");
        require(renderer.external(-3,"1\n00:00:01,000 --> 00:00:09,000\nSubtitle size check\n","eng"),"comparison SRT failed");
        auto reference=renderer.render(-3,2,1920,1080,1,0,0,0,0,0,1);
        require(reference.w==widths[1],"switching tracks changed selected size");
        renderer.seek();
        auto restored=renderer.render(-3,2,1920,1080,1,0,0,0,0,0,4);
        require(restored.w==widths[4],"seek lost largest subtitle size");
    });
    test("Arabic, CJK and Thai subtitles render with bundled font shaping",[&]{
        // A .notdef box has pixels too. Check real libass warnings as well as
        // the bitmap so a renamed/missing family cannot silently pass.
        struct FontLog {
            char path[40]="/tmp/nuvio-subtitle-font-XXXXXX";
            FontLog() {int fd=mkstemp(path);require(fd>=0,"font log unavailable");close(fd);log_open(path);}
            ~FontLog() {log_open("");std::remove(path);}
        } font_log;
        SubtitleRenderer renderer; renderer.configure(argv[1]);
        const char* texts[]={"مرحبا بالعالم","زبان فارسی","اردو زبان","日本語 中文 한국어","ภาษาไทย","Subtitle font"};
        const char* langs[]={"ara","fas","urd","jpn","tha","eng"};
        for(int i=0;i<6;++i) {
            const std::string srt="1\n00:00:01,000 --> 00:00:03,000\n"+std::string(texts[i])+"\n";
            require(renderer.external(-2-i,srt,langs[i]),"language track failed");
            for(int font=0;font<3;++font) {
                auto o=renderer.render(-2-i,2,1920,1080,1,0,font);
                require(o.w>50 && o.h>10,"language subtitle empty");
            }
        }
        std::ifstream input(font_log.path);
        std::string messages((std::istreambuf_iterator<char>(input)),{});
        require(messages.find("not found")==std::string::npos,"subtitle has missing glyphs");
        require(messages.find("Using default font:")==std::string::npos,"subtitle family silently fell back");
    });
    test("PGS bitmap fits video and clear packets end the display",[&]{
        SubtitleRenderer renderer; renderer.configure(argv[1]);
        auto* par=avcodec_parameters_alloc(); par->codec_id=AV_CODEC_ID_HDMV_PGS_SUBTITLE; par->width=3840; par->height=2160;
        renderer.add_track(3,par,"eng"); avcodec_parameters_free(&par);
        uint8_t indexes[4]={1,1,1,1}; uint32_t palette[2]={0,0xffff8000};
        AVSubtitleRect rect{}; rect.type=SUBTITLE_BITMAP; rect.x=1800; rect.y=1800; rect.w=2;rect.h=2;rect.linesize[0]=2;rect.data[0]=indexes;rect.data[1]=reinterpret_cast<uint8_t*>(palette);rect.nb_colors=2;
        AVSubtitleRect* rects[]={&rect}; AVSubtitle sub{}; sub.num_rects=1;sub.rects=rects;
        AVPacket p{}; renderer.packet(3,&p,1,0,&sub); auto o=renderer.render(3,1.5,3840,2160,1,0);
        require(o.supported && o.x==900 && o.y==900 && o.rgba.size()==4,"bitmap scaling incorrect");
        require(o.rgba[0]==255 && o.rgba[1]==128 && o.rgba[3]==255,"PGS palette/alpha lost");
        AVSubtitle clear{}; renderer.packet(3,&p,2,0,&clear); o=renderer.render(3,2.1,3840,2160,1,0);
        require(o.changed && o.rgba.empty(),"PGS clear ignored");
    });
    return 0;
} catch(const std::exception& e) { std::fprintf(stderr,"FAIL: %s\n",e.what()); return 1; }
