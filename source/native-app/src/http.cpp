#include "http.h"

#include <curl/curl.h>
#include <algorithm>
#include <chrono>
#include <limits>
#include <map>
#include <mutex>

#include "util.h"

const char* kUserAgent = "NuvioMaxd/0.5.28 (PlayStation 5; native)";

static std::string g_ca_bundle;

namespace {
// Only DNS addresses are shared. Connections, cookies, headers and credentials
// remain private to each easy handle. Warm playback/CDN lookups can be reused
// by range workers and subtitle requests instead of starting resolver threads
// for every parallel connection. Curl's normal 60-second expiry is retained.
struct DnsCache {
    std::mutex locks[CURL_LOCK_DATA_LAST];
    CURLSH* handle=nullptr;
    DnsCache() {
        handle=curl_share_init();
        if(!handle)return;
        if(curl_share_setopt(handle,CURLSHOPT_USERDATA,this)!=CURLSHE_OK ||
           curl_share_setopt(handle,CURLSHOPT_LOCKFUNC,lock)!=CURLSHE_OK ||
           curl_share_setopt(handle,CURLSHOPT_UNLOCKFUNC,unlock)!=CURLSHE_OK ||
           curl_share_setopt(handle,CURLSHOPT_SHARE,CURL_LOCK_DATA_DNS)!=CURLSHE_OK) {
            curl_share_cleanup(handle);handle=nullptr;
        }
    }
    ~DnsCache(){if(handle)curl_share_cleanup(handle);}
    static void lock(CURL*,curl_lock_data data,curl_lock_access,void* opaque) {
        if(data>CURL_LOCK_DATA_NONE && data<CURL_LOCK_DATA_LAST)
            static_cast<DnsCache*>(opaque)->locks[data].lock();
    }
    static void unlock(CURL*,curl_lock_data data,void* opaque) {
        if(data>CURL_LOCK_DATA_NONE && data<CURL_LOCK_DATA_LAST)
            static_cast<DnsCache*>(opaque)->locks[data].unlock();
    }
};
}

std::string HttpResponse::describe() const {
	if (!error.empty()) return error;
	if (status == 0) return "no response";
	return "HTTP " + std::to_string(status);
}

void http_init(const std::string& ca_bundle_path) {
	curl_global_init(CURL_GLOBAL_ALL);
	g_ca_bundle = ca_bundle_path;
	dlog("curl %s, CA bundle %s (%s)", curl_version(), ca_bundle_path.c_str(),
	     file_exists(ca_bundle_path) ? "found" : "MISSING");
}

const std::string& http_ca_bundle() { return g_ca_bundle; }

#ifdef PLATFORM_PS5_NATIVE
#include "../native/console_curl.h"

static int on_socket(void*, curl_socket_t s, curlsocktype) {
	console_curl_nonblocking(s);  // without it a finished request can hang
	return CURL_SOCKOPT_OK;
}
#endif

void http_setup_handle(void* curl) {
	// All clients, including JavaScript providers, must use the console DNS route.
	curl_easy_setopt(static_cast<CURL*>(curl), CURLOPT_IPRESOLVE, CURL_IPRESOLVE_V4);
#ifdef PLATFORM_PS5_NATIVE
	curl_easy_setopt(static_cast<CURL*>(curl), CURLOPT_SOCKOPTFUNCTION, on_socket);
#else
	(void)curl;
#endif
}

void http_share_playback_dns(void* curl) {
    static DnsCache dns;
    if(dns.handle)curl_easy_setopt(static_cast<CURL*>(curl),CURLOPT_SHARE,dns.handle);
}

struct BodySink {
	std::string* body;
	size_t limit;
	bool oversized=false;
};
static size_t write_cb(char* ptr, size_t size, size_t nmemb, void* userdata) {
	auto& sink = *static_cast<BodySink*>(userdata);
	if (size && nmemb > std::numeric_limits<size_t>::max() / size) return 0;
	const size_t bytes = size * nmemb;
	if (bytes > sink.limit - sink.body->size()) { sink.oversized=true; return 0; }
	sink.body->append(ptr, bytes);
	return bytes;
}

static size_t header_cb(char* ptr, size_t size, size_t nmemb, void* userdata) {
	auto* response = static_cast<HttpResponse*>(userdata);
	const size_t length = size * nmemb;
	const std::string line(ptr, length);
	// A redirect's Date must not substitute for a missing final response Date.
	if (starts_with(line, "HTTP/")) response->server_epoch = 0;
	if (starts_with(lower(line), "date:")) {
		const std::string value = trim(line.substr(5));
		const time_t epoch = curl_getdate(value.c_str(), nullptr);
		response->server_epoch = epoch > 0 ? double(epoch) : 0;
	}
	return length;
}

