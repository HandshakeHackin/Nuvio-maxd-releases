#include "video_frame.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

bool video_dimensions_valid(int w, int h) {
	return w > 0 && h > 0 && w <= 4096 && h <= 4096;
}

VideoPicture VideoFrame::picture() const {
	VideoPicture p;
	p.w = w; p.h = h; p.format = format; p.shift = shift;
	p.colors = colors; p.full_range = full_range; p.sar = sar;
	p.hdr_peak_nits = hdr_peak_nits;
	p.hdr10_compatible = hdr10_compatible;
	if (pixels.empty()) return p;
	if (format == VideoFormat::Rgba) p.rgba = pixels.data();
	else {
		p.y = pixels.data();
		p.uv = p.y + size_t(w) * h * (format == VideoFormat::Nv12_10 ? 2 : 1);
	}
	return p;
}

bool pack_video_yuv(const YuvPicture& src, VideoFrame& dst) {
	if (!video_dimensions_valid(src.width, src.height) || !src.y || !src.u ||
	    (!src.interleaved && !src.v) || (src.wide && src.shift != 0 && src.shift != 6)) return false;
	const int bytes = src.wide ? 2 : 1;
	const int cw = (src.width + 1) / 2, ch = (src.height + 1) / 2;
	const int y_bytes = src.width * bytes;
	const int c_bytes = cw * bytes * (src.interleaved ? 2 : 1);
	const int v_stride = src.v_stride ? src.v_stride : src.c_stride;
	auto enough = [](int stride, int n) { return stride != std::numeric_limits<int>::min() && std::abs(stride) >= n; };
	if (!enough(src.y_stride, y_bytes) || !enough(src.c_stride, c_bytes) ||
	    (!src.interleaved && !enough(v_stride, cw * bytes))) return false;
	const size_t y_size = size_t(y_bytes) * src.height;
	dst.pixels.resize(y_size + size_t(cw) * ch * 2 * bytes);
	for (int row = 0; row < src.height; ++row)
		std::memcpy(dst.pixels.data() + size_t(row) * y_bytes,
		            src.y + ptrdiff_t(row) * src.y_stride, y_bytes);
	uint8_t* uv = dst.pixels.data() + y_size;
	for (int row = 0; row < ch; ++row) {
		uint8_t* out = uv + size_t(row) * cw * 2 * bytes;
		const uint8_t* u = src.u + ptrdiff_t(row) * src.c_stride;
		if (src.interleaved) std::memcpy(out, u, cw * 2 * bytes);
		else {
			const uint8_t* v = src.v + ptrdiff_t(row) * v_stride;
			for (int x = 0; x < cw; ++x) {
				std::memcpy(out + x * 2 * bytes, u + x * bytes, bytes);
				std::memcpy(out + (x * 2 + 1) * bytes, v + x * bytes, bytes);
			}
		}
	}
	dst.w = src.width; dst.h = src.height;
	dst.format = src.wide ? VideoFormat::Nv12_10 : VideoFormat::Nv12;
	dst.shift = src.wide ? src.shift : 0;
	return true;
}

int video_sample_shift(const YuvPicture& src) {
	if (!src.wide || !src.y || !src.u || src.width <= 0 || src.height <= 0) return 0;
	auto high = [](const uint8_t* row, int count) {
		for (int x = 0; x < count; x += 31) {
			uint16_t sample;
			std::memcpy(&sample, row + x * 2, sizeof(sample));
			if (sample > 1023) return true;
		}
		return false;
	};
	for (int y = 0; y < src.height; y += 97)
		if (high(src.y + ptrdiff_t(y) * src.y_stride, src.width)) return 6;
	const int cw = (src.width + 1) / 2, ch = (src.height + 1) / 2;
	for (int y = 0; y < ch; y += 47) {
		if (high(src.u + ptrdiff_t(y) * src.c_stride, cw * (src.interleaved ? 2 : 1))) return 6;
		if (!src.interleaved && src.v &&
		    high(src.v + ptrdiff_t(y) * (src.v_stride ? src.v_stride : src.c_stride), cw)) return 6;
	}
	return 0;
}

namespace {
// Shape of an ultrawide screen; zero on any other output.
float ultrawide_aspect = 0.0f;
}

