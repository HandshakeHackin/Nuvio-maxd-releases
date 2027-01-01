#pragma once
#include "../third_party/json.hpp"

#include "pcm_out.h"
#include "chapters.hpp"
#include "vlc_backend.h"
#include "packet_storage.h"
#include "subtitle_renderer.h"
#include "subtitle_sync.hpp"
#include "live_timeshift.h"

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "hwdec_ps5.h"
#include "netstream.h"
#include "subtitles.h"
#include "yuv_convert.h"
#include "video_frame.h"

struct AVFormatContext;
struct AVCodecContext;
struct AVPacket;
struct SwsContext;
struct SwrContext;
class EvoDecoder;
class EvoPresenter;

// Plays one URL with FFmpeg; video on the PS5's hardware decoder when it
// takes the stream (hwdec_ps5.h), else FFmpeg's software decoder. Threads:
// demux, video decode (+ copy native planes), audio decode (+ resample
// into the audio output's queue). The audio queue is the master clock; without
// audio, the wall clock. The UI thread calls present() every frame and shows
// the picture it returns.
class Player {
public:
	struct Track {
		int stream = -1;
		std::string label, lang;
		bool is_default=false, forced=false, hearing_impaired=false;
	};
	struct Options {
		std::string url;
		std::vector<std::string> headers;
		double start = 0;
		std::vector<std::string> audio_langs;  // preferred, ISO 639-2
		// A direct link (not the streaming server): a big file may be
		// downloaded over several connections (netstream.h).
		int read_ahead_seconds = 60; // bounded by the existing packet byte budget
		bool parallel = false;
        bool preview = false; // bounded software SDR preview, no hardware decoder ownership
        bool video_only = false;
        int gain_percent = 100;
        int night_mode = 0, lfe_mix_percent = 50;
        double audio_delay = 0; // positive: sound later relative to picture
		bool live_tv = false; // HTTP-only live HLS; permits extensionless segments
        size_t timeshift_bytes = 0; // opt-in; native/EVO only, bounded RAM, never persisted
		bool surround = false;
		std::string audio_mode = "pcm"; // experimental passthrough is opt-in
		int initial_audio_stream = -1; // retained only for a necessary seek reopen
		bool start_paused = false;
		bool vlc = false;
		bool evo = false; // EVO Player 0.13.7 decoder and presentation core
	};
	enum class State { Idle, Opening, Playing, Ended, Failed };

	Player();
	~Player();

	void open(const Options& opts);
	void close();

	State state() const { return vlc_ ? State(vlc_->state()) : state_.load(); }
	std::string error() const;
    double playable_buffered_seconds() const {
        const double v=vq_.duration(),a=aq_.duration();
        return video_stream_>=0 && audio_stream_>=0?(v<a?v:a):video_stream_>=0?v:a;
    }
    bool take_seek_rejected() { return seek_rejected_.exchange(false); }
    bool timeshift_active() const { return timeshift_active_.load(); }
    LiveTimeshift::Snapshot live_window() const { return timeshift_active_ && timeshift_ ? timeshift_->snapshot() : LiveTimeshift::Snapshot{}; }
    void go_live() { const auto w=live_window();if(w.ready){seek(w.last);set_paused(false);} }

	bool paused() const { return vlc_ ? vlc_->paused() : paused_.load(); }
	void set_paused(bool p);
	bool buffering(int* percent = nullptr) const;

	double position();  // seconds; the seek target while a seek is pending
	double duration() const { return vlc_ ? vlc_->duration() : duration_; }
	void seek(double t);
    std::vector<playback::Chapter> chapters() const;
    uint64_t revision() const {return (revision_<<32) | (vlc_?vlc_->revision():0);}

	std::vector<Track> audio_tracks() const;
	int audio_stream() const { return vlc_ ? vlc_->audio_stream() : audio_stream_.load(); }
	void select_audio(int stream);
    bool set_audio_gain(int percent);
    void set_audio_delay(double seconds);
    double video_sync_offset() const { return vlc_ ? 0 : audio_delay_.load(); }
	void select_embedded_subtitle(int stream, double delay, int position=2) { if(vlc_) vlc_->select_subtitle(stream,delay,position); }

