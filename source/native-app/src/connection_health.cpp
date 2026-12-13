// SPDX-License-Identifier: GPL-3.0-or-later
#include "connection_health.h"
#include <algorithm>
#include <chrono>
#include <curl/curl.h>
namespace connection_health {
const char* label(Status s) {
 switch(s) {
 case Status::reachable:return "Reachable (metadata only)";
 case Status::redirect:return "Redirect; destination not tested";
 case Status::unsupported:return "Server does not support this check";
 case Status::authentication:return "Access denied; check account or subscription";
 case Status::missing:return "Endpoint not found";
 case Status::server:return "Server error";
 case Status::dns:return "DNS lookup failed";
 case Status::tls:return "TLS verification or connection failed";
 case Status::timeout:return "Connection timed out";
 case Status::network:return "Network connection failed";
 case Status::cancelled:return "Cancelled";
 case Status::not_checked:return "Not checked";
 }
 return "Not checked";
}
std::vector<Item> check(const std::vector<Endpoint>& endpoints,const std::atomic<bool>* cancel,const feature_http::Request& request) {
 std::vector<Item> items;
 const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(30);
 for(size_t n=0;n<endpoints.size() && n<24;++n) {
  const auto& endpoint=endpoints[n];Item item{endpoint.kind,endpoint.number};
  const auto remaining=std::chrono::duration_cast<std::chrono::milliseconds>(deadline-std::chrono::steady_clock::now()).count();
  if(cancel&&*cancel)item.status=Status::cancelled;
  else if(remaining>0 && feature_http::safe_url(endpoint.url,false)) {
   feature_http::Query q;q.url=endpoint.url;q.method="HEAD";q.https_only=false;q.limit=1024;q.timeout_ms=std::min<long>(5000,remaining);
   const auto r=request?request(q,cancel):feature_http::perform(q,cancel);item.http=r.status;
   if(cancel&&*cancel)item.status=Status::cancelled;
   else if(r.transport_code==CURLE_COULDNT_RESOLVE_HOST)item.status=Status::dns;
   else if(r.transport_code==CURLE_OPERATION_TIMEDOUT)item.status=Status::timeout;
   else if(r.transport_code==CURLE_PEER_FAILED_VERIFICATION||r.transport_code==CURLE_SSL_CONNECT_ERROR||r.transport_code==CURLE_SSL_CACERT_BADFILE)item.status=Status::tls;
   else if(!r.error.empty())item.status=Status::network;
   else if(r.status>=200&&r.status<300)item.status=Status::reachable;
   else if(r.status>=300&&r.status<400)item.status=Status::redirect;
   else if(r.status==401||r.status==403)item.status=Status::authentication;
   else if(r.status==404||r.status==410)item.status=Status::missing;
   else if(r.status==405||r.status==501)item.status=Status::unsupported;
   else if(r.status>=500)item.status=Status::server;
   else item.status=Status::network;
  }
  items.push_back(item);
 }
 return items;
}
std::string report(const std::vector<Item>& items) {
 std::string out="Connection health\nChecks cover metadata reachability, not channel playback, playlist validity or account authentication. Redirects are not followed.\n";
 for(size_t n=0;n<items.size()&&n<24;++n) {
  const auto& item=items[n];
  out+=std::string(item.kind==Kind::tv?"TV source ":item.kind==Kind::guide?"Guide ":"Addon ")+std::to_string(std::min(item.number,999u))+": "+label(item.status);
  if(item.http>=100&&item.http<=599)out+=" (HTTP "+std::to_string(item.http)+")";
  out+='\n';
 }
 return out;
}
}
