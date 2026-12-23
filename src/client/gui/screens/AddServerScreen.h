#ifndef NET_MINECRAFT_CLIENT_GUI_SCREENS__AddServerScreen_H__
#define NET_MINECRAFT_CLIENT_GUI_SCREENS__AddServerScreen_H__

#include <string>
#include "../Screen.h"
#include "../Ui072.h"

class TextField;

/** "Add Server": name, address and port of a server; it is saved to externalServers.txt
    and appears in the Play list. */
class AddServerScreen: public Screen
{
	typedef Screen super;
public:
	AddServerScreen();
	virtual ~AddServerScreen();

	virtual void init();
	virtual void setupPositions();
	virtual void render(int xm, int ym, float a);
	virtual void buttonClicked(Button* button);
	virtual void mouseClicked(int x, int y, int buttonNum);
	virtual void keyPressed(int eventKey);
	virtual void keyboardNewChar(char inputChar);
	virtual bool handleBackEvent(bool isDown);

private:
	void save();
	void goBack();

	Btn072 bBack, bSave;
	TextField *tfName, *tfHost, *tfPort;
	std::string name, host, port;
	int headerH, panelX, panelY, panelW, panelH, labelX;
};

#endif
