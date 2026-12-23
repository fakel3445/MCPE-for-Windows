#ifndef APPPLATFORM_WEB_H__
#define APPPLATFORM_WEB_H__

// Browser (Emscripten) platform: assets come from the virtual file system (data/ is preloaded into it)
#include "AppPlatform.h"
#include "platform/log.h"
#include "client/renderer/gles.h"
#include "world/level/storage/FolderMethods.h"
#include <png.h>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <vector>
#include <sstream>
#include <sys/stat.h>

// defined in main_web.h: asks the page to download a file of the virtual file system
void platformOfferDownload(const char* path);

static void png_funcReadFile(png_structp pngPtr, png_bytep data, png_size_t length) {
	((std::istream*)png_get_io_ptr(pngPtr))->read((char*)data, length);
}

class AppPlatform_web: public AppPlatform
{
public:
	AppPlatform_web() {}

	BinaryBlob readAssetFile(const std::string& filename) {
		FILE* fp = fopen(("data/" + filename).c_str(), "rb");
		if (!fp)
			return BinaryBlob();

		int size = getRemainingFileSize(fp);

		BinaryBlob blob;
		blob.size = size;
		blob.data = new unsigned char[size];

		fread(blob.data, 1, size, fp);
		fclose(fp);

		return blob;
	}

	static void png_funcWriteFile(png_structp pngPtr, png_bytep data, png_size_t length) {
		((std::ostream*)png_get_io_ptr(pngPtr))->write((const char*)data, length);
	}
	static void png_funcFlushFile(png_structp pngPtr) {
		((std::ostream*)png_get_io_ptr(pngPtr))->flush();
	}

	// Reads the frame that was just rendered, writes it as a PNG and offers it as a download (used by the camera).
	void saveScreenshot(const std::string& filename, int glWidth, int glHeight) {
		if (glWidth <= 0 || glHeight <= 0) return;
		std::string::size_type slash = filename.find_last_of("/\\");
		if (slash != std::string::npos) mkdir(filename.substr(0, slash).c_str(), 0755);

		std::vector<unsigned char> pixels(glWidth * glHeight * 4);
		glPixelStorei(GL_PACK_ALIGNMENT, 1);
		glReadPixels(0, 0, glWidth, glHeight, GL_RGBA, GL_UNSIGNED_BYTE, &pixels[0]);

		{
			std::ofstream out(filename.c_str(), std::ios::binary);
			if (!out) return;
			png_structp png = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
			if (!png) return;
			png_infop info = png_create_info_struct(png);
			if (!info) { png_destroy_write_struct(&png, NULL); return; }
			png_set_write_fn(png, (png_voidp)&out, png_funcWriteFile, png_funcFlushFile);
			png_set_IHDR(png, info, glWidth, glHeight, 8, PNG_COLOR_TYPE_RGB_ALPHA, PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);
			png_write_info(png, info);
			// OpenGL gives the bottom row first
			for (int y = glHeight - 1; y >= 0; --y) {
				unsigned char* row = &pixels[y * glWidth * 4];
				for (int x = 0; x < glWidth; ++x) row[x * 4 + 3] = 255;
				png_write_row(png, row);
			}
			png_write_end(png, info);
			png_destroy_write_struct(&png, &info);
		}
		platformOfferDownload(filename.c_str());
	}

	TextureData loadTexture(const std::string& filename_, bool textureFolder)
	{
		TextureData out;

		std::string filename = textureFolder? "data/images/" + filename_
											: filename_;
		std::ifstream source(filename.c_str(), std::ios::binary);

		if (source) {
			png_structp pngPtr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);

			if (!pngPtr)
				return out;

			png_infop infoPtr = png_create_info_struct(pngPtr);

			if (!infoPtr) {
				png_destroy_read_struct(&pngPtr, NULL, NULL);
				return out;
			}

			png_set_read_fn(pngPtr,(png_voidp)&source, png_funcReadFile);

			png_read_info(pngPtr, infoPtr);

			// Set up the texdata properties
			out.w = png_get_image_width(pngPtr, infoPtr);
			out.h = png_get_image_height(pngPtr, infoPtr);

			png_bytep* rowPtrs = new png_bytep[out.h];
			out.data = new unsigned char[4 * out.w * out.h];
			out.memoryHandledExternally = false;

			int rowStrideBytes = 4 * out.w;
			for (int i = 0; i < out.h; i++) {
				rowPtrs[i] = (png_bytep)&out.data[i*rowStrideBytes];
			}
			png_read_image(pngPtr, rowPtrs);

			// Teardown and return
			png_destroy_read_struct(&pngPtr, &infoPtr,(png_infopp)0);
			delete[] (png_bytep)rowPtrs;
			source.close();

			return out;
		}
		else
		{
			LOGI("Couldn't find file: %s\n", filename.c_str());
			return out;
		}
	}

	std::string getDateString(int s) {
		std::stringstream ss;
		ss << s << " s (UTC)";
		return ss.str();
	}

	virtual int checkLicense() {
		static int _z = 0;
		_z--;
		if (_z < 0) return 0;
		return -2;
	}

	virtual int getScreenWidth();
	virtual int getScreenHeight();

	virtual float getPixelsPerMillimeter();

	virtual bool supportsTouchscreen();
	virtual bool hasBuyButtonWhenInvalidLicense();
};

#endif /*APPPLATFORM_WEB_H__*/
