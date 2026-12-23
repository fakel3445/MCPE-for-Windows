#ifndef NET_MINECRAFT_CLIENT_GUI_SCREENS__GamespaceScreen_H__
#define NET_MINECRAFT_CLIENT_GUI_SCREENS__GamespaceScreen_H__

#include <string>
#include <vector>
#include "../Screen.h"
#include "../Ui072.h"

class TextField;

/** The "Gamespace" page of the main menu (the place of "Play on Realms" in 0.7.x):
    account, sync of worlds and screenshots. */
class GamespaceScreen: public Screen
{
	typedef Screen super;
public:
	GamespaceScreen();
	virtual ~GamespaceScreen();

	virtual void init();
	virtual void setupPositions();
	virtual void tick();
	virtual void render(int xm, int ym, float a);
	virtual void buttonClicked(Button* button);
	virtual void mouseClicked(int x, int y, int buttonNum);
	virtual void keyPressed(int eventKey);
	virtual void keyboardNewChar(char inputChar);
	virtual bool handleBackEvent(bool isDown);

private:
	void applyState();
	std::vector<std::string> wrap(const std::string& text, int maxW, float scale);
	void goBack();

	Btn072 bBack, bTop;
	Btn072 bSignIn, bRegister;
	Btn072 bSync, bPick, bNick, bAuto, bShots, bStats;
	TextField* tfName;
	TextField* tfPass;
	std::string name, password;
	bool lastSignedIn;
	bool showForm;   // sign-in form instead of the description (signed out)
	int headerH, panelX, panelY, panelW, panelH;
	int statusY, labelX;
};

#endif
