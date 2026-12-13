// SPDX-License-Identifier: GPL-3.0-or-later
#include "live_timeshift.h"
extern "C" {
#include <libavcodec/packet.h>
#include <libavcodec/defs.h>
#include <libavutil/error.h>
}
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <limits>
void LiveTimeshift::PacketDelete::operator()(AVPacket* p) const { av_packet_free(&p); }
LiveTimeshift::LiveTimeshift(size_t bytes,double seconds,size_t packets)
    :limit_(std::min(bytes,size_t(256u<<20))),max_packets_(std::min(packets,size_t(65536))),
     seconds_(std::isfinite(seconds)?std::clamp(seconds,1.0,600.0):600) {}
LiveTimeshift::~LiveTimeshift() { join(); }
void LiveTimeshift::start(Capture read,const std::atomic<bool>* cancel) {
    capture_=std::thread([this,read=std::move(read),cancel] {
        std::unique_ptr<AVPacket,PacketDelete> packet(av_packet_alloc());
        bool failed=!packet;
        unsigned errors=0;
        try { while(packet && !(cancel&&cancel->load())) {
            Stamp stamp;
            const int r=read(packet.get(),stamp);
            if(r<0) {
                if(r==AVERROR_EOF)break;
                if(++errors>=30){failed=true;break;}
                av_packet_unref(packet.get());
                std::this_thread::sleep_for(std::chrono::milliseconds(100));continue;
            }
            errors=0;
            if(!append(packet.get(),stamp)){failed=true;break;}
            av_packet_unref(packet.get());
        }} catch(...) { failed=true; }
        std::lock_guard<std::mutex> lock(mutex_);ended_=true;failed_=failed;
    });
}
void LiveTimeshift::join() { if(capture_.joinable())capture_.join(); }
bool LiveTimeshift::append(const AVPacket* packet,Stamp stamp) {
    if(!packet || packet->size<0 || (packet->size&&!packet->data))return false;
    size_t bytes=size_t(packet->size)+AV_INPUT_BUFFER_PADDING_SIZE+sizeof(Entry)+sizeof(AVPacket);
    for(int n=0;n<packet->side_data_elems;++n) {
        const auto size=packet->side_data[n].size;
        if(size>limit_ || bytes>limit_-size)return false;
        bytes+=size+sizeof(AVPacketSideData);
    }
    if(bytes>limit_ || !max_packets_)return false;
    std::unique_ptr<AVPacket,PacketDelete> copy(av_packet_alloc());
    if(!copy || av_new_packet(copy.get(),packet->size)<0 || av_packet_copy_props(copy.get(),packet)<0)return false;
    // Own exactly the packet bytes: a ref may pin a much larger demuxer buffer.
    if(packet->size)std::memcpy(copy->data,packet->data,size_t(packet->size));
    copy->stream_index=packet->stream_index;
    std::lock_guard<std::mutex> lock(mutex_);
    if(stamp.anchor && std::isfinite(stamp.clock) && stamp.clock>=0) {
        if(clock_>=0 && (stamp.clock<clock_-2 || stamp.clock>clock_+30)) {
            entries_.clear();bytes_=0;reset_=true; // force a decoder/clock reset even at the live edge
        }
        clock_=stamp.clock;
    }
    if(!stamp.anchor)stamp.clock=clock_;
    entries_.push_back({std::move(copy),stamp,bytes,next_++});bytes_+=bytes;
    const double newest=clock_;
    while(!entries_.empty() && (bytes_>limit_ || entries_.size()>max_packets_ ||
          (newest>=0 && (entries_.front().stamp.clock<0 || newest-entries_.front().stamp.clock>seconds_)))) {
        bytes_-=entries_.front().bytes;entries_.pop_front();
    }
    return true;
}
LiveTimeshift::Snapshot LiveTimeshift::snapshot_locked() const {
    Snapshot s;s.bytes=bytes_;s.packets=entries_.size();s.ended=ended_;s.failed=failed_;
    for(const auto& entry:entries_) {
        const auto t=entry.stamp.pts;
        if(!std::isfinite(t)||t<0)continue;
        if(!s.ready && entry.stamp.anchor && (entry.packet->flags&AV_PKT_FLAG_KEY)){s.first=t;s.ready=true;}
        if(s.ready && entry.stamp.anchor)s.last=std::max(s.last,t);
    }
    return s;
}
LiveTimeshift::Snapshot LiveTimeshift::snapshot() const { std::lock_guard<std::mutex> lock(mutex_);return snapshot_locked(); }
bool LiveTimeshift::seek(double& target) {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto s=snapshot_locked();if(!s.ready || !std::isfinite(target))return false;
    target=std::clamp(target,s.first,std::max(s.first,s.last-1));
    const Entry* key=nullptr;
    for(const auto& entry:entries_)if(entry.stamp.anchor && (entry.packet->flags&AV_PKT_FLAG_KEY) &&
        std::isfinite(entry.stamp.pts) && entry.stamp.pts>=0) {
        if(!key || entry.stamp.pts<=target)key=&entry;
        if(entry.stamp.pts>target)break;
    }
    if(!key)return false;
    cursor_=key->sequence;reset_=false;return true;
}
LiveTimeshift::Read LiveTimeshift::read(AVPacket* packet) {
    std::lock_guard<std::mutex> lock(mutex_);
    if(reset_)return Read::expired;
    if(!entries_.empty() && cursor_<entries_.front().sequence)return Read::expired;
    if(!entries_.empty() && cursor_<=entries_.back().sequence) {
        auto& entry=entries_[size_t(cursor_-entries_.front().sequence)];
        if(av_packet_ref(packet,entry.packet.get())<0)return Read::failed;
        ++cursor_;return Read::packet;
    }
    return failed_?Read::failed:ended_?Read::ended:Read::waiting;
}
