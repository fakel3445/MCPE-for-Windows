#ifndef APPPLATFORM_MAC_H__
#define APPPLATFORM_MAC_H__

#include "AppPlatform.h"
#include "platform/log.h"
#include "client/renderer/gles.h"
#include "world/level/storage/FolderMethods.h"
#include "platform/mac/MiniPng.h"
#include "util/Mth.h"
#include <cstdio>
#include <string>
#include <vector>
#include <sstream>
#include <sys/stat.h>

class AppPlatform_mac: public AppPlatform
{
public:
	// The working directory is the user's data folder; main_mac.cpp puts a "data"
	// link there that points at the assets inside the application bundle.
	static std::string assetRoot() { return "data/"; }

	static bool readWholeFile(const std::string& path, std::vector<unsigned char>& out) {
		FILE* f = fopen(path.c_str(), "rb");
		if (!f) return false;
		fseek(f, 0, SEEK_END);
		const long size = ftell(f);
		fseek(f, 0, SEEK_SET);
		out.resize(size > 0 ? size : 0);
		const bool ok = size > 0 && fread(&out[0], 1, size, f) == (size_t)size;
		fclose(f);
		return ok;
	}

	BinaryBlob readAssetFile(const std::string& filename) {
		std::vector<unsigned char> bytes;
		if (!readWholeFile(assetRoot() + filename, bytes))
			return BinaryBlob();
		BinaryBlob blob;
		blob.size = (unsigned int)bytes.size();
		blob.data = new unsigned char[blob.size];
		memcpy(blob.data, &bytes[0], blob.size);
		return blob;
	}

	// Reads the frame that was just rendered and writes it as a PNG (used by the camera).
	void saveScreenshot(const std::string& filename, int glWidth, int glHeight) {
		if (glWidth <= 0 || glHeight <= 0) return;
		std::string::size_type slash = filename.find_last_of("/");
		if (slash != std::string::npos) mkdir(filename.substr(0, slash).c_str(), 0755);

		std::vector<unsigned char> pixels(glWidth * glHeight * 4);
		glPixelStorei(GL_PACK_ALIGNMENT, 1);
		glReadBuffer(GL_BACK);
		glReadPixels(0, 0, glWidth, glHeight, GL_RGBA, GL_UNSIGNED_BYTE, &pixels[0]);

		// OpenGL gives the bottom row first
		std::vector<unsigned char> flipped(pixels.size());
		const size_t stride = (size_t)glWidth * 4;
		for (int y = 0; y < glHeight; ++y) {
			unsigned char* row = &flipped[y * stride];
			memcpy(row, &pixels[(glHeight - 1 - y) * stride], stride);
			for (int x = 0; x < glWidth; ++x) row[x * 4 + 3] = 255;
		}
		std::string png;
		if (!minipng::encode(&flipped[0], glWidth, glHeight, 4, png)) return;
		FILE* f = fopen(filename.c_str(), "wb");
		if (!f) return;
		fwrite(png.data(), 1, png.size(), f);
		fclose(f);
	}

	TextureData loadTexture(const std::string& filename_, bool textureFolder) {
		TextureData out;
		const std::string filename = textureFolder? assetRoot() + "images/" + filename_ : filename_;
		std::vector<unsigned char> bytes, rgba;
		int w = 0, h = 0;
		if (!readWholeFile(filename, bytes) || !minipng::decode(&bytes[0], bytes.size(), w, h, rgba)) {
			LOGI("Couldn't load image: %s\n", filename.c_str());
			return out;
		}
		out.w = w;
		out.h = h;
		out.data = new unsigned char[rgba.size()];
		memcpy(out.data, &rgba[0], rgba.size());
		out.memoryHandledExternally = false;
		return out;
	}

	std::string getDateString(int s) {
		std::stringstream ss;
		ss << s << " s (UTC)";
		return ss.str();
	}

	virtual int checkLicense() { return 0; }

	virtual int getScreenWidth()  { return 854; }
	virtual int getScreenHeight() { return 480; }

	virtual float getPixelsPerMillimeter() {
		const int w = 1920, h = 1200; // assuming 24" @ 1920x1200
		return Mth::sqrt((float)(w*w + h*h)) / (24 * 25.4f);
	}

	// keyboard + mouse, like the Windows version
	virtual bool supportsTouchscreen() { return false; }
	virtual bool hasBuyButtonWhenInvalidLicense() { return true; }
};

#endif /*APPPLATFORM_MAC_H__*/
