// Metadata/yEnc plus stored RAR4/5 mapping. RAR header layout adapted from
// NuvioMedia/nuvio-usenet-engine aaaf67ef1fd08db4c8e6202816f7a2d51ae10452,
// internal/engine/rar.go (GPL-3.0-or-later); see third_party/usenet-reference.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "usenet_data.hpp"
#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstring>
#include <curl/curl.h>
#include <expat.h>
#include <limits>
#include <map>
#include <zlib.h>
namespace usenet {
namespace {
uint64_t number(std::string_view s, uint64_t limit = UINT64_MAX) {
  uint64_t n = 0;
  auto r = std::from_chars(s.data(), s.data() + s.size(), n);
  if (s.empty() || r.ec != std::errc{} || r.ptr != s.data() + s.size() ||
      n > limit)
    throw Error{Code::nzb};
  return n;
}
std::string local(const char *name) {
  std::string s = name ? name : "";
  auto p = s.find_last_of('|');
  return p == s.npos ? s : s.substr(p + 1);
}
std::string attr(const XML_Char **a, const char *key) {
  for (; a && *a; a += 2)
    if (local(a[0]) == key)
      return a[1];
  return {};
}
bool safe_name(const std::string &s) {
  if (s.empty() || s.size() > 4096 || s.find('\0') != s.npos)
    return false;
  for (unsigned char c : s)
    if (c < 32 || c == 127)
      return false;
  return true;
}
struct Xml {
  XML_Parser p = nullptr;
  bool failed = false, nzb = false, in_file = false, in_segment = false,
       in_item = false;
  size_t count = 0;
  unsigned depth = 0;
  std::string tag, text, base;
  NzbFile file;
  Segment segment;
  Release release;
  std::vector<NzbFile> files;
  std::vector<Release> releases;
  explicit Xml(bool n) : nzb(n) {
    p = XML_ParserCreateNS(nullptr, '|');
    if (!p)
      throw Error{Code::nzb};
    XML_SetUserData(p, this);
    XML_SetElementHandler(p, start, end);
    XML_SetCharacterDataHandler(p, chars);
    XML_SetStartDoctypeDeclHandler(p, doctype);
    XML_SetParamEntityParsing(p, XML_PARAM_ENTITY_PARSING_NEVER);
    XML_SetExternalEntityRefHandler(
        p, +[](XML_Parser, const XML_Char *, const XML_Char *, const XML_Char *,
               const XML_Char *) { return int(XML_STATUS_ERROR); });
  }
  ~Xml() { XML_ParserFree(p); }
  void bad() {
    failed = true;
    XML_StopParser(p, XML_FALSE);
  }
  static void doctype(void *v, const XML_Char *name, const XML_Char *,
                      const XML_Char *, int internal) {
    auto &x = *static_cast<Xml *>(v);
    // NZB generators commonly declare the public DTD. Never load it.
    // Internal subsets and every external entity reference remain forbidden.
    if (internal || local(name) != (x.nzb ? "nzb" : "rss"))
      x.bad();
  }
  static void start(void *v, const XML_Char *name, const XML_Char **a) {
    auto &x = *static_cast<Xml *>(v);
    try {
      if (++x.depth > 32)
        throw Error{Code::nzb};
      const auto n = local(name);
      x.tag = n;
      x.text.clear();
      if (x.nzb) {
        if (n == "file") {
          if (x.in_file || x.files.size() >= max_files)
            throw Error{Code::nzb};
          x.in_file = true;
          x.file = {};
          x.file.name = attr(a, "subject");
          auto q = x.file.name.find('"'),
               z = q == std::string::npos ? q : x.file.name.find('"', q + 1);
          if (z != q && z != std::string::npos)
            x.file.name = x.file.name.substr(q + 1, z - q - 1);
        } else if (n == "segment") {
          if (!x.in_file || x.in_segment || ++x.count > max_segments)
            throw Error{Code::nzb};
          x.in_segment = true;
          x.segment = {};
          x.segment.number = unsigned(number(attr(a, "number"), max_segments));
          if (!x.segment.number)
            throw Error{Code::nzb};
        }
      } else {
        if (n == "error")
          throw Error{Code::indexer};
        if (n == "item") {
          if (x.in_item || x.releases.size() >= 1000)
            throw Error{Code::indexer};
          x.in_item = true;
          x.release = {};
        } else if (x.in_item && n == "enclosure") {
          if (attr(a, "type").find("nzb") != std::string::npos ||
              x.release.url.empty())
            x.release.url = attr(a, "url");
          const auto size = attr(a, "length");
          if (!size.empty())
            x.release.bytes = number(size, max_file);
        } else if (x.in_item && n == "attr" && attr(a, "name") == "size") {
          auto size = attr(a, "value");
          if (!size.empty())
            x.release.bytes = number(size, max_file);
        }
      }
    } catch (...) {
      x.bad();
    }
  }
  static void chars(void *v, const XML_Char *s, int n) {
    auto &x = *static_cast<Xml *>(v);
    if (n < 0 || size_t(n) > 16384 - x.text.size()) {
      x.bad();
      return;
    }
    x.text.append(s, size_t(n));
  }
  static void end(void *v, const XML_Char *name) {
    auto &x = *static_cast<Xml *>(v);
    try {
      const auto n = local(name);
      if (x.nzb) {
        if (n == "segment") {
          auto id = trim(x.text);
          if (id.size() > 2 && id.front() == '<' && id.back() == '>')
            id = id.substr(1, id.size() - 2);
          if (id.empty() || id.size() > 998 ||
              id.find_first_of("<> \t\r\n") != id.npos)
            throw Error{Code::nzb};
          x.segment.id = id;
          x.file.segments.push_back(x.segment);
          x.in_segment = false;
        } else if (n == "file") {
          if (!x.in_file || x.in_segment || x.file.segments.empty() ||
              !safe_name(x.file.name))
            throw Error{Code::nzb};
          std::sort(
              x.file.segments.begin(), x.file.segments.end(),
              [](const auto &a, const auto &b) { return a.number < b.number; });
          for (size_t i = 1; i < x.file.segments.size(); ++i)
            if (x.file.segments[i].number == x.file.segments[i - 1].number)
              throw Error{Code::nzb};
          x.files.push_back(std::move(x.file));
          x.in_file = false;
        }
      } else if (x.in_item) {
        if (n == "title")
          x.release.title = trim(x.text);
        else if (n == "link" && x.release.url.empty())
          x.release.url = trim(x.text);
        else if (n == "size" && !trim(x.text).empty())
          x.release.bytes = number(trim(x.text), max_file);
        else if (n == "item") {
          if (!feature_http::safe_url(x.release.url, false) &&
              !x.release.url.empty()) {
            CURLU *u = curl_url();
            char *resolved = nullptr;
            if (u &&
                curl_url_set(u, CURLUPART_URL, x.base.c_str(), 0) ==
                    CURLUE_OK &&
                curl_url_set(u, CURLUPART_URL, x.release.url.c_str(), 0) ==
                    CURLUE_OK &&
                curl_url_get(u, CURLUPART_URL, &resolved, 0) == CURLUE_OK)
              x.release.url = resolved;
            if (resolved)
              curl_free(resolved);
            if (u)
              curl_url_cleanup(u);
          }
          if (safe_name(x.release.title) &&
              feature_http::safe_url(x.release.url, false))
            x.releases.push_back(std::move(x.release));
          x.in_item = false;
        }
      }
      if (!x.depth)
        throw Error{Code::nzb};
      --x.depth;
      x.tag.clear();
      x.text.clear();
    } catch (...) {
      x.bad();
    }
  }
  void parse(const std::string &data) {
    if (data.empty() || data.size() > max_nzb ||
        XML_Parse(p, data.data(), int(data.size()), XML_TRUE) !=
            XML_STATUS_OK ||
        failed || in_file || in_segment || in_item)
      throw Error{nzb ? Code::nzb : Code::indexer};
  }
};
std::map<std::string, std::string> fields(std::string_view line) {
  std::map<std::string, std::string> out;
  size_t p = line.find(' ');
  while (p != line.npos && p < line.size()) {
    while (p < line.size() && line[p] == ' ')
      ++p;
    auto e = line.find('=', p);
    if (e == line.npos)
      break;
    auto key = std::string(line.substr(p, e - p));
    auto z = key == "name" ? line.size() : line.find(' ', e + 1);
    out[key] = std::string(line.substr(e + 1, z == line.npos ? z : z - e - 1));
    p = z;
  }
  return out;
}
uint32_t crc(const uint8_t *p, size_t n) {
  return uint32_t(crc32(0, p, uInt(n)));
}
uint16_t u16(const Bytes &b, size_t p) {
  if (p + 2 > b.size())
    throw Error{Code::archive};
  return b[p] | uint16_t(b[p + 1]) << 8;
}
uint32_t u32(const Bytes &b, size_t p) {
  if (p + 4 > b.size())
    throw Error{Code::archive};
  return b[p] | uint32_t(b[p + 1]) << 8 | uint32_t(b[p + 2]) << 16 |
         uint32_t(b[p + 3]) << 24;
}
struct Vint {
  const Bytes &b;
  size_t p = 0;
  uint64_t num() {
    uint64_t n = 0;
    for (unsigned shift = 0; shift < 64; shift += 7) {
      if (p >= b.size())
        throw Error{Code::archive};
      const uint8_t c = b[p++];
      if (shift == 63 && c > 1)
        throw Error{Code::archive};
      n |= uint64_t(c & 127) << shift;
      if (!(c & 128))
        return n;
    }
    throw Error{Code::archive};
  }
  void skip(size_t n) {
    if (n > b.size() - p)
      throw Error{Code::archive};
    p += n;
  }
};
struct Block {
  std::string name;
  uint64_t data = 0, packed = 0, unpacked = 0, next = 0;
  bool file = false, directory = false, before = false, after = false,
       end = false;
};
Bytes exact(const Read &read, size_t file, uint64_t pos, size_t n,
            uint64_t size) {
  if (pos > size || n > size - pos)
    throw Error{Code::archive};
  auto b = read(file, pos, n);
  if (b.size() != n)
    throw Error{Code::archive};
  return b;
}
Block block4(const Read &read, const Volume &volume, uint64_t pos) {
  auto b = exact(read, volume.file, pos, 7, volume.size);
  const auto n = u16(b, 5);
  if (n < 7)
    throw Error{Code::archive};
  b = exact(read, volume.file, pos, n, volume.size);
  if (uint16_t(crc(b.data() + 2, b.size() - 2)) != u16(b, 0))
    throw Error{Code::archive};
  Block out;
  const auto flags = u16(b, 3);
  const auto kind = b[2];
  out.data = pos + n;
  if (flags & 0x8000)
    out.packed = u32(b, 7);
  if (kind == 0x73 && (flags & 0x80))
    throw Error{Code::encrypted};
  out.end = kind == 0x7b;
  if (kind == 0x74) {
    if (b.size() < 32)
      throw Error{Code::archive};
    if (b[25] != 0x30)
      throw Error{Code::compressed};
    if (flags & 4)
      throw Error{Code::encrypted};
    out.file = true;
    out.before = flags & 1;
    out.after = flags & 2;
    out.directory = (flags & 0xe0) == 0xe0;
    out.packed = u32(b, 7);
    out.unpacked = u32(b, 11);
    size_t at = 32;
    const auto length = u16(b, 26);
    if (flags & 0x100) {
      out.packed |= uint64_t(u32(b, 32)) << 32;
      out.unpacked |= uint64_t(u32(b, 36)) << 32;
      at = 40;
    }
    if (at > b.size() || length > b.size() - at)
      throw Error{Code::archive};
    out.name.assign(reinterpret_cast<const char *>(b.data() + at), length);
    auto zero = out.name.find('\0');
    if (zero != out.name.npos)
      out.name.resize(zero);
    if (!safe_name(out.name))
      throw Error{Code::archive};
  }
  if (out.data > volume.size || out.packed > volume.size - out.data ||
      out.unpacked > max_file)
    throw Error{Code::archive};
  out.next = out.data + out.packed;
  return out;
}
Block block5(const Read &read, const Volume &volume, uint64_t pos) {
  auto lead = exact(read, volume.file, pos, 5, volume.size);
  size_t nvar = 1;
  while (lead.back() & 128) {
    if (nvar >= 10)
      throw Error{Code::archive};
    auto more = exact(read, volume.file, pos + 4 + nvar, 1, volume.size);
    lead.push_back(more[0]);
    ++nvar;
  }
  Bytes sizeBytes(lead.begin() + 4, lead.end());
  Vint sizeReader{sizeBytes};
  const auto n = sizeReader.num();
  if (!n || n > (1u << 20))
    throw Error{Code::archive};
  auto h = exact(read, volume.file, pos + 4, nvar + size_t(n), volume.size);
  if (crc(h.data(), h.size()) != u32(lead, 0))
    throw Error{Code::archive};
  Bytes body(h.begin() + nvar, h.end());
  Vint x{body};
  const auto kind = x.num(), flags = x.num();
  uint64_t extra = flags & 1 ? x.num() : 0;
  Block out;
  if (flags & 2)
    out.packed = x.num();
  out.data = pos + 4 + h.size();
  if (out.data > volume.size || out.packed > volume.size - out.data)
    throw Error{Code::archive};
  out.next = out.data + out.packed;
  if (kind == 4)
    throw Error{Code::encrypted};
  if (kind == 5)
    out.end = true;
  if (kind == 2) {
    out.file = true;
    out.before = flags & 8;
    out.after = flags & 16;
    const auto ff = x.num();
    out.directory = ff & 1;
    out.unpacked = x.num();
    x.num();
    if (ff & 8 || out.unpacked > max_file)
      throw Error{Code::archive};
    if (ff & 2)
      x.skip(4);
    if (ff & 4)
      x.skip(4);
    const auto comp = x.num();
    if (comp & 0x380)
      throw Error{Code::compressed};
    x.num();
    const auto nn = x.num();
    if (nn > 4096 || nn > body.size() - x.p)
      throw Error{Code::archive};
    out.name.assign(reinterpret_cast<const char *>(body.data() + x.p),
                    size_t(nn));
    x.skip(size_t(nn));
    if (!safe_name(out.name) || extra > body.size() - x.p)
      throw Error{Code::archive};
    if (extra) {
      Bytes eb(body.end() - size_t(extra), body.end());
      Vint v{eb};
      while (v.p < eb.size()) {
        const auto nrec = v.num();
        const auto start = v.p;
        const auto type = v.num();
        if (!nrec || nrec > eb.size() - start)
          throw Error{Code::archive};
        if (type == 1)
          throw Error{Code::encrypted};
        v.p = start + size_t(nrec);
      }
    }
  }
  return out;
}
} // namespace
std::vector<NzbFile> parse_nzb(const std::string &data) {
  std::string decoded = data;
  if (data.size() >= 2 && uint8_t(data[0]) == 0x1f &&
      uint8_t(data[1]) == 0x8b) {
    z_stream z{};
    if (inflateInit2(&z, 15 + 16) != Z_OK)
      throw Error{Code::nzb};
    decoded.resize(max_nzb);
    z.next_in = reinterpret_cast<Bytef *>(const_cast<char *>(data.data()));
    z.avail_in = uInt(data.size());
    z.next_out = reinterpret_cast<Bytef *>(decoded.data());
    z.avail_out = uInt(decoded.size());
    const int rc = inflate(&z, Z_FINISH);
    const auto length = z.total_out;
    inflateEnd(&z);
    if (rc != Z_STREAM_END || length > max_nzb)
      throw Error{Code::nzb};
    decoded.resize(length);
  }
  Xml x(true);
  x.parse(decoded);
  if (x.files.empty())
    throw Error{Code::nzb};
  return std::move(x.files);
}
std::vector<Release> parse_newznab(const std::string &data,
                                   const std::string &base, size_t limit) {
  Xml x(false);
  x.base = base;
  x.parse(data);
  if (x.releases.size() > limit)
    x.releases.resize(limit);
  return std::move(x.releases);
}
Article decode_yenc(const std::string &wire) {
  if (wire.size() > (24u << 20))
    throw Error{Code::damaged};
  Article a;
  bool began = false, part = false, ended = false;
  std::map<std::string, std::string> trailer;
  size_t p = 0;
  while (p < wire.size()) {
    auto z = wire.find('\n', p);
    auto end = z == wire.npos ? wire.size() : z;
    auto line = std::string_view(wire).substr(p, end - p);
    if (!line.empty() && line.back() == '\r')
      line.remove_suffix(1);
    p = z == wire.npos ? wire.size() : z + 1;
    if (line.starts_with("=ybegin ")) {
      if (began)
        throw Error{Code::damaged};
      auto f = fields(line);
      a.size = number(f["size"], max_file);
      a.name = f["name"];
      if (!a.size || !safe_name(a.name))
        throw Error{Code::damaged};
      if (f.count("part"))
        a.part = unsigned(number(f["part"], max_segments));
      began = true;
      continue;
    }
    if (!began)
      continue;
    if (line.starts_with("=ypart ")) {
      if (part || !a.bytes.empty())
        throw Error{Code::damaged};
      auto f = fields(line);
      const auto start = number(f["begin"], a.size);
      a.end = number(f["end"], a.size);
      if (!start || a.end < start)
        throw Error{Code::damaged};
      a.begin = start - 1;
      part = true;
      continue;
    }
    if (line.starts_with("=yend ")) {
      trailer = fields(line);
      ended = true;
      break;
    }
    for (size_t i = 0; i < line.size(); ++i) {
      unsigned char c = line[i];
      if (c == '=') {
        if (++i >= line.size())
          throw Error{Code::damaged};
        c = uint8_t(uint8_t(line[i]) - 64);
      }
      if (a.bytes.size() >= max_article)
        throw Error{Code::damaged};
      a.bytes.push_back(uint8_t(c - 42));
    }
  }
  if (!began || !ended || a.bytes.empty() ||
      number(trailer["size"], max_article) != a.bytes.size())
    throw Error{Code::damaged};
  if (!part) {
    a.begin = 0;
    a.end = a.size;
  }
  if (a.end - a.begin != a.bytes.size())
    throw Error{Code::damaged};
  auto c = trailer.find(part ? "pcrc32" : "crc32");
  if (c == trailer.end())
    throw Error{Code::damaged};
  {
    uint32_t want = 0;
    auto r = std::from_chars(c->second.data(),
                             c->second.data() + c->second.size(), want, 16);
    if (c->second.size() != 8 || r.ec != std::errc{} ||
        r.ptr != c->second.data() + c->second.size() ||
        want != crc(a.bytes.data(), a.bytes.size()))
      throw Error{Code::damaged};
  }
  return a;
}
bool video_name(const std::string &s) {
  auto n = lower(s);
  for (const auto *ext : {".mkv", ".mp4", ".m4v", ".avi", ".mov", ".webm",
                          ".ts", ".m2ts", ".mpeg", ".mpg"})
    if (n.ends_with(ext))
      return true;
  return false;
}
bool natural_less(const std::string &a, const std::string &b) {
  size_t x = 0, y = 0;
  while (x < a.size() && y < b.size()) {
    if (std::isdigit(uint8_t(a[x])) && std::isdigit(uint8_t(b[y]))) {
      auto xe = x, ye = y;
      while (xe < a.size() && std::isdigit(uint8_t(a[xe])))
        ++xe;
      while (ye < b.size() && std::isdigit(uint8_t(b[ye])))
        ++ye;
      auto xx = x, yy = y;
      while (xx + 1 < xe && a[xx] == '0')
        ++xx;
      while (yy + 1 < ye && b[yy] == '0')
        ++yy;
      if (xe - xx != ye - yy)
        return xe - xx < ye - yy;
      auto c = a.compare(xx, xe - xx, b, yy, ye - yy);
      if (c)
        return c < 0;
      x = xe;
      y = ye;
    } else {
      const auto aa = std::tolower(uint8_t(a[x++])),
                 bb = std::tolower(uint8_t(b[y++]));
      if (aa != bb)
        return aa < bb;
    }
  }
  return x == a.size() && y < b.size();
}
std::vector<Media> stored_rar(std::vector<Volume> volumes, const Read &read) {
  std::sort(volumes.begin(), volumes.end(), [](const auto &a, const auto &b) {
    auto first = [](const std::string &x) {
      auto n = lower(x);
      auto dot = n.find_last_of('.');
      if (dot == n.npos)
        return n;
      const auto ext = n.substr(dot + 1);
      if (ext == "rar")
        return n.substr(0, dot) + ".r-1";
      return n;
    };
    return natural_less(first(a.name), first(b.name));
  });
  std::vector<Media> result;
  std::map<std::string, size_t> active;
  size_t blocks = 0;
  for (const auto &volume : volumes) {
    auto sig = exact(read, volume.file, 0, 7, volume.size);
    int version = 0;
    uint64_t pos = 0;
    if (std::memcmp(sig.data(), "Rar!\x1a\x07\0", 7) == 0) {
      version = 4;
      pos = 7;
    } else if (std::memcmp(sig.data(), "Rar!\x1a\x07\x01", 7) == 0 &&
               exact(read, volume.file, 7, 1, volume.size)[0] == 0) {
      version = 5;
      pos = 8;
    } else
      continue;
    while (pos < volume.size) {
      if (++blocks > 8192)
        throw Error{Code::archive};
      const auto b =
          version == 4 ? block4(read, volume, pos) : block5(read, volume, pos);
      if (b.end)
        break;
      if (b.next <= pos)
        throw Error{Code::archive};
      if (b.file && !b.directory && video_name(b.name)) {
        size_t index = 0;
        if (b.before) {
          auto i = active.find(b.name);
          if (i == active.end())
            throw Error{Code::archive};
          index = i->second;
        } else {
          if (active.count(b.name) || result.size() >= 256)
            throw Error{Code::archive};
          index = result.size();
          result.push_back({b.name, b.unpacked, {}});
        }
        auto &m = result[index];
        if (b.unpacked != m.size || !b.packed)
          throw Error{Code::archive};
        uint64_t held = 0;
        for (const auto &p : m.parts)
          held += p.length;
        if (held > m.size || b.packed > m.size - held)
          throw Error{Code::archive};
        m.parts.push_back({volume.file, b.data, b.packed});
        if (b.after)
          active[b.name] = index;
        else {
          if (held + b.packed != m.size)
            throw Error{Code::archive};
          active.erase(b.name);
        }
      }
      pos = b.next;
    }
  }
  if (!active.empty())
    throw Error{Code::archive};
  return result;
}
int select_media(const std::vector<Media> &files, int requested, int season,
                 int episode) {
  if (requested >= 0) {
    if (size_t(requested) >= files.size())
      throw Error{Code::selection};
    return requested;
  }
  if (files.empty())
    throw Error{Code::selection};
  if (files.size() == 1)
    return 0;
  if (season >= 0 && episode > 0) {
    int found = -1;
    for (size_t k = 0; k < files.size(); ++k) {
      auto n = lower(files[k].name);
      bool match = false;
      for (size_t p = 0; p < n.size(); ++p) {
        size_t i = p;
        int s = 0, e = 0;
        auto digits = [&](int &v) {
          unsigned count = 0;
          while (i < n.size() && std::isdigit(uint8_t(n[i])) && count < 3) {
            v = v * 10 + n[i++] - '0';
            ++count;
          }
          return count > 0;
        };
        if (n[i] == 's') {
          ++i;
          if (digits(s) && i < n.size() && n[i++] == 'e' && digits(e) &&
              s == season && e == episode &&
              (i == n.size() || !std::isdigit(uint8_t(n[i]))))
            match = true;
        } else if (std::isdigit(uint8_t(n[i])) && digits(s) && i < n.size() &&
                   n[i++] == 'x' && digits(e) && s == season && e == episode)
          match = true;
      }
      if (match) {
        if (found >= 0)
          throw Error{Code::selection};
        found = int(k);
      }
    }
    if (found < 0)
      throw Error{Code::selection};
    return found;
  }
  int found = -1;
  uint64_t largest = 0;
  for (size_t i = 0; i < files.size(); ++i) {
    auto n = lower(files[i].name);
    if (n.find("sample") != n.npos || n.find("trailer") != n.npos)
      continue;
    if (files[i].size > largest) {
      largest = files[i].size;
      found = int(i);
    }
  }
  if (found < 0)
    throw Error{Code::selection};
  return found;
}
} // namespace usenet
