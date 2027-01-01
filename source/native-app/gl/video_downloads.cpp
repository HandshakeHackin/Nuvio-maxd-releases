// Native implementation informed by NuvioPlusIPTV's complete-file download
// flow. SPDX-License-Identifier: GPL-3.0-or-later
#include "video_downloads.hpp"
#include "download_storage.hpp"
#include "download_diagnostics.hpp"
#include "download_files.hpp"
#include "feature_http.h"
#include "http.h"
#include "http_credentials.hpp"
#include "subtitles.h"
#include <openssl/sha.h>
#include <openssl/rand.h>
#include <functional>
#include <thread>
#include <algorithm>
#include <cerrno>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <curl/curl.h>
#include <fcntl.h>
#include <mutex>
#include <set>
#include <sys/stat.h>
#include <unistd.h>
namespace sx::downloads {
namespace {
std::mutex disk;
std::atomic<bool> active{false};
std::string active_dir, active_id;
constexpr uint64_t reserve = 256u << 20;
constexpr uint64_t max_subtitle_bytes = 8u << 20;
std::string digest(const std::string &value) {
  unsigned char hash[SHA256_DIGEST_LENGTH];
  SHA256(reinterpret_cast<const unsigned char *>(value.data()), value.size(), hash);
  std::string out;
  constexpr const char *hex = "0123456789abcdef";
  for (auto b : hash) { out += hex[b >> 4]; out += hex[b & 15]; }
  return out;
}
bool strong_etag(const std::string &s) {
  return s.size() >= 2 && s.size() <= 512 && s.front() == '"' && s.back() == '"' &&
         std::all_of(s.begin(), s.end(), [](unsigned char c) { return c >= 32 && c < 127; });
}
std::string resume_key(const std::string &url, const std::string &etag) {
  if (!strong_etag(etag)) return {};
  return digest(url.substr(0,url.find('#')) + "\n" + etag);
}
bool id_ok(const std::string &id) {
  return id.size() == 32 && std::all_of(id.begin(), id.end(), [](char c) {
           return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
         });
}
std::string path(const std::string &dir, const std::string &id,
                 bool part = false) {
  return id_ok(id) ? dir + "/" + id + (part ? ".part" : ".video") : "";
}
std::string subpath(const std::string &dir, const std::string &video, const std::string &sub) {
  return id_ok(video) && id_ok(sub) ? dir + "/" + video + "-" + sub + ".subtitle" : "";
}
uint64_t partial_size(const std::string &p) {
  const auto info=files::inspect(p);
  return info.kind==files::Kind::regular?info.bytes:0;
}
bool regular(const std::string &p, uint64_t bytes = 0) {
  const auto info=files::inspect(p);
  return info.kind==files::Kind::regular && (!bytes||info.bytes==bytes);
}
FILE *open_regular(const std::string &p,uint64_t bytes) {
  const int fd=files::open_readonly(p);
  if(fd<0)return nullptr;
  const auto info=files::descriptor(fd);
  if(info.kind!=files::Kind::regular || (bytes&&info.bytes!=bytes)){close(fd);return nullptr;}
  FILE *f=fdopen(fd,"rb");
  if(!f)close(fd);
  return f;
}
bool directory(const std::string &p) { return files::private_directory(p); }
struct ReadFailure {const char* stage="index_entries";int code=0;};
void report_read_failure(const ReadFailure& failure) {
  // Fixed stage identifiers and errno only: no filenames, profile IDs or URLs.
  download_log("[downloads] library_read stage=%s errno=%d",failure.stage,failure.code);
}
FILE *exclusive(const std::string &p) {
  int fd = open(p.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
  if (fd < 0)
    return nullptr;
  FILE *f = fdopen(fd, "wb");
  if (!f) {
    close(fd);
    unlink(p.c_str());
  }
  return f;
}
json encode_diagnostic(const Diagnostic &d) {
 return {{"schema",1},{"step",step_name(d.step)},{"result",d.result},{"errno",std::clamp(d.error,0,4095)},
  {"method",method_name(d.method)},{"known",d.available_known},{"available",d.available},{"required",d.required},{"policy",d.policy}};
}
Diagnostic decode_diagnostic(const json &j) {
 Diagnostic d;
 if(!j.is_object() || jnum(j,"schema")!=1)return d;
 const auto step=report_step(jstr(j,"step"));
 const auto method=report_method(jstr(j,"method"));
 if(jstr(j,"step")!=step_name(step)||jstr(j,"method")!=method_name(method))return d;
 const auto number=[&](const char* key)->bool {
  return j.contains(key) && (j[key].is_number_unsigned() ||
   (j[key].is_number_integer() && j[key].get<int64_t>()>=0));
 };
 if(!number("available")||!number("required")||!number("policy") ||
    !j.contains("result")||!j["result"].is_number_integer() ||
    !j.contains("errno")||!j["errno"].is_number_integer() ||
    !j.contains("known")||!j["known"].is_boolean())return d;
 const auto rc=jnum(j,"result"),code=jnum(j,"errno");
 if(rc<INT32_MIN||rc>INT32_MAX||code<0||code>4095)return d;
 d.step=step;d.method=method;d.result=int32_t(rc);d.error=int(code);
 d.available_known=j["known"].get<bool>();d.available=j["available"].get<uint64_t>();
 d.required=j["required"].get<uint64_t>();d.policy=j["policy"].get<uint64_t>();
 return d;
}
bool persist(const std::string &dir, const std::vector<Entry> &list) {
  if (!directory(dir))
    return false;
  const auto target = dir + "/library.json", tmp = dir + "/library.new";
  const auto target_info=files::inspect(target), tmp_info=files::inspect(tmp);
  if(target_info.kind!=files::Kind::missing && target_info.kind!=files::Kind::regular)
    return false;
  if(tmp_info.kind==files::Kind::regular) {
    if(unlink(tmp.c_str())!=0)return false;
  }else if(tmp_info.kind!=files::Kind::missing)return false;
  FILE *f = exclusive(tmp);
  if (!f)
    return false;
  json items = json::array();
  for (const auto &e : list) {
    json subs = json::array();
    for (const auto &sub : e.subtitles)
      subs.push_back({{"id",sub.id},{"lang",sub.lang},{"label",sub.label},{"bytes",sub.bytes},{"sha256",sub.sha256}});
    items.push_back({{"id",e.id},{"content_id",e.content_id},{"type",e.type},{"title",e.title},
      {"video_id",e.video_id},{"episode",e.episode},{"status",e.status},{"error",e.error},{"diagnostic",encode_diagnostic(e.diagnostic)},
      {"bytes",e.bytes},{"received",e.received},{"partial_owned",e.partial_owned},
      {"resume_token",e.resume_token},{"subtitles",subs},{"added",e.added},
      {"season",e.season},{"number",e.number},{"display_season",e.display_season},{"display_number",e.display_number}});
  }
  const auto raw = json{{"schema", 1}, {"items", items}}.dump();
  bool ok = fwrite(raw.data(), 1, raw.size(), f) == raw.size();
  ok = fflush(f) == 0 && ok;
  ok = fsync(fileno(f)) == 0 && ok;
  ok = fclose(f) == 0 && ok;
  if (ok)
    ok = rename(tmp.c_str(), target.c_str()) == 0;
  if (!ok)
    unlink(tmp.c_str());
  return ok;
}
std::vector<Entry> read(const std::string &dir, bool *valid = nullptr, ReadFailure *failure = nullptr) {
  if (valid)
    *valid = false;
  std::vector<Entry> out;
  const auto p = dir + "/library.json";
  const auto fail=[&](const char* stage,int code=0){
    if(failure)*failure={stage,code};
    return out;
  };
  const auto folder=files::inspect(dir);
  if(folder.kind==files::Kind::missing){if(valid)*valid=true;return out;}
  if(folder.kind==files::Kind::error)return fail("directory_metadata",folder.code);
  if(folder.kind!=files::Kind::directory)return fail("directory_type");
  const int fd=files::open_readonly(p);
  if(fd<0){
    if(errno==ENOENT){if(valid)*valid=true;return out;}
    return fail("index_open",errno);
  }
  const auto before=files::descriptor(fd);
  if(before.kind!=files::Kind::regular||before.bytes>1024*1024){
    close(fd);return fail("index_metadata",before.code);
  }
  FILE *f=fdopen(fd,"rb");
  if(!f){const int code=errno;close(fd);return fail("index_stream",code);}
  std::string raw(1024*1024+1,'\0');
  const auto n=fread(raw.data(),1,raw.size(),f);
  const bool ok=!ferror(f);
  const int code=errno;
  const auto after=files::descriptor(fd);
  fclose(f);
  if(!ok)return fail("index_read",code);
  if(n>1024*1024||after.kind!=files::Kind::regular||after.bytes!=before.bytes||n!=before.bytes)
    return fail("index_size",after.code);
  raw.resize(n);
  const auto root=json::parse(raw,nullptr,false);
  if(root.is_discarded())return fail("index_parse");
  if(jnum(root,"schema")!=1||!jobj(root,"items").is_array())return fail("index_schema");
  if(valid)*valid=root["items"].size()<=128;
  std::set<std::string> seen;
  for (const auto &j : root["items"]) {
    if (out.size() >= 128)
      break;
    Entry e;
    e.id = jstr(j, "id");
    if (!id_ok(e.id) || !seen.insert(e.id).second) {
      if (valid)
        *valid = false;
      continue;
    }
    e.content_id = jstr(j, "content_id").substr(0, 2048);
    e.type = jstr(j, "type").substr(0, 40);
    e.title = jstr(j, "title").substr(0, 240);
    e.video_id = jstr(j, "video_id").substr(0, 2048);
    e.episode = jstr(j, "episode").substr(0, 160);
    e.status = jstr(j, "status");
    e.error = jstr(j, "error").substr(0, 240);
    e.diagnostic=decode_diagnostic(jobj(j,"diagnostic"));
    const auto season = jnum(j, "season", -1), number = jnum(j, "number", -1),
               added = jnum(j, "added");
    const auto shown_season = jnum(j, "display_season", -1),
               shown_number = jnum(j, "display_number", -1);
    if (!std::isfinite(season) || !std::isfinite(number) ||
        !std::isfinite(shown_season) || !std::isfinite(shown_number) ||
        !std::isfinite(added) || added < 0 || added > 1e15) {
      if (valid)
        *valid = false;
      continue;
    }
    e.season = int(std::clamp(season, -1.0, 10000.0));
    e.number = int(std::clamp(number, -1.0, 100000.0));
    e.display_season = int(std::clamp(shown_season, -1.0, 10000.0));
    e.display_number = int(std::clamp(shown_number, -1.0, 100000.0));
    const double bytes = jnum(j, "bytes");
    if (bytes < 1 || bytes > double(max_file_bytes) || !std::isfinite(bytes)) {
      if (valid)
        *valid = false;
      continue;
    }
    e.bytes = uint64_t(bytes);
    e.added = int64_t(added);
    const auto received = jnum(j,"received");
    e.received = std::isfinite(received) && received >= 0 && received <= bytes ? uint64_t(received) : 0;
    e.partial_owned = jbool(j,"partial_owned");
    e.resume_token = jstr(j,"resume_token");
    if (!e.resume_token.empty() && (e.resume_token.size()!=64 || !std::all_of(e.resume_token.begin(),e.resume_token.end(),[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');}))) {
      if (valid) *valid=false;
      continue;
    }
    const auto &subs = jobj(j,"subtitles");
    if (!subs.is_null() && (!subs.is_array() || subs.size()>4)) { if(valid)*valid=false; continue; }
    if (subs.is_array()) for (const auto &row : subs) {
      SavedSubtitle sub;
      sub.id=jstr(row,"id");sub.lang=jstr(row,"lang").substr(0,16);sub.label=jstr(row,"label").substr(0,120);
      sub.sha256=jstr(row,"sha256");const auto size=jnum(row,"bytes");
      if (!id_ok(sub.id) || sub.sha256.size()!=64 || size<1 || size>max_subtitle_bytes || !std::isfinite(size)) { if(valid)*valid=false; continue; }
      sub.bytes=uint64_t(size);e.subtitles.push_back(std::move(sub));
    }
    out.push_back(std::move(e));
  }
  return out;
}
bool space(const std::string &p,uint64_t needed,std::string* error=nullptr,Diagnostic* report=nullptr) {
 const auto info=storage_info(p);
 const auto free=info.available;
 if(report){const auto policy=report->policy;*report=info.diagnostic;report->required=needed;report->policy=policy;}
 if(!free) {
  if(error)*error="Could not read the app's available download storage. Open Diagnostic summary for details.";
  return false;
 }
 if(needed>UINT64_MAX-reserve || *free<needed+reserve) {
  if(report && report->step==Step::none)report->step=Step::storage_insufficient;
  download_log("[downloads] storage_check stage=insufficient available_bytes=%llu required_bytes=%llu reserve_bytes=%llu",
   (unsigned long long)*free,(unsigned long long)needed,(unsigned long long)reserve);
  if(error)*error="Not enough space in the app's download storage. Choose a smaller video; raising the profile limit does not allocate more space.";
  return false;
 }
 return true;
}

uint64_t decimal(const std::string &s) {
  uint64_t n = 0;
  auto v = trim(s);
  auto r = std::from_chars(v.data(), v.data() + v.size(), n);
  return r.ec == std::errc() && r.ptr == v.data() + v.size() ? n : 0;
}
bool manifest(const std::string &url, const std::string &mime) {
  auto p = lower(url.substr(0, url.find_first_of("?#")));
  auto m = lower(mime);
  return ends_with(p, ".m3u8") || ends_with(p, ".m3u") ||
         ends_with(p, ".mpd") || m.find("mpegurl") != std::string::npos ||
         m.find("dash+xml") != std::string::npos || starts_with(m, "text/") ||
         m.find("json") != std::string::npos ||
         m.find("xml") != std::string::npos;
}
struct Transfer {
  Diagnostic diagnostic;
  long status = 0;
  uint64_t length = 0, range = 0, count = 0, expected = 0;
  std::string location, mime, encoding, head, error, dir, etag, if_range, target;
  uint64_t offset = 0, range_start = 0, range_end = 0;
  bool range_valid = false, retryable = false, restart = false, prepared = false;
  std::function<bool(const std::string&)> prepare;
  std::chrono::steady_clock::time_point deadline=std::chrono::steady_clock::time_point::max();
  FILE *file = nullptr;
  bool probing = false;
  const std::atomic<bool> *cancel = nullptr;
  std::shared_ptr<Job> job;
};
size_t headers(char *p, size_t a, size_t b, void *opaque) {
  auto &t = *static_cast<Transfer *>(opaque);
  const size_t n = a * b;
  if (n > 16384)
    return 0;
  std::string s(p, n);
  if (starts_with(s, "HTTP/")) {
    t.length = t.range = t.range_start = t.range_end = 0;
    t.range_valid = false;
    t.etag.clear();
    t.location.clear();
    t.mime.clear();
    t.encoding.clear();
    auto pos = s.find(' ');
    t.status = pos == std::string::npos
                   ? 0
                   : std::strtol(s.c_str() + pos + 1, nullptr, 10);
    return n;
  }
  const auto colon = s.find(':');
  if (colon == std::string::npos)
    return n;
  const auto k = lower(trim(s.substr(0, colon))), v = trim(s.substr(colon + 1));
  if (k == "content-length")
    t.length = decimal(v);
  else if (k == "location")
    t.location = v;
  else if (k == "content-type")
    t.mime = v;
  else if (k == "etag")
    t.etag = strong_etag(v) ? v : "";
  else if (k == "content-encoding")
    t.encoding = lower(v);
  else if (k == "content-range" && starts_with(v,"bytes ")) {
    const auto dash=v.find('-',6), slash=v.find('/',6);
    if (dash!=std::string::npos && slash!=std::string::npos && dash<slash) {
      const auto first=v.substr(6,dash-6),last=v.substr(dash+1,slash-dash-1),total=v.substr(slash+1);
      t.range_start=decimal(first);t.range_end=decimal(last);t.range=decimal(total);
      t.range_valid=!first.empty() && std::all_of(first.begin(),first.end(),[](char c){return c>='0'&&c<='9';}) &&
        t.range>t.range_end && t.range_end>=t.range_start && t.range<=max_file_bytes;
    }
  }
  return n;
}
size_t body(char *p, size_t a, size_t b, void *opaque) {
  auto &t = *static_cast<Transfer *>(opaque);
  const size_t n = a * b;
  if (t.status < 200 || t.status >= 300)
    return 0;
  if (t.cancel && t.cancel->load())
    return 0;
  if (t.probing) {
    const auto take = std::min(n, size_t(512) - t.head.size());
    t.head.append(p, take);
    return t.head.size() >= 512 ? 0 : n;
  }
  const bool resumed=t.offset>0;
  if (resumed && t.status==200) { t.restart=true; return 0; }
  if ((resumed ? t.status!=206 : t.status!=200) || manifest("",t.mime) ||
      (!t.encoding.empty() && t.encoding!="identity")) {
    t.error="This source is not a complete direct video file.";return 0;
  }
  if (resumed && (!t.range_valid || t.range_start!=t.offset || t.range_end!=t.expected-1 ||
      t.range!=t.expected || t.if_range.empty() || t.etag!=t.if_range)) {
    t.error="The source changed. Choose the video source again.";return 0;
  }
  if (!t.expected || t.count>t.expected || n>t.expected-t.count ||
      (t.length && t.length!=t.expected-t.offset)) {
    t.error="The source file size changed. Choose the source again.";return 0;
  }
  if (!t.prepared) {
    t.prepared=true;
    if (t.prepare && !t.prepare(t.etag)) { t.diagnostic.step=Step::index_write;t.diagnostic.error=errno;t.error="Could not save download recovery data.";return 0; }
  }
  if (t.count == 0 || t.count / (16u << 20) != (t.count + n) / (16u << 20))
    if (!space(t.dir,n,&t.error,&t.diagnostic)) {
      return 0;
    }
  if (t.head.size() < 512) {
    const auto take = std::min(n, size_t(512) - t.head.size());
    t.head.append(p, take);
    if (t.head.size() == 512 && !video_header(t.head)) {
      t.error = "The source did not return a supported video file.";
      return 0;
    }
  }
  if (!t.file || fwrite(p, 1, n, t.file) != n) {
    t.diagnostic.step=Step::file_write;t.diagnostic.error=errno?errno:EIO;
    t.error = "Could not write the download. Check free storage.";
    return 0;
  }
  t.count += n;
  if (t.job)
    t.job->bytes = t.count;
  return n;
}
int progress(void *p, curl_off_t, curl_off_t, curl_off_t, curl_off_t) {
  const auto *t = static_cast<Transfer *>(p);
  return t->cancel && t->cancel->load() ? 1 : 0;
}
std::string redirect(const std::string &from, const std::string &to) {
  CURLU *u = curl_url();
  if (!u)
    return {};
  std::string out;
  char *p = nullptr;
  if (curl_url_set(u, CURLUPART_URL, from.c_str(), 0) == CURLUE_OK &&
      curl_url_set(u, CURLUPART_URL, to.c_str(), 0) == CURLUE_OK &&
      curl_url_get(u, CURLUPART_URL, &p, 0) == CURLUE_OK) {
    out = p;
    curl_free(p);
  }
  curl_url_cleanup(u);
  return out;
}
bool request(const Request &request, bool head, Transfer &t) {
  const auto origin = http_credentials::origin(request.url);
  if (origin.empty() || !feature_http::safe_url(request.url, false)) {
    t.error = "Choose an HTTP or HTTPS direct video source.";
    return false;
  }
  auto target = request.url;
  const bool secure = starts_with(origin, "https:");
  const auto deadline = std::min(t.deadline, std::chrono::steady_clock::now() +
                        std::chrono::seconds(t.probing ? 15 : 10800));
  for (int hop = 0; hop < 9; ++hop) {
    if (!feature_http::safe_url(target, secure)) {
      t.error = "Download redirect used an unsupported or insecure address.";
      return false;
    }
    if (manifest(target, "")) {
      t.error = "Live streams and HLS/DASH playlists cannot be downloaded.";
      return false;
    }
    if (t.cancel && t.cancel->load()) {
      t.error = "Download cancelled.";
      return false;
    }
    const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(
                          deadline - std::chrono::steady_clock::now())
                          .count();
    if (left <= 0) {
      t.error = "Download timed out.";
      return false;
    }
    CURL *c = curl_easy_init();
    if (!c) {
      t.error = "Could not start the download connection.";
      return false;
    }
    t.target=target;
    http_setup_handle(c);
    curl_easy_setopt(c, CURLOPT_URL, target.c_str());
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 0L);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT_MS, 10000L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, long(left));
    curl_easy_setopt(c, CURLOPT_LOW_SPEED_LIMIT, 1024L);
    curl_easy_setopt(c, CURLOPT_LOW_SPEED_TIME, 30L);
    curl_easy_setopt(c, CURLOPT_USERAGENT, kUserAgent);
    if (!http_ca_bundle().empty())
      curl_easy_setopt(c, CURLOPT_CAINFO, http_ca_bundle().c_str());
    curl_easy_setopt(c, CURLOPT_HEADERFUNCTION, headers);
    curl_easy_setopt(c, CURLOPT_HEADERDATA, &t);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, body);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &t);
    curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, progress);
    curl_easy_setopt(c, CURLOPT_XFERINFODATA, &t);
    curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(c, CURLOPT_NOBODY, head ? 1L : 0L);
    std::string range;
    if (t.probing && !head) curl_easy_setopt(c, CURLOPT_RANGE, "0-511");
    else if (t.offset) { range=std::to_string(t.offset)+"-";curl_easy_setopt(c,CURLOPT_RANGE,range.c_str()); }
    curl_slist *list = nullptr;
    list = curl_slist_append(list, "Accept-Encoding: identity");
    if (t.offset && strong_etag(t.if_range)) list=curl_slist_append(list,("If-Range: "+t.if_range).c_str());
    if (http_credentials::origin(target) == origin)
      for (const auto &h : http_credentials::filter(request.headers, target)) {
        const auto colon = h.find(':');
        if (colon == std::string::npos ||
            h.find_first_of("\r\n") != std::string::npos)
          continue;
        const auto key = lower(trim(h.substr(0, colon)));
        if (key == "host" || key == "range" || key == "content-length" ||
            key == "accept-encoding" || key == "connection" || key == "if-range" || key == "if-match")
          continue;
        list = curl_slist_append(list, h.c_str());
      }
    curl_easy_setopt(c, CURLOPT_HTTPHEADER, list);
    const auto rc = curl_easy_perform(c);
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &t.status);
    curl_slist_free_all(list);
    curl_easy_cleanup(c);
    if (t.status >= 300 && t.status < 400 && !t.location.empty()) {
      target = redirect(target, t.location);
      if (target.empty()) {
        t.error = "Invalid download redirect.";
        return false;
      }
      continue;
    }
    if (t.cancel && t.cancel->load()) {
      t.error = "Download cancelled.";
      return false;
    }
    if (manifest(target, t.mime)) {
      t.error = "Live streams and HLS/DASH playlists cannot be downloaded.";
      return false;
    }
    if (t.probing &&
        (rc == CURLE_OK || (rc == CURLE_WRITE_ERROR && t.head.size() == 512)) &&
        (t.status == 200 || t.status == 206))
      return true;
    t.retryable=rc==CURLE_PARTIAL_FILE || rc==CURLE_RECV_ERROR || rc==CURLE_SEND_ERROR ||
      rc==CURLE_COULDNT_CONNECT || rc==CURLE_COULDNT_RESOLVE_HOST || rc==CURLE_OPERATION_TIMEDOUT ||
      t.status==429 || t.status==500 || t.status==502 || t.status==503 || t.status==504;
    if (rc != CURLE_OK || t.status != (t.offset?206:200)) {
      if (t.error.empty())
        t.error = t.status >= 400
                      ? "Download source returned HTTP " +
                            std::to_string(t.status) + "."
                      : "Download connection failed. Choose the source again.";
      return false;
    }
    return true;
  }
  t.error = "Too many download redirects.";
  return false;
}
} // namespace
bool video_header(const std::string &s) {
  const auto mark = [&](size_t p, const char *x) {
    return s.size() >= p + std::strlen(x) &&
           s.compare(p, std::strlen(x), x) == 0;
  };
  const auto b = [&](size_t n) {
    return n < s.size() ? static_cast<unsigned char>(s[n]) : 0;
  };
  return (s.size() >= 16 && mark(4, "ftyp")) ||
         (b(0) == 0x1a && b(1) == 0x45 && b(2) == 0xdf && b(3) == 0xa3) ||
         (mark(0, "RIFF") && mark(8, "AVI ")) ||
         (b(0) == 0x47 && b(188) == 0x47 && b(376) == 0x47) ||
         (b(4) == 0x47 && b(196) == 0x47 && b(388) == 0x47) ||
         (s.size() > 4 && b(0) == 0 && b(1) == 0 && b(2) == 1 && b(3) == 0xba);
}
std::string size_label(uint64_t bytes) {
  char b[40];
  std::snprintf(b, sizeof(b), bytes >= gib ? "%.2f GB" : "%.1f MB",
                bytes >= gib ? double(bytes) / gib
                             : double(bytes) / (1u << 20));
  return b;
}
Probe probe(const Request &r, const std::atomic<bool> *cancel) {
  Transfer t;
  t.probing = true;
  t.cancel = cancel;
  bool ok = request(r, true, t);
  uint64_t bytes = t.length;
  if (!ok || !bytes) {
    t = {};
    t.probing = true;
    t.cancel = cancel;
    ok = request(r, false, t);
    bytes = t.status == 206 ? t.range : t.length;
  }
  Probe p;
  if (!ok)
    p.error =
        t.error.empty() ? "Could not check the source file size." : t.error;
  else if ((t.status==206 && !t.range_valid) || !bytes || bytes > max_file_bytes)
    p.error =
        "The source must report a complete video file no larger than 100 GB.";
  else if (!t.head.empty() && !video_header(t.head))
    p.error = "The source did not return a supported video file.";
  else
    p.bytes = bytes;
  p.etag=t.etag;p.effective_url=t.target;
  return p;
}
bool Store::busy() { return active.load(); }
std::vector<Entry> Store::entries() const {
  std::lock_guard<std::mutex> lock(disk);
  bool valid=false;auto list=read(dir_,&valid);bool changed=false;
  if (valid && !active) for (auto &e:list) if(e.status=="downloading") {
    e.status=regular(path(dir_,e.id),e.bytes)?"ready":"interrupted";
    e.received=e.partial_owned?partial_size(path(dir_,e.id,true)):0;
    if(e.received>e.bytes)e.received=0;
    e.error=e.status=="ready"?"":"Download interrupted. Resume or choose the source again.";
    changed=true;
  }
  if(changed)persist(dir_,list);
  return list;
}
namespace {
uint64_t reserved_bytes(const std::vector<Entry> &list,const std::string &except={}) {
  uint64_t used=0;
  for(const auto &e:list) {
    if(e.id!=except && (e.status=="ready"||e.status=="queued"||e.status=="downloading"||e.partial_owned))used+=e.bytes;
    for(const auto &sub:e.subtitles)used+=sub.bytes;
  }
  return used;
}
}
bool Store::enqueue(Entry e,const Probe &p,uint64_t quota) {
  if(!id_ok(e.id)||!p.ok()||p.bytes>max_file_bytes||quota>max_file_bytes)return false;
  std::lock_guard<std::mutex> lock(disk);
  bool valid=false;ReadFailure failure;auto list=read(dir_,&valid,&failure);if(!valid){report_read_failure(failure);return false;}
  auto it=std::find_if(list.begin(),list.end(),[&](const auto &x){return x.id==e.id;});
  if(it!=list.end() && (it->status=="ready" || (active && active_dir==dir_ && active_id==e.id) ||
      it->content_id!=e.content_id || it->video_id!=e.video_id || it->type!=e.type))return false;
  const auto used=reserved_bytes(list,e.id);
  if(used>quota||p.bytes>quota-used||(it==list.end()&&list.size()>=128))return false;
  if(it==list.end()) {e.added=now_epoch_ms();e.bytes=p.bytes;e.status="queued";e.error.clear();list.push_back(e);}
  else {if(it->bytes!=p.bytes)it->resume_token.clear();it->bytes=p.bytes;it->received=std::min(it->received,it->bytes);it->status="queued";it->error.clear();}
  return persist(dir_,list);
}
bool Store::download(const Request &r,Entry e,const Probe &p,uint64_t quota,const std::shared_ptr<Job> &job) {
  if(!job)return false;
  job->diagnostic={};job->diagnostic.policy=quota;job->diagnostic.required=p.bytes;
  const auto mark=[&](Step step,int code=0){job->diagnostic.step=step;job->diagnostic.error=code;};
  if(job->cancel||!id_ok(e.id)||!p.ok()||p.bytes>max_file_bytes){job->done=true;return false;}
  {std::lock_guard<std::mutex> lock(disk);if(active.exchange(true)){job->done=true;return false;}active_dir=dir_;active_id=e.id;}
  struct Release {
    std::shared_ptr<Job> job;
    ~Release(){std::lock_guard<std::mutex> lock(disk);active_dir.clear();active_id.clear();active=false;job->done=true;}
  } release{job};
  const auto update=[&](const std::function<void(Entry&)> &change) {
    std::lock_guard<std::mutex> lock(disk);bool valid=false;auto list=read(dir_,&valid);
    if(!valid)return false;
    for(auto &row:list)if(row.id==e.id){change(row);return persist(dir_,list);}
    return false;
  };
  {
    std::lock_guard<std::mutex> lock(disk);active_dir=dir_;active_id=e.id;
    bool valid=false;ReadFailure failure;auto list=read(dir_,&valid,&failure);
    if(!valid){report_read_failure(failure);mark(Step::index_read,failure.code);job->error="The download library could not be read. Keep your saved files.";return false;}
    auto it=std::find_if(list.begin(),list.end(),[&](const auto &x){return x.id==e.id;});
    const auto used=reserved_bytes(list,e.id);
    if(quota>max_file_bytes||used>quota||p.bytes>quota-used||(it==list.end()&&list.size()>=128)) {
      mark(Step::storage_insufficient);job->error="Download limit reached. Delete videos or raise the storage limit.";return false;
    }
    if(it!=list.end()) {
      if(it->status=="ready"||it->content_id!=e.content_id||it->video_id!=e.video_id||it->type!=e.type)return false;
      e=*it;
    }
    if(!directory(dir_)){mark(Step::file_open,errno);job->error="Could not create the profile's download folder.";return false;}
    if(e.bytes!=p.bytes)e.resume_token.clear();
    e.bytes=p.bytes;e.status="downloading";e.error.clear();e.diagnostic={};if(!e.added)e.added=now_epoch_ms();
    if(it==list.end())list.push_back(e);else *it=e;
    if(!persist(dir_,list)){mark(Step::index_write,errno);job->error="Could not save the download library.";return false;}
  }
  const auto partial=path(dir_,e.id,true);
  std::string error;bool retryable=false,ok=false;
  const auto end=std::chrono::steady_clock::now()+std::chrono::hours(3);
  for(int attempt=0;attempt<3 && !job->cancel && std::chrono::steady_clock::now()<end;++attempt) {
    if(attempt)for(int tick=0;tick<attempt*20 && !job->cancel;++tick)std::this_thread::sleep_for(std::chrono::milliseconds(50));
    if(job->cancel)break;
    Probe current=attempt?probe(r,&job->cancel):p;
    if(!current.ok() || current.bytes!=p.bytes){error=current.ok()?"The source file size changed. Choose the source again.":current.error;break;}
    uint64_t offset=e.partial_owned?partial_size(partial):0;
    const auto token=resume_key(current.effective_url.empty()?r.url:current.effective_url,current.etag);
    const bool resume=offset>=512 && offset<p.bytes && !token.empty() && token==e.resume_token;
    if(e.partial_owned && !resume) {
      const auto info=files::inspect(partial);
      if(info.kind!=files::Kind::missing && (info.kind!=files::Kind::regular||unlink(partial.c_str())!=0)){mark(Step::file_open,errno);error="The partial download could not be reopened.";break;}
      e.partial_owned=false;e.resume_token.clear();offset=0;
    }
    FILE *file=nullptr;
    if(resume) {
      const auto info=files::inspect(partial);
      if(info.kind==files::Kind::regular && info.bytes==offset) {
        int flags=O_WRONLY|O_APPEND|O_NONBLOCK;
#ifdef O_NOFOLLOW
        flags|=O_NOFOLLOW;
#endif
        const int fd=open(partial.c_str(),flags);
        if(fd>=0){const auto opened=files::descriptor(fd);if(opened.kind==files::Kind::regular&&opened.bytes==offset)file=fdopen(fd,"ab");if(!file)close(fd);}
      }
    } else file=exclusive(partial);
    if(!file){mark(Step::file_open,errno);error="Could not create or reopen the private download file.";break;}
    e.partial_owned=true;
    if(!update([&](Entry &row){row.partial_owned=true;row.status="downloading";row.received=offset;})) {
      mark(Step::index_write,errno);fclose(file);error="Could not save download recovery data.";break;
    }
    if(!space(dir_,p.bytes-offset,&error,&job->diagnostic)){fclose(file);break;}
    Transfer t;t.diagnostic=job->diagnostic;t.deadline=end;t.file=file;t.expected=p.bytes;t.offset=t.count=offset;t.cancel=&job->cancel;t.job=job;t.dir=dir_;
    if(resume) {
      FILE *prior=open_regular(partial,offset);char h[512];const auto n=prior?fread(h,1,sizeof(h),prior):0;if(prior)fclose(prior);
      t.head.assign(h,n);t.if_range=current.etag;
      if(!video_header(t.head)){fclose(file);error="The partial video file changed. Choose the source again.";break;}
    }
    t.prepare=[&](const std::string &etag) {
      const auto next=resume_key(t.target,etag);
      if(offset && (next.empty()||next!=e.resume_token))return false;
      e.resume_token=next;
      return update([&](Entry &row){row.resume_token=next;});
    };
    job->bytes=offset;
    ok=request(r,false,t);
    job->diagnostic=t.diagnostic;
    const auto finish=[&](int result,Step stage){if(result!=0){if(job->diagnostic.step==Step::none)mark(stage,errno?errno:EIO);ok=false;}};
    finish(fflush(file),Step::file_flush);finish(fsync(fileno(file)),Step::file_sync);finish(fclose(file),Step::file_close);t.file=nullptr;
    e.received=partial_size(partial);job->bytes=e.received;
    if(!update([&](Entry &row){row.received=std::min(e.received,row.bytes);row.resume_token=e.resume_token;})) {mark(Step::index_write,errno);error="Could not save download recovery data.";ok=false;break;}
    if(job->cancel){ok=false;break;}
    if(ok && (t.count!=p.bytes || !video_header(t.head))){ok=false;mark(Step::file_incomplete);t.retryable=true;t.error="The video download was incomplete.";}
    if(ok)break;
    error=t.error;retryable=t.retryable||t.restart;
    if(t.restart){e.resume_token.clear();continue;}
    if(!retryable)break;
  }
  if(ok) {
    const auto target=files::inspect(path(dir_,e.id));
    if(target.kind!=files::Kind::missing || rename(partial.c_str(),path(dir_,e.id).c_str())!=0){mark(Step::file_rename,target.kind!=files::Kind::missing?(target.code?target.code:EEXIST):errno);ok=false;}
    if(ok && !update([&](Entry &row){row.status="ready";row.error.clear();row.diagnostic={};row.received=row.bytes;row.partial_owned=false;row.resume_token.clear();})) {
      mark(Step::index_commit,errno);unlink(path(dir_,e.id).c_str());ok=false;
    }
  }
  if(ok)job->diagnostic={};
  if(!ok) {
    if(job->diagnostic.step==Step::none)mark(Step::network);
    const auto received=e.partial_owned?partial_size(partial):0;
    const bool keep=e.partial_owned && received>0 && !job->discard;
    if(e.partial_owned && !keep) {if(files::inspect(partial).kind==files::Kind::regular)unlink(partial.c_str());}
    job->interrupted=!job->discard && (job->cancel||retryable);
    job->error=job->discard?"Download cancelled.":job->interrupted?"Download interrupted. Resume when connected.":
      error.empty()?"Could not finish the download. Check storage and choose the source again.":error;
    update([&](Entry &row){row.status=job->discard?"cancelled":job->interrupted?"interrupted":"failed";row.error=job->error;row.diagnostic=job->diagnostic;
      row.partial_owned=keep;row.received=keep?std::min(received,row.bytes):0;if(!keep)row.resume_token.clear();});
  }
  return ok;
}
bool Store::erase(const std::string &id) {
  if(!id_ok(id))return false;
  std::lock_guard<std::mutex> lock(disk);
  if(active && active_dir==dir_ && active_id==id)return false;
  bool valid=false;auto list=read(dir_,&valid);if(!valid)return false;
  auto it=std::find_if(list.begin(),list.end(),[&](const auto &e){return e.id==id;});if(it==list.end())return false;
  std::vector<std::string> owned={path(dir_,id)};
  if(it->partial_owned)owned.push_back(path(dir_,id,true));
  for(const auto &sub:it->subtitles)owned.push_back(subpath(dir_,id,sub.id));
  for(const auto &file:owned){const auto info=files::inspect(file);if(info.kind!=files::Kind::missing&&info.kind!=files::Kind::regular)return false;}
  for(const auto &file:owned){if(unlink(file.c_str())!=0&&errno!=ENOENT)return false;}
  list.erase(it);return persist(dir_,list);
}
bool Store::save_subtitle(const std::string &id,const std::string &lang,const std::string &label,
                          const std::string &utf8,uint64_t quota,std::string &error) {
  if(!id_ok(id)||utf8.empty()||utf8.size()>max_subtitle_bytes || parse_subtitle_file(utf8,false).empty()) {
    error="That subtitle file is empty or unreadable";return false;
  }
  std::lock_guard<std::mutex> lock(disk);bool valid=false;auto list=read(dir_,&valid);
  auto it=std::find_if(list.begin(),list.end(),[&](const auto &e){return e.id==id&&e.status=="ready";});
  if(!valid||it==list.end()||!regular(path(dir_,id),it->bytes)){error="The downloaded file is missing or incomplete.";return false;}
  SavedSubtitle sub;sub.lang=lang.substr(0,16);sub.label=label.substr(0,120);
  if(sub.label.find("://")!=std::string::npos)sub.label="Subtitles";
  sub.sha256=digest(utf8);sub.id=digest(sub.lang+"\n"+sub.sha256).substr(0,32);sub.bytes=utf8.size();
  if(std::any_of(it->subtitles.begin(),it->subtitles.end(),[&](const auto &old){return old.id==sub.id;}))return true;
  if(it->subtitles.size()>=4){error="Up to four subtitle files can be saved with each video.";return false;}
  const auto used=reserved_bytes(list);
  if(quota>max_file_bytes||used>quota||sub.bytes>quota-used) {error="Not enough free storage for saved subtitles.";return false;}
  if(!space(dir_,sub.bytes,&error))return false;
  const auto target=subpath(dir_,id,sub.id);unsigned char random[8];
  if(RAND_bytes(random,sizeof(random))!=1){error="Could not save the subtitles.";return false;}
  const auto tmp=target+"."+digest(std::string(reinterpret_cast<char*>(random),sizeof(random))).substr(0,16)+".new";
  if(files::inspect(target).kind!=files::Kind::missing){error="Could not save the subtitles.";return false;}
  FILE *file=exclusive(tmp);if(!file){error="Could not save the subtitles.";return false;}
  bool ok=fwrite(utf8.data(),1,utf8.size(),file)==utf8.size();ok=fflush(file)==0&&ok;ok=fsync(fileno(file))==0&&ok;ok=fclose(file)==0&&ok;
  if(ok)ok=rename(tmp.c_str(),target.c_str())==0;
  if(ok){it->subtitles.push_back(sub);ok=persist(dir_,list);if(!ok)unlink(target.c_str());}
  if(!ok){unlink(tmp.c_str());error="Could not save the subtitles.";}
  return ok;
}
std::vector<SavedSubtitle> Store::subtitles(const std::string &id) const {
  std::vector<SavedSubtitle> out;if(!id_ok(id))return out;
  std::lock_guard<std::mutex> lock(disk);
  for(const auto &entry:read(dir_))if(entry.id==id&&entry.status=="ready"&&regular(path(dir_,id),entry.bytes))
    for(auto sub:entry.subtitles) {
      const auto file=subpath(dir_,id,sub.id);if(!regular(file,sub.bytes)||sub.bytes>max_subtitle_bytes)continue;
      FILE *f=open_regular(file,sub.bytes);if(!f)continue;
      std::string body(size_t(sub.bytes)+1,'\0');const auto n=fread(body.data(),1,body.size(),f);const bool good=!ferror(f);fclose(f);body.resize(n);
      if(!good||n!=sub.bytes||digest(body)!=sub.sha256||parse_subtitle_file(body,false).empty())continue;
      sub.text=std::move(body);out.push_back(std::move(sub));
    }
  return out;
}
std::string Store::playback_path(const std::string &id) const {
  if (!id_ok(id))
    return {};
  std::lock_guard<std::mutex> lock(disk);
  for (const auto &e : read(dir_))
    if (e.id == id && e.status == "ready") {
      auto p = path(dir_, id);
      if (!regular(p, e.bytes))
        return {};
      FILE *f = open_regular(p,e.bytes);
      if (!f)
        return {};
      char h[512];
      const auto n = fread(h, 1, sizeof(h), f);
      fclose(f);
      return video_header(std::string(h, n)) ? p : "";
    }
  return {};
}
} // namespace sx::downloads