	// Text and bitmap subtitles inside the file (SRT/ASS/WebVTT/mov_text).
	std::vector<Track> subtitle_tracks() const;
	SubtitleRenderer& subtitle_renderer() { return subtitle_renderer_; }
	std::string embedded_subtitle(int stream, double t);
    std::vector<subtitle_sync::Timing> embedded_timeline(int stream);

	// Owned native-resolution planes (or RGBA for uncommon software formats),
	// valid until the next present(). Color conversion belongs to the GPU.
	using Picture = VideoPicture;
	// UI thread, every frame: picks the frame due now. Returns it when it is a new
	// one, nullptr when the one already shown is still the right one.
	const Picture* present();
    // UI-thread only. Lead advances video selection, never the audio/progress clock.
    void set_video_lead(double seconds) { video_lead_ = seconds >= 0 && seconds <= 0.04 ? seconds : 0; }
    double picture_pts() const { return vlc_ ? -1 : current_.pts; }
    double picture_fps() const { return vlc_ ? 0 : fps_; }
    int picture_serial() const { return vlc_ ? vlc_->picture_serial() : current_.serial; }
    int video_serial() const { return vlc_ ? vlc_->serial() : vq_.serial(); }

	nlohmann::json diagnostic_snapshot();
	std::string stats();
	std::string codec_summary() const;
	// Every 30 s while playing: frame rate shown, drops, buffer, decoder (to the log).
	void log_stats();
	std::string audio_output() const { return vlc_ ? vlc_->audio_output() : pcm_.is_open() ? pcm_.description() : "unavailable"; }
	bool too_heavy() const { return vlc_ ? false : too_heavy_.load(); }

private:
	class PacketQueue {
	public:
		void put(AVPacket* pkt, double pts_s, double dur_s);
		// 1: packet, 0: timed out/empty, -1: end of input reached and empty
		int get(AVPacket** pkt, int* serial, int timeout_ms);
		void flush();
		void set_eof(bool eof);
		void abort();
		size_t count() const;
		size_t bytes() const;
		double duration() const;
		int serial() const;
		void reset();

	private:
		struct Item {
			AVPacket* pkt;
			double pts, dur;
		};
		mutable std::mutex m_;
		std::condition_variable cv_;
		std::deque<Item> q_;
		size_t bytes_ = 0;
		double last_pts_ = -1, dur_sum_ = 0;
		int serial_ = 0;
		bool eof_ = false, abort_ = false;
	};
	struct Frame : VideoFrame {
		double pts = 0;
		int serial = 0;
	};

	static int interrupt_cb(void* opaque);
	void demux_thread();
	void demux_run();
	void video_thread();
	bool video_thread_hw();  // false: the hardware decoder gave up, carry on in software
	void video_thread_evo();
	bool emit_frame(double pts, int serial, const std::function<bool(Frame&)>& fill, int src_w, int src_h,
	                double sar);
	bool pack_hardware(const HwDecoder::Picture& pic, Frame& f);
	YuvColors colors_ = YuvColors::Bt709;  // of the video being played
	bool hdr10_compatible_ = false;
	bool full_range_ = false;
	float hdr_peak_nits_ = 1000.0f;
	void audio_thread();
	void open_audio_output(int stream, bool pcm_only = false);
	void fail(const std::string& msg);
	bool open_stream_codec(int stream, AVCodecContext** out);
	void handle_subtitle_packet(AVPacket* pkt);
	void update_buffering();
	double clock_locked();
	void set_clock_running(bool running);
	std::string track_label(int stream) const;

	std::unique_ptr<VlcBackend> vlc_;
	Options opts_;
    std::unique_ptr<LiveTimeshift> timeshift_;
    std::atomic<bool> timeshift_active_{false};
    uint64_t revision_=0; // UI-thread reopen generation; never persisted across titles
    mutable std::mutex chapters_m_;
    std::vector<playback::Chapter> chapters_;
    void read_chapters();
	std::atomic<State> state_{State::Idle};
	mutable std::mutex err_m_;
	std::string error_;
    std::atomic<bool> seek_rejected_{false};
    std::atomic<int64_t> container_bitrate_{0};
    std::atomic<int> diagnostic_video_codec_{0}, diagnostic_audio_codec_{0};

	std::thread demux_, video_, audio_;
	std::atomic<bool> abort_{false};
	double open_started_ = 0;

