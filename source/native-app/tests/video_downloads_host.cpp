// Real HTTP / disk / codec integration boundary, driven by
// video_downloads_test.py. SPDX-License-Identifier: GPL-3.0-or-later
#include "download_session_boundary.hpp"
#include "http.h"
#include "video_downloads.hpp"
#include <chrono>
#include <iostream>
#include <thread>
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
}
namespace {
bool decode(const std::string &path) {
  if (path.empty())
    return false;
  AVFormatContext *f = nullptr;
  if (avformat_open_input(&f, path.c_str(), nullptr, nullptr) < 0)
    return false;
  bool ok = false;
  AVCodecContext *c = nullptr;
  AVFrame *frame = av_frame_alloc();
  AVPacket *packet = av_packet_alloc();
  if (avformat_find_stream_info(f, nullptr) >= 0) {
    const int stream =
        av_find_best_stream(f, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
    if (stream >= 0) {
      const AVCodec *codec =
          avcodec_find_decoder(f->streams[stream]->codecpar->codec_id);
      c = avcodec_alloc_context3(codec);
      if (c &&
          avcodec_parameters_to_context(c, f->streams[stream]->codecpar) >= 0 &&
          avcodec_open2(c, codec, nullptr) >= 0) {
        for (int n = 0; n < 1000 && av_read_frame(f, packet) >= 0; ++n) {
          if (packet->stream_index == stream &&
              avcodec_send_packet(c, packet) >= 0 &&
              avcodec_receive_frame(c, frame) >= 0) {
            ok = frame->width > 0 && frame->height > 0;
            av_packet_unref(packet);
            break;
          }
          av_packet_unref(packet);
        }
      }
    }
  }
  avcodec_free_context(&c);
  av_frame_free(&frame);
  av_packet_free(&packet);
  avformat_close_input(&f);
  return ok;
}
} // namespace
int main() {
  try {
    std::string raw;
    std::getline(std::cin, raw);
    const auto j = json::parse(raw);
    http_init(jstr(j, "ca"));
    if (jstr(j, "action") == "session") {
      std::cout << sx::download_session_regressions(j).dump() << '\n';
      return 0;
    }
    sx::downloads::Store store(jstr(j, "profile"));
    const auto action = jstr(j, "action"),
               id = jstr(j, "id", std::string(32, 'a'));
    sx::downloads::Request request;
    request.url = jstr(j, "url");
    if (jobj(j, "headers").is_array())
      for (const auto &h : j["headers"])
        request.headers.push_back(h.get<std::string>());
    json result = json::object();
    if (action == "probe" || action == "download") {
      const auto p = sx::downloads::probe(request);
      result = {{"probe_ok", p.ok()}, {"bytes", p.bytes}, {"error", p.error}};
      if (action == "download" && p.ok()) {
        sx::downloads::Entry entry;
        entry.id = id;
        entry.content_id = "tt-fixture";
        entry.type = "movie";
        entry.title = "Offline fixture";
        entry.video_id = "tt-fixture";
        auto job = std::make_shared<sx::downloads::Job>();
        job->id = id;
        std::thread cancel;
        const auto threshold = uint64_t(jnum(j, "cancel_after",jnum(j,"pause_after")));
        job->discard = jnum(j,"cancel_after")>0;
        if (threshold)
          cancel = std::thread([job, threshold] {
            while (!job->done) {
              if (job->bytes >= threshold) {
                job->cancel = true;
                return;
              }
              std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
          });
        result["ok"] = store.download(
            request, entry, p,
            uint64_t(jnum(j, "quota", double(sx::downloads::gib))), job);
        if (cancel.joinable())
          cancel.join();
        result["error"] = job->error;
        result["diagnostic"]=sx::downloads::diagnostic_text(job->diagnostic,"1.0.1.17");
        result["done"] = job->done.load();
        result["downloaded"] = job->bytes.load();
      } else
        result["ok"] = false;
    } else if(action=="enqueue") {
      const auto p=sx::downloads::probe(request);
      sx::downloads::Entry e;e.id=id;e.content_id="tt-fixture";e.type="movie";e.title="Offline fixture";e.video_id=e.content_id;
      result["ok"]=store.enqueue(e,p,uint64_t(jnum(j,"quota",double(sx::downloads::gib))));
    } else if(action=="save-subtitle") {
      std::string error;result["ok"]=store.save_subtitle(id,jstr(j,"lang","eng"),jstr(j,"label","English"),jstr(j,"text"),uint64_t(jnum(j,"quota",double(sx::downloads::gib))),error);result["error"]=error;
    } else if(action=="subtitles") {
      result["subtitles"]=json::array();for(const auto &sub:store.subtitles(id))result["subtitles"].push_back({{"id",sub.id},{"lang",sub.lang},{"text",sub.text}});
    } else if (action == "erase")
      result["ok"] = store.erase(id);
    else if (action == "decode")
      result["ok"] = decode(store.playback_path(id));
    else if (action != "list")
      return 2;
    result["items"] = json::array();
    for (const auto &e : store.entries())
      result["items"].push_back({{"id", e.id},
                                 {"status", e.status},
                                 {"bytes", e.bytes},
                                 {"error", e.error},{"diagnostic",sx::downloads::diagnostic_text(e.diagnostic,"1.0.1.17")},{"received",e.received},{"partial_owned",e.partial_owned},{"saved_subtitles",e.subtitles.size()}});
    result["available"] = !store.playback_path(id).empty();
    std::cout << result.dump() << '\n';
    return 0;
  } catch (const std::exception &) {
    std::cout << "{\"exception\":true}\n";
    return 1;
  }
}
