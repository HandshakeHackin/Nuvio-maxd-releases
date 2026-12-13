// Ephemeral, bounded compressed-packet history; no second provider connection.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <atomic>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
struct AVPacket;
class LiveTimeshift {
public:
    struct Stamp { double pts=-1, clock=-1; bool anchor=false; };
    struct Snapshot { double first=0,last=0; size_t bytes=0,packets=0; bool ready=false,ended=false,failed=false; };
    enum class Read { packet, waiting, expired, ended, failed };
    using Capture=std::function<int(AVPacket*,Stamp&)>;
    explicit LiveTimeshift(size_t bytes=128u<<20,double seconds=600,size_t packets=65536);
    ~LiveTimeshift();
    // Capture must honor the owner's cancellation flag. Stop/join before closing its input.
    void start(Capture,const std::atomic<bool>*);
    void join();
    bool append(const AVPacket*,Stamp); // also exposed for deterministic packet fixtures
    Read read(AVPacket*);
    bool seek(double& target);
    Snapshot snapshot() const;
private:
    struct PacketDelete { void operator()(AVPacket*) const; };
    struct Entry { std::unique_ptr<AVPacket,PacketDelete> packet; Stamp stamp; size_t bytes; uint64_t sequence; };
    Snapshot snapshot_locked() const;
    mutable std::mutex mutex_;
    std::deque<Entry> entries_;
    size_t bytes_=0,limit_,max_packets_;
    double seconds_,clock_=-1;
    uint64_t next_=0,cursor_=0;
    bool ended_=false,failed_=false,reset_=false;
    std::thread capture_;
};