	AVFormatContext* fmt_ = nullptr;
	AVIOContext* main_pb_ = nullptr;  // our network input (NetStream)
	std::atomic<bool> quick_{false};  // opened without the index: seeking reopens
	NetStream::IoHooks io_hooks_;
	std::atomic<int> video_stream_{-1}, audio_stream_{-1};
	AVCodecContext* vctx_ = nullptr;
	std::unique_ptr<HwDecoder> hw_;      // the hardware decoder, while it decodes
	std::unique_ptr<EvoDecoder> evo_;
	std::unique_ptr<EvoPresenter> evo_presenter_; // UI thread only
	int evo_presenter_serial_ = -1;
	std::atomic<bool> hw_active_{false};  // for the stats line
	int hw_shift_ = -1;                   // 10-bit words: 0 low-aligned, 6 high-aligned
	AVCodecContext* actx_ = nullptr;
	std::mutex actx_m_;
	std::map<int, AVCodecContext*> sctx_;
	double duration_ = 0;

	PacketQueue vq_, aq_;
	std::unique_ptr<PacketStorage> packet_storage_;
	std::atomic<bool> recovering_{false};
	bool recover_video();
	std::atomic<bool> eof_{false};

	// Seeking
	std::mutex seek_m_;
	bool seek_req_ = false;
	std::atomic<bool> seek_pending_{false};
	std::atomic<bool> seek_in_progress_{false};
	std::atomic<bool> demux_reading_{false};
	std::atomic<bool> seek_refill_{false};
	std::atomic<double> reopen_target_{-1};
	std::atomic<int> displayed_serial_{-1};
	// UI-thread seek diagnostics, never used to drive the media clock.
	double seek_started_at_ = 0, seek_first_picture_ms_ = -1, seek_log_target_ = 0;
	int seek_log_serial_ = -1;
	double seek_target_ = 0;
	// Accurate seeking: each decoder discards output before its target.
	std::atomic<double> vdrop_{-1}, adrop_{-1};
	std::atomic<int> audio_switch_{-1};
	double start_offset_ = 0;  // container start time; all times shown are relative to it
	double to_sec(int64_t ts, double tb) const;
	void do_seek(double target, bool switching_audio = false);
	void apply_run_state();
	double queued_audio_seconds() const;

	// Video frames
	std::mutex fq_m_;
	std::condition_variable fq_cv_;
	std::deque<Frame> frames_;
	std::vector<Frame> pool_;
	std::atomic<bool> video_drained_{false};
	Frame current_;  // the picture on show
	Picture pic_;
	bool have_picture_ = false;
	double video_lead_ = 0;
    std::atomic<double> audio_delay_{0};
    std::atomic<int> gain_percent_{100};
	SwsContext* sws_ = nullptr;

	// Audio
	PcmOut pcm_;
	SwrContext* swr_ = nullptr;
	std::mutex clock_m_;
	double audio_base_pts_ = -1;
	double audio_end_pts_ = -1;  // pts at the end of what's queued for output
	std::atomic<bool> audio_drained_{false};

	// Wall clock (no audio)
	double wall_base_pts_ = 0, wall_base_time_ = 0;
	bool wall_running_ = false;

	std::atomic<bool> paused_{false};
	std::atomic<bool> buffering_{true};
	std::atomic<int> buffer_percent_{0};
	int stalls_ = 0;       // index into kBufferTargets: grows each time the stream falls behind
	int stall_count_ = 0;  // for the log
	double start_target_ = 0;  // seconds to buffer at least, from the file's bitrate

	// Subtitles inside the file
	SubtitleRenderer subtitle_renderer_;
	mutable std::mutex sub_m_;
	std::map<int, std::vector<Cue>> embedded_;

	// Stats
	std::atomic<int> dropped_{0}, decoded_{0}, shown_{0};
	// log_stats(): counts at the previous call
	double log_at_ = 0;
	int diagnostic_shown_ = 0;
	double diagnostic_time_ = 0;
	int log_shown_ = 0, log_dropped_ = 0;
	std::atomic<bool> too_heavy_{false};
	double heavy_window_start_ = 0;
	int heavy_window_dropped_ = 0, heavy_window_decoded_ = 0;
	double fps_ = 0;
};
