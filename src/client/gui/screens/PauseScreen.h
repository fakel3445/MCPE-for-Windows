#ifndef NET_MINECRAFT_CLIENT_GUI__PauseScreen_H__
#define NET_MINECRAFT_CLIENT_GUI__PauseScreen_H__

#include "../Screen.h"
#include "../Ui072.h"

/** "Game menu" in the style of Pocket Edition 0.7.x: Back to game / Options / Quit to title on the
    left, the list of players on the right, the game stays visible (darkened) behind. */
class PauseScreen: public Screen
{
	typedef Screen super;
public:
	PauseScreen(bool wasBackPaused);
	~PauseScreen();

	void init();
	void setupPositions();

	void tick();
	void render(int xm, int ym, float a);
protected:
	void buttonClicked(Button* button);
private:
	void updateServerVisibilityText();

	int visibleTime;
	bool wasBackPaused;

	Btn072 bContinue;
	Btn072 bOptions;
	Btn072 bQuit;
	Btn072 bExtra;        // "Quit and copy map" (guest) or the server visibility switch (host)
	enum ExtraKind { EXTRA_NONE, EXTRA_COPY, EXTRA_VISIBILITY };
	int extra;

	int colX, colW, btnH, stride, titleY, listX, listY, listW, listH;
};

#endif /*NET_MINECRAFT_CLIENT_GUI__PauseScreen_H__*/