static int progress_cb(void* clientp, curl_off_t, curl_off_t, curl_off_t, curl_off_t) {
	auto* cancel = static_cast<const std::atomic<bool>*>(clientp);
	return (cancel && cancel->load()) ? 1 : 0;
}

// A subtitle hop supplies a private, already resolved address. The URL keeps
// its hostname for SNI, certificate verification and HTTP Host. Neither the
// override nor a connection/cookie jar is shared with other requests.
struct SubtitleRoute {
    std::string address;
    std::chrono::steady_clock::time_point deadline;
    std::string redirect;
    CURLcode result=CURLE_FAILED_INIT;
};

static HttpResponse perform(const std::string& url, const std::string* post_body, long timeout_s,
                            const std::atomic<bool>* cancel, const std::vector<std::string>& headers, bool https_only = false,
                            const std::string& content_type = "application/json", bool redirects = true,
                            bool subtitle = false, size_t body_limit = 0, SubtitleRoute* route = nullptr) {
	HttpResponse r;
	if (cancel && cancel->load()) { r.error="cancelled"; return r; }
	CURL* c = curl_easy_init();
	if (!c) {
		r.error = "curl_easy_init failed";
		return r;
	}
	char errbuf[CURL_ERROR_SIZE] = {0};
	struct curl_slist* resolved = route ? curl_slist_append(nullptr,route->address.c_str()) : nullptr;
	if(route && !resolved) {
		route->result=CURLE_OUT_OF_MEMORY;r.error=curl_easy_strerror(route->result);
		curl_easy_cleanup(c);return r;
	}
	BodySink sink{&r.body, body_limit ? body_limit : subtitle ? 8u * 1024 * 1024 : 64u * 1024 * 1024};
	struct curl_slist* hdrs = nullptr;
	for (auto& h : headers) hdrs = curl_slist_append(hdrs, h.c_str());
	if (post_body) hdrs = curl_slist_append(hdrs, ("Content-Type: " + content_type).c_str());

	curl_easy_setopt(c, CURLOPT_URL, url.c_str());
	curl_easy_setopt(c, CURLOPT_USERAGENT, kUserAgent);
	curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, redirects ? 1L : 0L);
	curl_easy_setopt(c, CURLOPT_MAXREDIRS, 8L);
	curl_easy_setopt(c, CURLOPT_PROTOCOLS_STR, https_only ? "https" : "http,https");
	curl_easy_setopt(c, CURLOPT_REDIR_PROTOCOLS_STR, https_only ? "https" : "http,https");
	curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, "");  // whatever curl was built with (gzip, br)
	curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, subtitle ? 30L : 10L);
	curl_easy_setopt(c, CURLOPT_TIMEOUT, timeout_s);
	curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
	curl_easy_setopt(c, CURLOPT_ERRORBUFFER, errbuf);
	curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, write_cb);
	curl_easy_setopt(c, CURLOPT_WRITEDATA, &sink);
	curl_easy_setopt(c, CURLOPT_HEADERFUNCTION, header_cb);
	curl_easy_setopt(c, CURLOPT_HEADERDATA, &r);
	if (!g_ca_bundle.empty() && file_exists(g_ca_bundle)) curl_easy_setopt(c, CURLOPT_CAINFO, g_ca_bundle.c_str());
	http_setup_handle(c);
    if(subtitle && !route)http_share_playback_dns(c);
    if(route)curl_easy_setopt(c,CURLOPT_RESOLVE,resolved);
	if (cancel) {
		curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);
		curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, progress_cb);
		curl_easy_setopt(c, CURLOPT_XFERINFODATA, (void*)cancel);
	}
	if (hdrs) curl_easy_setopt(c, CURLOPT_HTTPHEADER, hdrs);
	if (post_body) {
		curl_easy_setopt(c, CURLOPT_POST, 1L);
		curl_easy_setopt(c, CURLOPT_POSTFIELDS, post_body->c_str());
		curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE, long(post_body->size()));
	}

	CURLcode rc = CURLE_OK;
	const auto deadline = route ? route->deadline : std::chrono::steady_clock::now() + std::chrono::seconds(timeout_s);
	for (int attempt=0; attempt<(subtitle && !route ? 2 : 1); ++attempt) {
		if (cancel && cancel->load()) { rc=CURLE_ABORTED_BY_CALLBACK; break; }
		if (subtitle) {
			const auto remaining=std::chrono::duration_cast<std::chrono::milliseconds>(deadline-std::chrono::steady_clock::now()).count();
			if (remaining<=0) { rc=CURLE_OPERATION_TIMEDOUT; break; }
			curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, long(remaining));
			curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT_MS, long(std::min<int64_t>(30000,remaining)));
            // Reuse positive playback/CDN results on the first attempt. A DNS
            // retry bypasses cached failures and performs a fresh lookup.
            curl_easy_setopt(c, CURLOPT_DNS_CACHE_TIMEOUT, attempt ? 0L : 60L);
		}
		r = HttpResponse{}; sink.oversized=false; errbuf[0]='\0';
		rc = curl_easy_perform(c);
		curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &r.status);
		const bool transient = rc==CURLE_COULDNT_RESOLVE_HOST || rc==CURLE_COULDNT_CONNECT || rc==CURLE_OPERATION_TIMEDOUT;
		// Download services often redirect to a different CDN hostname. Curl
		// retains the redirect status if resolving/connecting that host fails.
		const bool no_final_response = r.status==0 || (r.status>=300 && r.status<400);
		if (!subtitle || rc==CURLE_OK || !transient || !no_final_response || !r.body.empty() || (cancel && cancel->load())) break;
	}
	if (rc != CURLE_OK) {
		// Curl's detailed buffer may include a private subtitle URL/hostname.
		r.error = body_limit ? (sink.oversized ? (body_limit==1024u*1024 ? "Source manifest exceeds 1 MiB" : "Source manifest exceeds 64 MiB") : curl_easy_strerror(rc)) :
            subtitle ? (sink.oversized ? "Subtitle file is too large" : curl_easy_strerror(rc)) : (errbuf[0] ? errbuf : curl_easy_strerror(rc));
		if (cancel && cancel->load()) r.error = "cancelled";
		char* ip = nullptr;
		curl_easy_getinfo(c, CURLINFO_PRIMARY_IP, &ip);
		dlog("http: %s failed (curl %d)", post_body ? "POST" : "GET", int(rc));
	}
	curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &r.status);
	char* ct = nullptr;
	if (curl_easy_getinfo(c, CURLINFO_CONTENT_TYPE, &ct) == CURLE_OK && ct) r.content_type = ct;
	if(route) {
		char* next=nullptr;
		curl_easy_getinfo(c,CURLINFO_REDIRECT_URL,&next);
		if(next) {
			const size_t length=strnlen(next,8193);
			if(length>8192) {rc=CURLE_URL_MALFORMAT;r.error=curl_easy_strerror(rc);}
			else route->redirect.assign(next,length);
		}
		route->result=rc;
	}
	if (hdrs) curl_slist_free_all(hdrs);
	curl_easy_cleanup(c);
	if(resolved)curl_slist_free_all(resolved);
	return r;
}

