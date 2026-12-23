#ifndef NET_MINECRAFT_CLIENT_GUI__AchievementsScreen_H__
#define NET_MINECRAFT_CLIENT_GUI__AchievementsScreen_H__

#include "../Screen.h"
#include "../Ui072.h"
#include "../GuiComponent.h"

class Minecraft;

/**
 * Achievements as a map like in the PC version: items in frames connected by lines, the map is
 * dragged with the mouse, the mouse wheel moves it up and down, a tooltip tells what an
 * achievement is for. Unlocked ones are bright, the next possible ones are dimmed, the rest is dark.
 */
class AchievementsMap: public GuiComponent
{
public:
	AchievementsMap();
	// Draws the map into the rectangle (GUI units); mx / my is the mouse position
	void render(Minecraft* mc, int x, int y, int w, int h, int mx, int my);
	void mouseClicked(int mx, int my);
	void mouseReleased();
	void mouseWheel(int dy);
private:
	void layout(Minecraft* mc);
	void clampPan();
	int  nodeAt(int mx, int my);
	void nodeCenter(int node, int& cx, int& cy);
	void drawTooltip(Minecraft* mc, int node, int mx, int my);

	int rx, ry, rw, rh;     // rectangle of the last render
	int pitch, frame;       // distance between nodes / size of a frame (GUI units)
	float panU, panV;       // position of the node (0,0) from the corner of the rectangle, in nodes
	bool centered;
	bool dragging;
	int pressX, pressY;
	float panAtPressU, panAtPressV;
};

/** The map on its own screen (the settings show it as a tab instead). */
class AchievementsScreen: public Screen
{
	typedef Screen super;
public:
	AchievementsScreen();

	virtual void init();
	virtual void setupPositions();
	virtual void render(int xm, int ym, float a);
	virtual void buttonClicked(Button* button);
	virtual void mouseClicked(int x, int y, int buttonNum);
	virtual void mouseReleased(int x, int y, int buttonNum);
	virtual void mouseWheel(int dy);
	virtual bool handleBackEvent(bool isDown);
private:
	Btn072 bBack;
	AchievementsMap map;
	int headerH;
};

#endif
