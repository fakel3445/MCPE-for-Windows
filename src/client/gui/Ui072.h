#ifndef NET_MINECRAFT_CLIENT_GUI__Ui072_H__
#define NET_MINECRAFT_CLIENT_GUI__Ui072_H__

#include <string>
#include <vector>
#include "GuiComponent.h"
#include "components/Button.h"

class Minecraft;

/**
 * Drawing helpers for the look of Pocket Edition 0.7.x menus: flat beige panels and buttons
 * with a light top/left edge and a dark bottom/right edge, a purple header bar and a blurred
 * world picture behind the menus. Everything except the icons is drawn with plain rectangles.
 */
class Ui072: public GuiComponent
{
public:
	static Ui072& g();

	// Icons of the sprite sheet gui/ui072.png (cells of 32x32 pixels)
	enum Icon { ICON_WRENCH = 0, ICON_GAME, ICON_CONTROLS, ICON_GRAPHICS, ICON_AUDIO, ICON_REDX, ICON_TROPHY, ICON_COUNT };

	// Palette (ARGB)
	enum {
		FACE      = 0xff958681,
		LIGHT     = 0xffbdb2ac,
		DARK      = 0xff2c2729,
		PRESSED   = 0xff716567,
		HDR_FACE  = 0xff736971,
		HDR_LIGHT = 0xff91888d,
		HDR_DARK  = 0xff121214,
		FIELD     = 0xff323031,
		FIELD_EDGE= 0xff474145,
		TEXT      = 0xffffffff,
		TEXT_DIM  = 0xffc9bfba,
		TEXT_OFF  = 0xffa0a0a0
	};

	// Beige button. pressed = darker "selected" look with the edges swapped
	void button(int x, int y, int w, int h, bool pressed, bool active, bool hover = false);
	// Switch of the settings: off = dark body, beige knob on the left; on = light body, white knob on the right
	void toggle(int x, int y, int w, int h, bool on, bool hover = false);
	// Slider of the settings: thin grey line, beige handle. position 0..1; ticks = number of detents (0 = none)
	void slider(int x, int y, int w, int h, float position, int ticks = 0, bool hover = false);
	// Big beige panel (list background, dialog body)
	void panel(int x, int y, int w, int h);
	// Purple bar on top of the screen with the dark shadow line below it
	void header(int width, int height);
	// Dark text input box
	void field(int x, int y, int w, int h, bool focus);
	// Blurred world picture behind the menus (falls back to the dirt texture)
	void background(Minecraft* mc, int width, int height);
	// Sprite from the sheet, its pixel size is the size in GUI units times 'mul'
	void icon(Minecraft* mc, int id, int cx, int cy, float mul = 1.0f);
	static int iconWidth(int id);
	static int iconHeight(int id);
	// Text with a shadow: left aligned / centered horizontally on cx, vertical centre on cy.
	// scale 0 = automatic: the text grows together with the layout (window size)
	void text(Minecraft* mc, const std::string& s, int x, int cy, int color, float scale = 0);
	void textCentered(Minecraft* mc, const std::string& s, int cx, int cy, int color, float scale = 0);
	// Same without the shadow
	void textPlain(Minecraft* mc, const std::string& s, int x, int cy, int color, float scale = 0);
	// Width of the text in GUI units as drawn with the given scale
	static int textWidth(Minecraft* mc, const std::string& s, float scale = 0);
	// Automatic text scale for the current window (1.0 .. 1.5 in steps of 0.25)
	static float textScale(Minecraft* mc);
	// Largest scale (not above the automatic one, not below 0.6) at which the text fits into maxWidth
	static float scaleToFit(Minecraft* mc, const std::string& s, int maxWidth);
	// Common scale for a column of labels: the largest scale (not above the automatic one, not below 0.6)
	// at which the widest label is no wider than maxWidth. outWidth = width of the widest label as drawn.
	static float columnScale(Minecraft* mc, const std::string* labels, int count, int maxWidth, int* outWidth = 0);
	// Text split into lines no wider than maxWidth (GUI units) at the given scale (0 = automatic)
	static std::vector<std::string> wrap(Minecraft* mc, const std::string& text, int maxWidth, float scale = 0);
	// Clip following drawing to a rectangle in GUI coordinates (call clipOff afterwards)
	void clip(Minecraft* mc, int x, int y, int w, int h);
	void clipOff();
	// Size factor of the layout: 1.0 at a GUI width of 320 units
	static float k(int guiWidth);
	// Text cut to the given width (adds ".." when it does not fit)
	static std::string fit(Minecraft* mc, const std::string& s, int maxWidth, float scale = 0);
};

/** Mouse position in GUI coordinates (Screen::render already gets GUI units, so this only passes them on) */
void ui072Mouse(int rawX, int rawY, int& gx, int& gy);

/** Button in the 0.7.x look. Can show an icon instead of a caption and be drawn "pressed" (toggled). */
class Btn072: public Button
{
	typedef Button super;
public:
	Btn072(int id, const std::string& msg);
	Btn072(int id, int x, int y, int w, int h, const std::string& msg);
	virtual void render(Minecraft* minecraft, int xm, int ym);
	virtual bool clicked(Minecraft* minecraft, int mx, int my);

	bool toggled;    // drawn in the pressed look
	int  icon;       // -1: caption, otherwise Ui072::Icon
	float iconScale;
	int  textColor;  // 0: default
	bool flat;       // no frame at all (only caption / icon)
};

#endif /*NET_MINECRAFT_CLIENT_GUI__Ui072_H__*/