#ifdef PLATFORM_PS5_NATIVE
namespace {
CURLcode subtitle_target(const std::string& url,std::string& host,std::string& port) {
    if(url.empty() || url.size()>8192)return CURLE_URL_MALFORMAT;
    CURLU* parsed=curl_url();
    if(!parsed)return CURLE_OUT_OF_MEMORY;
    const auto part=[&](CURLUPart which,std::string& out,unsigned flags=0) {
        char* value=nullptr;const auto rc=curl_url_get(parsed,which,&value,flags);
        if(rc==CURLUE_OK && value)out=value;
        curl_free(value);return rc==CURLUE_OK;
    };
    std::string scheme;
    CURLcode result=CURLE_URL_MALFORMAT;
    if(curl_url_set(parsed,CURLUPART_URL,url.c_str(),CURLU_NON_SUPPORT_SCHEME)==CURLUE_OK &&
       part(CURLUPART_SCHEME,scheme)) {
        if(scheme!="http" && scheme!="https")result=CURLE_UNSUPPORTED_PROTOCOL;
        else if(part(CURLUPART_HOST,host) && part(CURLUPART_PORT,port,CURLU_DEFAULT_PORT))
            result=host.size()<=253 && host.find(':')==std::string::npos ? CURLE_OK : CURLE_COULDNT_RESOLVE_HOST;
    }
    curl_url_cleanup(parsed);return result;
}

HttpResponse console_subtitle(const std::string& url,const std::atomic<bool>* cancel) {
    const auto begin=std::chrono::steady_clock::now();
    const auto deadline=begin+std::chrono::seconds(60);
    const auto remaining=[&] {return std::chrono::duration_cast<std::chrono::milliseconds>(deadline-std::chrono::steady_clock::now()).count();};
    HttpResponse response;
    CURLcode code=CURLE_OK;
    const char* stage="dns";
    int attempts=0,redirects=0,native_error=0;
    // One fresh retry for a resolver/connect timeout before a final response.
    // All hops and both attempts share this single 60-second deadline.
    for(int attempt=0;attempt<2;++attempt) {
        ++attempts;
        bool final_response=false;
        std::map<std::string,std::string> addresses;
        std::string target=url;
        for(int hop=0;hop<=8;++hop) {
            response=HttpResponse{};
            if(cancel && cancel->load()) {code=CURLE_ABORTED_BY_CALLBACK;break;}
            if(remaining()<=0) {code=CURLE_OPERATION_TIMEDOUT;break;}
            std::string host,port;
            stage="url";code=subtitle_target(target,host,port);
            if(code!=CURLE_OK)break;
            stage="dns";native_error=0;
            auto found=addresses.find(host);
            if(found==addresses.end()) {
                char address[16]={0};
                const auto budget=std::min<int64_t>(5000,remaining());
                if(budget<=0) {code=CURLE_OPERATION_TIMEDOUT;break;}
                native_error=console_curl_resolve_ipv4(host.c_str(),address,sizeof(address),int(budget));
                if(cancel && cancel->load()) {code=CURLE_ABORTED_BY_CALLBACK;break;}
                if(remaining()<=0) {code=CURLE_OPERATION_TIMEDOUT;break;}
                if(native_error || !address[0]) {code=CURLE_COULDNT_RESOLVE_HOST;break;}
                found=addresses.emplace(host,address).first;
            }
            SubtitleRoute route{host+":"+port+":"+found->second,deadline,{},CURLE_FAILED_INIT};
            stage="transfer";
            response=perform(target,nullptr,60,cancel,{},false,"application/json",false,true,0,&route);
            code=route.result;
            if(code!=CURLE_OK)break;
            if(response.status>=300 && response.status<400 && !route.redirect.empty()) {
                if(hop==8) {code=CURLE_TOO_MANY_REDIRECTS;break;}
                target=std::move(route.redirect);++redirects;
                continue;
            }
            // A final HTTP response (including 4xx/5xx) is never retried as DNS.
            stage="http";
            final_response=true;break;
        }
        if(final_response)break;
        if(cancel && cancel->load())break;
        const bool transient=code==CURLE_COULDNT_RESOLVE_HOST || code==CURLE_COULDNT_CONNECT || code==CURLE_OPERATION_TIMEDOUT;
        const bool no_final_response=response.status==0 || (response.status>=300 && response.status<400);
        if(!transient || !no_final_response || !response.body.empty())break;
    }
    if(cancel && cancel->load())response.error="cancelled";
    else if(code!=CURLE_OK && response.error.empty())response.error=curl_easy_strerror(code);
    const auto elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-begin).count();
    // Counts and phases only: no hostname, URL, credentials or subtitle text.
    dlog("subtitles: console DNS route stage=%s attempts=%d redirects=%d curl=%d native_dns=%d http=%ld bytes=%zu elapsed_ms=%lld",
         stage,attempts,redirects,int(code),native_error,response.status,response.body.size(),static_cast<long long>(elapsed));
    return response;
}
} // namespace
#endif

