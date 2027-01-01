// Owned, native-resolution video planes shared by the decoder and presenter.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "yuv_convert.h"
#include <cstddef>
#include <vector>

enum class VideoFormat { Rgba, Nv12, Nv12_10 };

struct VideoPicture {
	const uint8_t* rgba = nullptr;
	const uint8_t* y = nullptr;
	const uint8_t* uv = nullptr;
	int w = 0, h = 0;
	VideoFormat format = VideoFormat::Rgba;
	int shift = 0; // 10-bit words: 0 for low bits, 6 for P010 high bits
	YuvColors colors = YuvColors::Bt709;
	bool full_range = false;
	bool hdr10_compatible = false; // PQ / BT.2020 non-constant luminance; excludes DV profile 5
	float hdr_peak_nits = 1000.0f; // SDR tone-map reference only; native PQ bypasses it
	double sar = 1.0;
};

struct VideoFrame {
	std::vector<uint8_t> pixels;
	int w = 0, h = 0;
	VideoFormat format = VideoFormat::Rgba;
	int shift = 0;
	YuvColors colors = YuvColors::Bt709;
	bool full_range = false;
	bool hdr10_compatible = false;
	float hdr_peak_nits = 1000.0f;
	double sar = 1.0;
	VideoPicture picture() const;
};

// Copies the visible rows before the decoder reuses its frame buffer. Keeps
// 4:2:0 and 10-bit samples intact, including cropped and odd-sized pictures.
bool pack_video_yuv(const YuvPicture& src, VideoFrame& dst);
// Examine luma AND chroma: a black high-aligned intro can have zero luma.
int video_sample_shift(const YuvPicture& src);
bool video_dimensions_valid(int w, int h);

struct VideoRect { float x, y, w, h; };
// On an ultrawide output (for example 3840x1607) the console squeezes the app's
// 16:9 surface to the screen's shape. Call once at startup, before any decoder or
// subtitle thread, with the screen's width/height. Zero keeps the normal fit.
void video_fit_set_ultrawide(float aspect);
VideoRect video_fit(int w, int h, double sar, float canvas_w, float canvas_h);
// Finds black bars encoded inside the picture. Call on the presentation thread for
// every uploaded picture; it does nothing unless the output is ultrawide.
void video_bars_update(const VideoPicture& picture);
// video_fit for the full-screen picture: on an ultrawide output the encoded bars
// fall outside the canvas. Subtitles keep video_fit so they stay on screen.
VideoRect video_fit_screen(int w, int h, double sar, float canvas_w, float canvas_h);
