// Anonymous, bounded checks of configured metadata endpoints, never video streams.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "feature_http.h"
namespace connection_health {
enum class Kind { tv,guide,addon };
enum class Status { reachable,redirect,unsupported,authentication,missing,server,dns,tls,timeout,network,cancelled,not_checked };
struct Endpoint { Kind kind; unsigned number; std::string url; };
struct Item { Kind kind; unsigned number; Status status=Status::not_checked; long http=0; };
std::vector<Item> check(const std::vector<Endpoint>&,const std::atomic<bool>*,const feature_http::Request& request={});
const char* label(Status);
std::string report(const std::vector<Item>&);
}