HttpResponse http_get(const std::string& url, long timeout_s, const std::atomic<bool>* cancel,
                      const std::vector<std::string>& headers) {
	return perform(url, nullptr, timeout_s, cancel, headers);
}

HttpResponse http_get_subtitle(const std::string& url, const std::atomic<bool>* cancel) {
#ifdef PLATFORM_PS5_NATIVE
	return console_subtitle(url,cancel);
#else
	return perform(url, nullptr, 60, cancel, {}, false, "application/json", true, true);
#endif
}

HttpResponse http_post_json(const std::string& url, const std::string& body, long timeout_s,
                            const std::atomic<bool>* cancel, const std::vector<std::string>& headers) {
	return perform(url, &body, timeout_s, cancel, headers);
}

HttpResponse http_get_https(const std::string& url, long timeout_s, const std::atomic<bool>* cancel,
                            const std::vector<std::string>& headers) {
	return perform(url, nullptr, timeout_s, cancel, headers, true);
}

HttpResponse http_get_manifest(const std::string& url, long timeout_s,
                               const std::atomic<bool>* cancel, bool pinned_repository) {
    return perform(url, nullptr, std::clamp(timeout_s, 1L, 15L), cancel, {},
                   pinned_repository, "application/json", !pinned_repository, false,
                   pinned_repository ? 1024u * 1024 : 64u * 1024 * 1024);
}

HttpResponse http_provider_request(const std::string& url, const std::string* body,
                                  const std::string& content_type, const std::vector<std::string>& headers,
                                  const std::atomic<bool>* cancel) {
	return perform(url, body, 25, cancel, headers, true, content_type, false);
}
