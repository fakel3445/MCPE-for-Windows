#include "Ui072.h"
#include "Font.h"
#include "Gui.h"
#include "Screen.h"
#include "../Minecraft.h"
#include "../renderer/Tesselator.h"
#include "../renderer/Textures.h"
#include "../renderer/gles.h"

Ui072& Ui072::g()
{
	static Ui072 instance;
	return instance;
}

float Ui072::k(int guiWidth)
{
	float v = guiWidth / 320.0f;
	if (v < 0.8f) v = 0.8f;
	if (v > 1.5f) v = 1.5f;
	return v;
}

void ui072Mouse(int rawX, int rawY, int& gx, int& gy)
{
	gx = rawX;
	gy = rawY;
}

void Ui072::button(int x, int y, int w, int h, bool pressed, bool active, bool hover)
{
	int face = pressed ? (int)PRESSED : (int)FACE;
	if (!active) face = 0xff7d716d;
	else if (hover && !pressed) face = 0xffa09089;
	const int hi = pressed ? (int)DARK : (int)LIGHT;
	const int lo = pressed ? (int)LIGHT : (int)DARK;
	fill(x, y, x + w, y + h, face);
	fill(x, y, x + w, y + 1, hi);
	fill(x, y, x + 1, y + h, hi);
	fill(x, y + h - 2, x + w, y + h, lo);
	fill(x + w - 1, y, x + w, y + h, lo);
}

void Ui072::toggle(int x, int y, int w, int h, bool on, bool hover)
{
	// frame: light outer line, dark inner line
	fill(x, y, x + w, y + h, hover ? 0xffc4c2c3 : 0xff9d9b9c);
	fill(x + 1, y + 1, x + w - 1, y + h - 1, 0xff454345);
	const int bx0 = x + 2, by0 = y + 2, bx1 = x + w - 2, by1 = y + h - 2;
	fill(bx0, by0, bx1, by1, on ? 0xffcbc2c1 : 0xff59585a);
	const int half = (bx1 - bx0) / 2;

	// knob
	if (on) {
		const int kx0 = bx1 - half;
		fill(kx0, by0, bx1, by1, 0xffffffff);
		fill(kx0, by0, kx0 + 1, by1, 0xffe3dcdc);
		fill(kx0, by1 - 1, bx1, by1, 0xffdcd3d3);
	} else {
		const int kx1 = bx0 + half;
		fill(bx0, by0, kx1, by1, 0xffbcb1ac);
		fill(bx0, by0, kx1, by0 + 1, 0xffe6dcd8);
		fill(bx0, by0, bx0 + 1, by1, 0xffe6dcd8);
		fill(kx1 - 1, by0, kx1, by1, 0xff3d3a3b);
		fill(bx0, by1 - 1, kx1, by1, 0xff8f8581);
	}

	// indicator in the other half of the switch
	const int ix0 = on ? bx0 : bx1 - half;
	const int cx = ix0 + half / 2, cy = (by0 + by1) / 2;
	const int r = (by1 - by0) / 3 > 4 ? 4 : (by1 - by0) / 3;
	if (on) {
		fill(cx - r / 2 - 1, cy - r, cx + r / 2 + 1, cy + r, 0xff8a8484);
		fill(cx - r / 2, cy - r + 1, cx + r / 2, cy + r - 1, 0xffffffff);
	} else {
		fill(cx - r, cy - r, cx + r, cy + r, 0xff3a393a);
		fill(cx - r + 1, cy - r + 1, cx + r - 1, cy + r - 1, 0xff6e6d6f);
		fill(cx - 1, cy - 1, cx + 1, cy + 2, 0xff4a494b);
	}
}

void Ui072::slider(int x, int y, int w, int h, float position, int ticks, bool hover)
{
	const int track = 0xff6e6e70;
	const int kw = 8;
	const int cy = y + h / 2;
	fill(x, cy - 1, x + w, cy + 1, track);        // the line
	fill(x, cy - 4, x + 2, cy + 4, track);        // cap at the left end
	if (ticks > 1) {
		for (int i = 1; i < ticks; ++i) {
			const int tx = x + kw / 2 + i * (w - kw) / (ticks - 1);
			fill(tx, cy - 3, tx + 1, cy + 3, track);
		}
	}
	if (position < 0) position = 0;
	if (position > 1) position = 1;
	const int hx = x + (int)(position * (w - kw));
	const int top = y + 1, bottom = y + h - 1;
	fill(hx, top, hx + kw, bottom, hover ? 0xff6a676a : 0xff4b494b);              // dark frame
	fill(hx + 1, top + 1, hx + kw - 1, bottom - 1, 0xffbcb1ac);                   // beige face
	fill(hx + 1, top + 1, hx + kw - 1, top + 2, 0xffe8dedb);                      // light top edge
	fill(hx + 1, top + 1, hx + 2, bottom - 1, 0xffd9cfcb);                        // light left edge
	fill(hx + 1, bottom - 3, hx + kw - 1, bottom - 1, 0xff5e5658);                // dark bottom band
}

