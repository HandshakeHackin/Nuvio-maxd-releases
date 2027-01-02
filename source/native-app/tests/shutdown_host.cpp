// Production Session::shutdown body, with fake lifecycle boundaries only.
// SPDX-License-Identifier: GPL-3.0-or-later
#include <atomic>
#include <algorithm>
#include <cassert>
#include <iostream>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace sx {
std::vector<std::string> events;
std::weak_ptr<std::atomic<bool>> health_observer;
struct Boundary {
    std::string name;
    void shutdown() { events.push_back(name); }
    void close() { events.push_back(name); }
    void stop() { if(name=="tasks")if(const auto cancel=health_observer.lock())assert(*cancel);events.push_back(name); }
    void cancel() { events.push_back(name); }
};
namespace bt {
struct Engine : Boundary {
    Engine() : Boundary{"torrent"} {}
    static Engine& get() { static Engine engine; return engine; }
};
}
Boundary g_tasks{"tasks"};
struct Updater {
    bool closing = false, handed_off = false;
    void shutdown() { events.push_back("updater joined"); }
    void finish_exit() {
        if (closing) {
            assert(!events.empty() && events.back() == "progress saved");
            handed_off = true;
            events.push_back("exit handed off");
        }
    }
};
struct Reporter { ~Reporter(){events.push_back("media reporter joined");} };
struct Session {
    #include "shutdown_fields.hpp"
    std::shared_ptr<Boundary> prepared_ = std::make_shared<Boundary>(Boundary{"prepared"});
    std::shared_ptr<Boundary> usenet_ = std::make_shared<Boundary>(Boundary{"usenet stopped"});
    Updater updater_;
    std::unique_ptr<Reporter> media_reporter_=std::make_unique<Reporter>();
    void person_leave() {if(person_cancel_)*person_cancel_=true;}
    void torrent_reset() {}
    void sports_reset() { events.push_back("sports reset"); }
    bool offline_downloads_mode_ = false, stopped_with_offline_access = false;
    void downloads_reset() {offline_downloads_mode_=false;events.push_back("downloads reset");}
    void picker_clear(){if(picker_cancel_)*picker_cancel_=true;events.push_back("picker reset");}
    void media_reset(){if(media_cancel_)*media_cancel_=true;if(media_play_cancel_)*media_play_cancel_=true;events.push_back("media reset");}
    bool watching = false;
    Boundary ime_{"IME closed"};
    std::function<void(const std::string&)> text_done_=[](const auto&){};
    void search_keyboard_cancel() { if(suggest_cancel_)*suggest_cancel_=true;events.push_back("search cancelled"); }
    Boundary player_{"player"}, provider_tasks_{"providers"}, tex_{"textures"};
    void watch_stop(bool) { stopped_with_offline_access=offline_downloads_mode_;events.push_back("playback stopped"); watching = false; }
    void save_progress() { events.push_back("progress saved"); }
    void profile_pin_cancel() { events.push_back("pin cleared"); }
    void shutdown();
};
#include "shutdown_body.hpp"
}

int main() {
    for (bool updating : {false, true}) {
        sx::events.clear();
        sx::Session session;
        // Same lazy cancellation defaults as a real fresh-launch Session.
        assert(!session.w_episode_cancel_);
        session.updater_.closing = updating;
        session.shutdown();
    assert(sx::events.size()>4 && sx::events[0]=="search cancelled" && sx::events[1]=="IME closed" && sx::events[2]=="sports reset" && sx::events[3]=="downloads reset" && sx::events[4]=="picker reset" && sx::events[5]=="pin cleared");
        assert(*session.suggest_cancel_&&!session.text_done_);
        assert(sx::events.back() == "progress saved");
        assert(!session.updater_.handed_off);
        assert(!session.media_reporter_);
        session.updater_.finish_exit();
        assert(session.updater_.handed_off == updating);
    }
    sx::events.clear();
    sx::Session session;
    session.health_cancel_=std::make_shared<std::atomic<bool>>(false);sx::health_observer=session.health_cancel_;
    session.media_cancel_ = std::make_shared<std::atomic<bool>>(false);
    session.media_play_cancel_ = std::make_shared<std::atomic<bool>>(false);
    session.device_cancel_ = std::make_shared<std::atomic<bool>>(false);
    session.live_cancel_ = std::make_shared<std::atomic<bool>>(false);
    session.live_usb_cancel_ = std::make_shared<std::atomic<bool>>(false);
    session.live_guide_cancel_ = std::make_shared<std::atomic<bool>>(false);
    session.series_updates_cancel_ = std::make_shared<std::atomic<bool>>(false);
    session.iptv_cancel_ = std::make_shared<std::atomic<bool>>(false);
    session.iptv_probe_cancel_ = std::make_shared<std::atomic<bool>>(false);
    session.w_episode_cancel_ = std::make_shared<std::atomic<bool>>(false);
    const auto episode_cancel = session.w_episode_cancel_;
    session.picker_cancel_=std::make_shared<std::atomic<bool>>(false);
    session.watching = true;
    session.updater_.closing = true;
    session.shutdown();
    assert(*session.live_usb_cancel_ && *session.live_guide_cancel_ && *session.series_updates_cancel_ && *session.iptv_cancel_ && *session.iptv_probe_cancel_ && *session.live_cancel_ && *episode_cancel && *session.device_cancel_ && *session.d_cancel_ && *session.d_stream_cancel_);
    assert(*session.person_cancel_ && *session.cast_cancel_ && *session.picker_cancel_ && *session.health_cancel_);
    assert(!session.watching && *session.media_cancel_ && *session.media_play_cancel_ && !session.media_reporter_);
    session.updater_.finish_exit();
    assert(session.updater_.handed_off);
    sx::events.clear();
    sx::Session offline;
    offline.offline_downloads_mode_=true;offline.watching=true;
    offline.shutdown();
    assert(offline.stopped_with_offline_access && !offline.offline_downloads_mode_ && !offline.watching);
    assert(std::find(sx::events.begin(),sx::events.end(),"playback stopped") < std::find(sx::events.begin(),sx::events.end(),"downloads reset"));
    std::cout << "Shutdown: offline playback stops and saves before local access resets passed\n";
    std::cout << "Shutdown: fresh-launch exit and update handoff, active-task cancellation and cleanup ordering passed\n";
}
