#ifndef NET_MINECRAFT_CLIENT_GUI__StatsScreen_H__
#define NET_MINECRAFT_CLIENT_GUI__StatsScreen_H__

#include "../Screen.h"
#include "../Ui072.h"

class Button;

/** Play statistics in the 0.7.x look: a panel with one line per value. */
class StatsScreen: public Screen
{
	typedef Screen super;
public:
	StatsScreen();

	void init();
	void setupPositions();
	void render(int xm, int ym, float a);
	virtual bool handleBackEvent(bool isDown);
protected:
	void buttonClicked(Button* button);
private:
	Btn072 bBack;
	int headerH, panelX, panelY, panelW, panelH;
};

#endif