void Ui072::panel(int x, int y, int w, int h)
{
	fill(x, y, x + w, y + h, FACE);
	fill(x, y, x + w, y + 2, LIGHT);
	fill(x, y, x + 2, y + h, LIGHT);
	fill(x, y + h - 2, x + w, y + h, 0xff5f5451);
	fill(x + w - 2, y, x + w, y + h, 0xff5f5451);
}

void Ui072::header(int width, int height)
{
	fill(0, 0, width, height, HDR_FACE);
	fill(0, 0, width, 1, HDR_LIGHT);
	fill(0, height - 1, width, height, HDR_LIGHT);
	fill(0, height, width, height + 2, HDR_DARK);
}

void Ui072::field(int x, int y, int w, int h, bool focus)
{
	fill(x, y, x + w, y + h, focus ? (int)LIGHT : (int)FIELD_EDGE);
	fill(x + 1, y + 1, x + w - 1, y + h - 1, FIELD);
}

void Ui072::background(Minecraft* mc, int width, int height)
{
	// option "panorama": the turning cube instead of the still picture (only while there is no world behind the menu)
	if (mc->options.panorama && !mc->isLevelGenerated() && Screen::drawPanoramaCube(mc)) {
		fill(0, 0, width, height, 0x40000000);
		return;
	}
	TextureId id = mc->textures->loadAndBindTexture("gui/menu_bg.png");
	if (!Textures::isTextureIdValid(id)) {
		fill(0, 0, width, height, 0xff6f9fd8);
		return;
	}
	glDisable2(GL_FOG);
	glDisable2(GL_BLEND);
	glEnable2(GL_TEXTURE_2D);
	const float texAspect = 2.0f;
	const float scrAspect = (float)width / (float)(height > 0 ? height : 1);
	float u0 = 0, u1 = 1, v0 = 0, v1 = 1;
	if (scrAspect > texAspect) {
		const float vh = texAspect / scrAspect;
		v0 = (1 - vh) / 2; v1 = v0 + vh;
	} else {
		const float uw = scrAspect / texAspect;
		u0 = (1 - uw) / 2; u1 = u0 + uw;
	}
	Tesselator& t = Tesselator::instance;
	glColor4f2(1, 1, 1, 1);
	t.begin();
	t.vertexUV(0, (float)height, 0, u0, v1);
	t.vertexUV((float)width, (float)height, 0, u1, v1);
	t.vertexUV((float)width, 0, 0, u1, v0);
	t.vertexUV(0, 0, 0, u0, v0);
	t.draw();
}

static const int ICON_W[Ui072::ICON_COUNT] = { 20, 19, 18, 19, 18, 10, 18 };
static const int ICON_H[Ui072::ICON_COUNT] = { 19, 16, 15, 16, 18, 10, 18 };

int Ui072::iconWidth(int id)  { return (id >= 0 && id < ICON_COUNT) ? ICON_W[id] : 0; }
int Ui072::iconHeight(int id) { return (id >= 0 && id < ICON_COUNT) ? ICON_H[id] : 0; }

void Ui072::icon(Minecraft* mc, int id, int cx, int cy, float mul)
{
	if (id < 0 || id >= ICON_COUNT) return;
	TextureId tex = mc->textures->loadAndBindTexture("gui/ui072.png");
	if (!Textures::isTextureIdValid(tex)) return;
	glEnable2(GL_BLEND);
	glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glColor4f2(1, 1, 1, 1);
	const float w = ICON_W[id] * mul, h = ICON_H[id] * mul;
	blit(cx - w / 2, cy - h / 2, id * 32, 0, w, h, ICON_W[id], ICON_H[id]);
	glDisable2(GL_BLEND);
}

float Ui072::textScale(Minecraft* mc)
{
	const float guiW = mc->width * Gui::InvGuiScale;
	const float kk = k((int)guiW);
	if (kk <= 1.0f) return 1.0f;
	return (float)((int)(kk * 4 + 0.5f)) / 4.0f;
}

int Ui072::textWidth(Minecraft* mc, const std::string& s, float scale)
{
	if (scale <= 0) scale = textScale(mc);
	return (int)(mc->font->width(s) * scale + 0.5f);
}

float Ui072::scaleToFit(Minecraft* mc, const std::string& s, int maxWidth)
{
	float sc = textScale(mc);
	const int raw = mc->font->width(s);
	if (raw > 0 && raw * sc > maxWidth) {
		sc = (float)maxWidth / (float)raw;
		if (sc < 0.6f) sc = 0.6f;
	}
	return sc;
}

