#include "PhotoAlbumScreen.h"
#include "../../../locale/I18n.h"
#include "../components/Button.h"
#include "../components/ImageButton.h"
#include "../../Minecraft.h"
#include "../../renderer/Tesselator.h"
#include "../../renderer/Textures.h"
#include "../../renderer/gles.h"
#include "../../player/LocalPlayer.h"
#include <algorithm>
#include <stdio.h>
#if defined(WIN32) && !defined(MCPE_WEB) && !defined(MCPE_MAC)
#include <windows.h>
#endif
#if defined(MCPE_WEB) || defined(MCPE_MAC)
#include <dirent.h>
#include <string.h>
#endif

static Minecraft* g_albumMc = NULL;

void PhotoAlbumScreen::setMinecraft(Minecraft* mc) { g_albumMc = mc; }

void PhotoAlbumScreen::open(Player* who) {
	if (!g_albumMc || !who || who != (Player*)g_albumMc->player) return;
	g_albumMc->setScreen(new PhotoAlbumScreen());
}

PhotoAlbumScreen::PhotoAlbumScreen() : bBack(0), bPrev(0), bNext(0), bDelete(0), index(0) {}

PhotoAlbumScreen::~PhotoAlbumScreen() { delete bBack; delete bPrev; delete bNext; delete bDelete; }

void PhotoAlbumScreen::init() {
	if (minecraft->useTouchscreen()) {
		bBack = new Touch::TButton(1, I18n::get("stats.back"));
		bPrev = new Touch::TButton(2, "<");
		bNext = new Touch::TButton(3, ">");
		bDelete = new Touch::TButton(4, I18n::get("portfolio.delete"));
	} else {
		bBack = new Button(1, I18n::get("stats.back"));
		bPrev = new Button(2, "<");
		bNext = new Button(3, ">");
		bDelete = new Button(4, I18n::get("portfolio.delete"));
	}
	buttons.push_back(bBack); buttons.push_back(bPrev); buttons.push_back(bNext); buttons.push_back(bDelete);
	tabButtons.push_back(bPrev); tabButtons.push_back(bNext); tabButtons.push_back(bDelete); tabButtons.push_back(bBack);

	// collect the photos, newest first
	std::string root = minecraft->externalStoragePath.empty() ? "." : minecraft->externalStoragePath;
	folder = root + "/games/com.mojang/photos/";
#if defined(WIN32) && !defined(MCPE_WEB) && !defined(MCPE_MAC)
	WIN32_FIND_DATAA fd;
	HANDLE h = FindFirstFileA((folder + "*.png").c_str(), &fd);
	if (h != INVALID_HANDLE_VALUE) {
		do {
			if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) files.push_back(fd.cFileName);
		} while (FindNextFileA(h, &fd));
		FindClose(h);
	}
#endif
#if defined(MCPE_WEB) || defined(MCPE_MAC)
	if (DIR* d = opendir(folder.c_str())) {
		while (struct dirent* e = readdir(d)) {
			const size_t n = strlen(e->d_name);
			if (n > 4 && strcmp(e->d_name + n - 4, ".png") == 0) files.push_back(e->d_name);
		}
		closedir(d);
	}
#endif
	std::sort(files.begin(), files.end());
	std::reverse(files.begin(), files.end());
}

void PhotoAlbumScreen::setupPositions() {
	bBack->width = 90; bPrev->width = 30; bNext->width = 30; bDelete->width = 70;
	int total = bPrev->width + bBack->width + bDelete->width + bNext->width + 12;
	int x = (width - total) / 2, y = height - 28;
	bPrev->x = x; x += bPrev->width + 4;
	bBack->x = x; x += bBack->width + 4;
	bDelete->x = x; x += bDelete->width + 4;
	bNext->x = x;
	bPrev->y = bBack->y = bDelete->y = bNext->y = y;
}

void PhotoAlbumScreen::render(int xm, int ym, float a) {
	renderBackground();
	char head[96];
	sprintf(head, "%s  %d/%d", I18n::get("portfolio.title").c_str(), files.empty() ? 0 : index + 1, (int)files.size());
	drawCenteredString(font, head, width / 2, 8, 0xffffff);

	if (files.empty()) {
		drawCenteredString(font, I18n::get("portfolio.empty"), width / 2, height / 2 - 4, 0xaaaaaa);
	} else {
		TextureId id = minecraft->textures->loadTexture(folder + files[index], false);
		if (Textures::isTextureIdValid(id)) {
			float aspect = minecraft->height > 0 ? (float)minecraft->width / minecraft->height : 16.0f / 9.0f;
			int availW = width - 40, availH = height - 62;
			int w = availW, h = (int)(w / aspect);
			if (h > availH) { h = availH; w = (int)(h * aspect); }
			int x0 = (width - w) / 2, y0 = 24 + (availH - h) / 2;

			// frame
			fill(x0 - 3, y0 - 3, x0 + w + 3, y0 + h + 3, 0xfff0f0f0);
			minecraft->textures->bind(id);
			glEnable(GL_TEXTURE_2D);
			Tesselator& t = Tesselator::instance;
			t.begin();
			t.color(1.0f, 1.0f, 1.0f);
			t.vertexUV((float)x0,       (float)(y0 + h), 0, 0, 1);
			t.vertexUV((float)(x0 + w), (float)(y0 + h), 0, 1, 1);
			t.vertexUV((float)(x0 + w), (float)y0,       0, 1, 0);
			t.vertexUV((float)x0,       (float)y0,       0, 0, 0);
			t.draw();
		}
	}
	super::render(xm, ym, a);
}

void PhotoAlbumScreen::buttonClicked(Button* button) {
	int n = (int)files.size();
	if (button->id == bBack->id) minecraft->setScreen(NULL);
	else if (button->id == bPrev->id && n) index = (index + n - 1) % n;
	else if (button->id == bNext->id && n) index = (index + 1) % n;
	else if (button->id == bDelete->id && n) {
#if defined(WIN32) && !defined(MCPE_WEB) && !defined(MCPE_MAC)
		DeleteFileA((folder + files[index]).c_str());
#endif
#if defined(MCPE_WEB) || defined(MCPE_MAC)
		remove((folder + files[index]).c_str());
#endif
		files.erase(files.begin() + index);
		if (index >= (int)files.size()) index = files.empty() ? 0 : (int)files.size() - 1;
	}
}
