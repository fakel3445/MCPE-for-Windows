#ifndef MCPE_MINIPNG_H__
#define MCPE_MINIPNG_H__

// Small PNG reader / writer on top of zlib (Mac OS X ships zlib but no libpng).
// Reads every standard colour type and bit depth, interlaced files too; the result
// is always 8 bit RGBA, top row first.

#include <zlib.h>
#include <string>
#include <vector>
#include <cstring>
#include <cstdlib>

namespace minipng {

inline unsigned int be32(const unsigned char* p) {
	return ((unsigned int)p[0] << 24) | ((unsigned int)p[1] << 16) | ((unsigned int)p[2] << 8) | p[3];
}

inline int paeth(int a, int b, int c) {
	const int p = a + b - c, pa = std::abs(p - a), pb = std::abs(p - b), pc = std::abs(p - c);
	if (pa <= pb && pa <= pc) return a;
	return pb <= pc ? b : c;
}

struct Header {
	int w, h, depth, color, interlace;
	unsigned char palette[256 * 4];
	int key[3];
	bool hasKey;
};

inline int channelsOf(int color) { return color == 2 ? 3 : color == 4 ? 2 : color == 6 ? 4 : 1; }

// sample number i of a row, not scaled
inline int sampleAt(const unsigned char* row, int i, int depth) {
	if (depth == 8) return row[i];
	if (depth == 16) return (row[i * 2] << 8) | row[i * 2 + 1];
	const int bit = i * depth;
	return (row[bit >> 3] >> (8 - depth - (bit & 7))) & ((1 << depth) - 1);
}

inline void storePixel(const Header& hd, const unsigned char* row, int x, unsigned char* out) {
	const int n = channelsOf(hd.color);
	int v[4] = { 0, 0, 0, 0 };
	for (int i = 0; i < n; ++i) v[i] = sampleAt(row, x * n + i, hd.depth);
	if (hd.color == 3) { memcpy(out, &hd.palette[(v[0] & 255) * 4], 4); return; }

	const bool gray = hd.color == 0 || hd.color == 4;
	bool transparent = false;
	if (hd.hasKey) transparent = gray ? v[0] == hd.key[0] : (v[0] == hd.key[0] && v[1] == hd.key[1] && v[2] == hd.key[2]);

	const int max = (1 << hd.depth) - 1;
	for (int i = 0; i < n; ++i) v[i] = hd.depth == 16 ? v[i] >> 8 : v[i] * 255 / max;

	if (gray) { out[0] = out[1] = out[2] = (unsigned char)v[0]; out[3] = hd.color == 4 ? (unsigned char)v[1] : 255; }
	else      { out[0] = (unsigned char)v[0]; out[1] = (unsigned char)v[1]; out[2] = (unsigned char)v[2]; out[3] = hd.color == 6 ? (unsigned char)v[3] : 255; }
	if (transparent) out[3] = 0;
}

// rgba receives w*h*4 bytes
inline bool decode(const unsigned char* file, size_t size, int& w, int& h, std::vector<unsigned char>& rgba) {
	static const unsigned char sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
	if (size < 33 || memcmp(file, sig, 8) != 0) return false;

	Header hd;
	memset(&hd, 0, sizeof(hd));
	for (int i = 0; i < 256; ++i) hd.palette[i * 4 + 3] = 255;
	std::vector<unsigned char> packed;

	size_t pos = 8;
	while (pos + 12 <= size) {
		const unsigned int len = be32(file + pos);
		if (len > size - pos - 12) return false;
		const unsigned char* type = file + pos + 4;
		const unsigned char* d = file + pos + 8;
		if (!memcmp(type, "IHDR", 4) && len >= 13) {
			hd.w = (int)be32(d); hd.h = (int)be32(d + 4); hd.depth = d[8]; hd.color = d[9]; hd.interlace = d[12];
		} else if (!memcmp(type, "PLTE", 4)) {
			for (unsigned int i = 0; i < len / 3 && i < 256; ++i) memcpy(&hd.palette[i * 4], d + i * 3, 3);
		} else if (!memcmp(type, "tRNS", 4)) {
			if (hd.color == 3) { for (unsigned int i = 0; i < len && i < 256; ++i) hd.palette[i * 4 + 3] = d[i]; }
			else if (hd.color == 0 && len >= 2) { hd.key[0] = (d[0] << 8) | d[1]; hd.hasKey = true; }
			else if (hd.color == 2 && len >= 6) { for (int i = 0; i < 3; ++i) hd.key[i] = (d[i * 2] << 8) | d[i * 2 + 1]; hd.hasKey = true; }
		} else if (!memcmp(type, "IDAT", 4)) {
			packed.insert(packed.end(), d, d + len);
		} else if (!memcmp(type, "IEND", 4)) break;
		pos += 12 + len;
	}
	if (hd.w <= 0 || hd.h <= 0 || hd.w > 8192 || hd.h > 8192 || packed.empty()) return false;
	if (hd.depth != 1 && hd.depth != 2 && hd.depth != 4 && hd.depth != 8 && hd.depth != 16) return false;
	if (hd.color != 0 && hd.color != 2 && hd.color != 3 && hd.color != 4 && hd.color != 6) return false;

	// the 7 passes of an interlaced image, or the whole image at once
	static const int X0[7] = { 0, 4, 0, 2, 0, 1, 0 }, Y0[7] = { 0, 0, 4, 0, 2, 0, 1 };
	static const int XS[7] = { 8, 8, 4, 4, 2, 2, 1 }, YS[7] = { 8, 8, 8, 4, 4, 2, 2 };
	const int passes = hd.interlace ? 7 : 1;
	const int bitsPerPixel = channelsOf(hd.color) * hd.depth;
	const int bpp = bitsPerPixel < 8 ? 1 : bitsPerPixel / 8;

	size_t total = 0;
	for (int p = 0; p < passes; ++p) {
		const int pw = hd.interlace ? (hd.w - X0[p] + XS[p] - 1) / XS[p] : hd.w;
		const int ph = hd.interlace ? (hd.h - Y0[p] + YS[p] - 1) / YS[p] : hd.h;
		if (pw > 0 && ph > 0) total += (size_t)ph * (1 + ((size_t)pw * bitsPerPixel + 7) / 8);
	}
	std::vector<unsigned char> raw(total);
	uLongf rawLen = (uLongf)total;
	if (uncompress(&raw[0], &rawLen, &packed[0], (uLong)packed.size()) != Z_OK || rawLen != (uLongf)total) return false;

	w = hd.w; h = hd.h;
	rgba.assign((size_t)w * h * 4, 0);
	size_t at = 0;
	for (int p = 0; p < passes; ++p) {
		const int x0 = hd.interlace ? X0[p] : 0, y0 = hd.interlace ? Y0[p] : 0;
		const int xs = hd.interlace ? XS[p] : 1, ys = hd.interlace ? YS[p] : 1;
		const int pw = (hd.w - x0 + xs - 1) / xs, ph = (hd.h - y0 + ys - 1) / ys;
		if (pw <= 0 || ph <= 0) continue;
		const size_t stride = ((size_t)pw * bitsPerPixel + 7) / 8;
		std::vector<unsigned char> prev(stride, 0), row(stride);
		for (int y = 0; y < ph; ++y) {
			const int filter = raw[at++];
			memcpy(&row[0], &raw[at], stride);
			at += stride;
			for (size_t i = 0; i < stride; ++i) {
				const int a = i >= (size_t)bpp ? row[i - bpp] : 0, b = prev[i], c = i >= (size_t)bpp ? prev[i - bpp] : 0;
				switch (filter) {
				case 0: break;
				case 1: row[i] = (unsigned char)(row[i] + a); break;
				case 2: row[i] = (unsigned char)(row[i] + b); break;
				case 3: row[i] = (unsigned char)(row[i] + ((a + b) >> 1)); break;
				case 4: row[i] = (unsigned char)(row[i] + paeth(a, b, c)); break;
				default: return false;
				}
			}
			unsigned char* line = &rgba[(size_t)(y0 + y * ys) * w * 4];
			for (int x = 0; x < pw; ++x) storePixel(hd, &row[0], x, line + (size_t)(x0 + x * xs) * 4);
			prev.swap(row);
		}
	}
	return true;
}

inline void put32(std::string& s, unsigned int v) {
	s += (char)(v >> 24); s += (char)(v >> 16); s += (char)(v >> 8); s += (char)v;
}
inline void chunk(std::string& out, const char* type, const std::string& data) {
	put32(out, (unsigned int)data.size());
	std::string body = std::string(type, 4) + data;
	out += body;
	put32(out, (unsigned int)crc32(0, (const Bytef*)body.data(), (uInt)body.size()));
}

// pixels: w*h*channels bytes (3 = RGB, 4 = RGBA), top row first
inline bool encode(const unsigned char* pixels, int w, int h, int channels, std::string& out) {
	if (w <= 0 || h <= 0 || (channels != 3 && channels != 4)) return false;
	const size_t stride = (size_t)w * channels;
	std::vector<unsigned char> raw((stride + 1) * h);
	for (int y = 0; y < h; ++y) {
		raw[y * (stride + 1)] = 0;
		memcpy(&raw[y * (stride + 1) + 1], pixels + y * stride, stride);
	}
	uLongf len = compressBound((uLong)raw.size());
	std::vector<unsigned char> packed(len);
	if (compress2(&packed[0], &len, &raw[0], (uLong)raw.size(), 6) != Z_OK) return false;

	out.assign("\x89PNG\r\n\x1a\n", 8);
	std::string hdr;
	put32(hdr, w); put32(hdr, h);
	hdr += (char)8; hdr += (char)(channels == 3 ? 2 : 6); hdr += (char)0; hdr += (char)0; hdr += (char)0;
	chunk(out, "IHDR", hdr);
	chunk(out, "IDAT", std::string((const char*)&packed[0], len));
	chunk(out, "IEND", std::string());
	return true;
}

} // namespace minipng

#endif /*MCPE_MINIPNG_H__*/