float Ui072::columnScale(Minecraft* mc, const std::string* labels, int count, int maxWidth, int* outWidth)
{
	int widest = 0;
	for (int i = 0; i < count; ++i) {
		const int w = mc->font->width(labels[i]);
		if (w > widest) widest = w;
	}
	float sc = textScale(mc);
	if (widest > 0 && widest * sc > maxWidth) {
		sc = (float)maxWidth / (float)widest;
		if (sc < 0.6f) sc = 0.6f;
	}
	if (outWidth) {
		int w = (int)(widest * sc + 0.5f);
		*outWidth = w > maxWidth ? maxWidth : w;
	}
	return sc;
}

std::vector<std::string> Ui072::wrap(Minecraft* mc, const std::string& text, int maxWidth, float scale)
{
	std::vector<std::string> lines;
	std::string line, word;
	for (size_t i = 0; i <= text.size(); ++i) {
		if (i == text.size() || text[i] == ' ') {
			if (!word.empty()) {
				const std::string trial = line.empty() ? word : line + " " + word;
				if (!line.empty() && textWidth(mc, trial, scale) > maxWidth) {
					lines.push_back(line);
					line = word;
				} else {
					line = trial;
				}
				word.clear();
			}
		} else {
			word += text[i];
		}
	}
	if (!line.empty()) lines.push_back(line);
	return lines;
}

static void drawScaled(Minecraft* mc, const std::string& s, float x, float top, int color, float scale, bool shadow)
{
	if (scale > 0.99f && scale < 1.01f) {
		if (shadow) mc->font->drawShadow(s, x, top, color);
		else mc->font->draw(s, x, top, color);
		return;
	}
	glPushMatrix();
	glTranslatef(x, top, 0);
	glScalef(scale, scale, 1);
	if (shadow) mc->font->drawShadow(s, 0, 0, color);
	else mc->font->draw(s, 0, 0, color);
	glPopMatrix();
}

void Ui072::text(Minecraft* mc, const std::string& s, int x, int cy, int color, float scale)
{
	if (scale <= 0) scale = textScale(mc);
	drawScaled(mc, s, (float)x, cy - 4 * scale, color, scale, true);
}

void Ui072::textPlain(Minecraft* mc, const std::string& s, int x, int cy, int color, float scale)
{
	if (scale <= 0) scale = textScale(mc);
	drawScaled(mc, s, (float)x, cy - 4 * scale, color, scale, false);
}

void Ui072::textCentered(Minecraft* mc, const std::string& s, int cx, int cy, int color, float scale)
{
	if (scale <= 0) scale = textScale(mc);
	const float w = mc->font->width(s) * scale;
	drawScaled(mc, s, cx - w / 2, cy - 4 * scale, color, scale, true);
}

void Ui072::clip(Minecraft* mc, int x, int y, int w, int h)
{
	const float s = Gui::GuiScale;
	glEnable2(GL_SCISSOR_TEST);
	glScissor((int)(x * s), (int)(mc->height - (y + h) * s), (int)(w * s), (int)(h * s));
}

void Ui072::clipOff()
{
	glDisable2(GL_SCISSOR_TEST);
}

std::string Ui072::fit(Minecraft* mc, const std::string& s, int maxWidth, float scale)
{
	if (textWidth(mc, s, scale) <= maxWidth) return s;
	std::string r = s;
	while (r.length() > 1 && textWidth(mc, r + "..", scale) > maxWidth)
		r.erase(r.length() - 1);
	return r + "..";
}

//
// Btn072
//
Btn072::Btn072(int id, const std::string& msg)
:	super(id, msg), toggled(false), icon(-1), iconScale(1.0f), textColor(0), flat(false)
{
	width = 100; height = 29;
}

Btn072::Btn072(int id, int x, int y, int w, int h, const std::string& msg)
:	super(id, x, y, w, h, msg), toggled(false), icon(-1), iconScale(1.0f), textColor(0), flat(false)
{
}

bool Btn072::clicked(Minecraft* mc, int mx, int my)
{
	return visible && super::clicked(mc, mx, my);
}

void Btn072::render(Minecraft* mc, int xm, int ym)
{
	if (!visible) return;
	Ui072& ui = Ui072::g();
	int gx, gy;
	ui072Mouse(xm, ym, gx, gy);
	const bool over = active && isInside(gx, gy);
	const bool down = active && _currentlyDown && over;
	if (!flat)
		ui.button(x, y, width, height, toggled || down, active, over);
	const int cx = x + width / 2;
	const int cy = y + (height - 2) / 2 + ((toggled || down) ? 1 : 0);
	if (icon >= 0) {
		ui.icon(mc, icon, cx, cy, iconScale);
	} else {
		int col = textColor ? textColor : (int)Ui072::TEXT;
		if (!active) col = Ui072::TEXT_OFF;
		// the caption follows the window size and shrinks when the button is too narrow
		const std::string cap = msg;
		const float sc = Ui072::scaleToFit(mc, cap, width - 6);
		ui.textCentered(mc, Ui072::fit(mc, cap, width - 4, sc), cx, cy, col, sc);
	}
}
