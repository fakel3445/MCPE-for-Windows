#ifndef NET_MINECRAFT_CLIENT_GUI_SCREENS__GamespaceSelectScreen_H__
#define NET_MINECRAFT_CLIENT_GUI_SCREENS__GamespaceSelectScreen_H__

#include <vector>
#include "../Screen.h"
#include "../Ui072.h"
#include "../../gamespace/Gamespace.h"

/** Lists the worlds and screenshots (on this PC and on the Gamespace server) so the player can
    tick what to upload or download. */
class GamespaceSelectScreen: public Screen
{
	typedef Screen super;
public:
	GamespaceSelectScreen();

	virtual void init();
	virtual void setupPositions();
	virtual void tick();
	virtual void render(int xm, int ym, float a);
	virtual void buttonClicked(Button* button);
	virtual void mouseClicked(int x, int y, int buttonNum);
	virtual void mouseWheel(int dy);
	virtual void keyPressed(int eventKey);
	virtual bool handleBackEvent(bool isDown);

private:
	void goBack();
	int rowsPerPage();
	int pageCount();
	float rowScale();
	std::vector<GsItem> selected(bool forUpload);

	Btn072 bBack, bAll, bUp, bDown, bRefresh, bPrev, bNext;
	int headerH, panelX, panelY, panelW, panelH;
	int listTop, listBottom, rowH, statusY;
	std::vector<GsItem> items;
	std::vector<char> checked;
	bool loaded;
	bool pendingRefresh;
	int page;
};

#endif