void video_fit_set_ultrawide(float aspect) { ultrawide_aspect = aspect; }

VideoRect video_fit(int w, int h, double sar, float canvas_w, float canvas_h) {
	if (w <= 0 || h <= 0 || canvas_w <= 0 || canvas_h <= 0) return {};
	if (!std::isfinite(sar) || sar <= 0) sar = 1.0;
	double dar = double(w) * sar / h;
	// The console stretches the 16:9 surface over an ultrawide screen. Undo that,
	// so a cinema film fills the screen and narrower pictures keep their shape.
	// Within 3% of the screen's shape the remaining bar is not worth keeping.
	// Small tiles, such as multiview, are not full-screen surfaces.
	if (ultrawide_aspect > 2.2f && canvas_w < canvas_h * 2) {
		const double surface = double(canvas_w) / canvas_h;
		dar = dar * surface / ultrawide_aspect;
		if (dar <= surface * 1.03 && surface <= dar * 1.03) dar = surface;
	}
	float dw = canvas_w, dh = float(canvas_w / dar);
	if (dh > canvas_h) { dh = canvas_h; dw = float(canvas_h * dar); }
	return {(canvas_w - dw) * 0.5f, (canvas_h - dh) * 0.5f, dw, dh};
}

namespace {
// Rows hidden at the top and at the bottom, for pictures of this size.
struct VideoBars { int w, h, rows, candidate, count; } bars{};
constexpr int kBarColumns = 64;
constexpr int kBarPictures = 48; // about two seconds of a film

bool bar_row(const VideoPicture& p, int row) {
	const size_t start = size_t(row) * p.w;
	for (int i = 0; i < kBarColumns; ++i) {
		const size_t at = start + size_t(p.w) * (2 * i + 1) / (2 * kBarColumns);
		int luma = p.y[at];
		if (p.format == VideoFormat::Nv12_10) {
			const size_t byte = at * 2;
			luma = (p.y[byte] | p.y[byte + 1] << 8) >> (p.shift + 2);
		}
		if (luma > 20) return false; // video black is 16, or 0 in full range
	}
	return true;
}
}

void video_bars_update(const VideoPicture& p) {
	if (!(ultrawide_aspect > 2.2f) || p.format == VideoFormat::Rgba || !p.y || p.w < kBarColumns || p.h < 64) {
		bars = {};
		return;
	}
	if (p.w != bars.w || p.h != bars.h) bars = {p.w, p.h, 0, 0, 0};
	// Hiding more rows than this would leave bars at the sides.
	const float sar = p.sar > 0.1 && p.sar < 10 ? float(p.sar) : 1.0f;
	const int most = int((float(p.h) - float(p.w) * sar / ultrawide_aspect) * 0.5f);
	const int margin = p.h / 100, limit = p.h / 4, step = p.h < 540 ? 1 : p.h / 540;
	if (most <= margin) return;
	int seen = 0;
	while (seen < limit && bar_row(p, seen) && bar_row(p, p.h - 1 - seen)) seen += step;
	if (seen >= limit) return; // a dark picture says nothing about its shape
	// Anything shown in the bars, such as a full-height scene, returns at once.
	if (seen + margin < bars.rows) bars.rows = seen;
	// Hide bars only after they have kept one height; dark scenes do not.
	const int moved = seen - bars.candidate;
	if (moved > margin / 2 || moved < -(margin / 2)) { bars.candidate = seen; bars.count = 0; }
	if (bars.count < kBarPictures && ++bars.count == kBarPictures) {
		const int rows = bars.candidate < most ? bars.candidate : most;
		if (rows > margin) bars.rows = rows;
	}
}

VideoRect video_fit_screen(int w, int h, double sar, float canvas_w, float canvas_h) {
	VideoRect r = video_fit(w, h, sar, canvas_w, canvas_h);
	if (bars.rows > 0 && w == bars.w && h == bars.h && r.h == canvas_h) {
		const float zoom = float(h) / float(h - 2 * bars.rows);
		r.h = canvas_h * zoom;
		r.w = r.w * zoom;
		if (r.w * 1.03f >= canvas_w) r.w = canvas_w;
		r.x = (canvas_w - r.w) * 0.5f;
		r.y = (canvas_h - r.h) * 0.5f;
	}
	return r;
}
