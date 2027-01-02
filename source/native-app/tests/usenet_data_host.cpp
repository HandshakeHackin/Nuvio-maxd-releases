// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/usenet_data.hpp"
#include <cassert>
#include <cstdio>
#include <functional>
#include <zlib.h>
namespace {
void rejects(const std::function<void()> &work) {
  bool rejected = false;
  try {
    work();
  } catch (const usenet::Error &) {
    rejected = true;
  }
  assert(rejected);
}
} // namespace
int main() {
  const std::string nzb =
      "<nzb><file subject='&quot;film.mkv&quot;'><segments><segment "
      "number='1'>one@test</segment></segments></file></nzb>";
  const auto standard = "<!DOCTYPE nzb PUBLIC '-//newzBin//DTD NZB 1.1//EN' "
                        "'https://example.invalid/nzb.dtd'>" +
                        nzb;
  assert(usenet::parse_nzb(standard).size() == 1);
  auto files = usenet::parse_nzb(nzb);
  assert(files.size() == 1 && files[0].name == "film.mkv" &&
         files[0].segments[0].id == "one@test");
  rejects([] {
    usenet::parse_nzb("<!DOCTYPE nzb [<!ENTITY e SYSTEM "
                      "'file:///etc/passwd'>]><nzb>&e;</nzb>");
  });
  rejects([] {
    usenet::parse_nzb(
        "<nzb><file subject='x'><segments><segment number='1'>a\r\nBODY "
        "b</segment></segments></file></nzb>");
  });
  rejects([] {
    usenet::parse_nzb("<nzb><file subject='x'><segments><segment "
                      "number='1'>a</segment><segment "
                      "number='1'>b</segment></segments></file></nzb>");
  });
  rejects([] { usenet::parse_nzb(std::string(usenet::max_nzb + 1, 'x')); });
  rejects([] {
    std::string s;
    for (int i = 0; i < 40; ++i)
      s += "<x>";
    for (int i = 0; i < 40; ++i)
      s += "</x>";
    usenet::parse_nzb(s);
  });
  std::string encoded;
  for (char c : std::string("video"))
    encoded += char(uint8_t(c) + 42);
  char checksum[16];
  std::snprintf(checksum, sizeof(checksum), "%08lx",
                static_cast<unsigned long>(
                    crc32(0, reinterpret_cast<const Bytef *>("video"), 5)));
  auto wire = "=ybegin line=128 size=5 name=film.mkv\r\n" + encoded +
              "\r\n=yend size=5 crc32=" + checksum + "\r\n";
  auto a = usenet::decode_yenc(wire);
  assert(std::string(a.bytes.begin(), a.bytes.end()) == "video" &&
         a.size == 5 && a.begin == 0 && a.end == 5);
  auto corrupt = wire;
  corrupt[corrupt.find(encoded)] ^= 1;
  rejects([&] { usenet::decode_yenc(corrupt); });
  rejects([] {
    usenet::decode_yenc(
        "=ybegin line=128 size=9 name=film.mkv\r\nX\r\n=yend size=1\r\n");
  });
  auto releases =
      usenet::parse_newznab("<rss><channel><item><title>Film</title><enclosure "
                            "type='application/x-nzb' url='/get/123' "
                            "length='5'/></item></channel></rss>",
                            "https://indexer.test/api");
  assert(releases.size() == 1 &&
         releases[0].url == "https://indexer.test/get/123");
  std::vector<usenet::Media> media{{"Show.S01E01.mkv", 20, {}},
                                   {"Show.S01E02.mkv", 25, {}}};
  assert(usenet::select_media(media, -1, 1, 2) == 1);
  rejects([&] { usenet::select_media(media, -1, 1, 3); });
  assert(usenet::natural_less("film.part2.rar", "film.part10.rar"));
  usenet::Provider invalid_provider;
  invalid_provider.host = "bad\r\nhost";
  assert(!usenet::valid(invalid_provider));
  usenet::Indexer invalid_indexer;
  invalid_indexer.url = "https://example.test/api?apikey=secret";
  assert(!usenet::valid(invalid_indexer));
}
