#ifndef NET_MINECRAFT_CLIENT_GUI_SCREENS__DemoChooseLevelScreen_H__
#define NET_MINECRAFT_CLIENT_GUI_SCREENS__DemoChooseLevelScreen_H__

#include "ChooseLevelScreen.h"
#include "../Ui072.h"
class TextField;

/** "Create a Local Game": name, seed, Creative / Survival and "Generate World" (0.7.x look) */
class SimpleChooseLevelScreen: public ChooseLevelScreen
{
public:
	SimpleChooseLevelScreen(const std::string& levelName);

	virtual ~SimpleChooseLevelScreen();

	void init();

	void setupPositions();

	void render(int xm, int ym, float a);

	void buttonClicked(Button* button);
	bool handleBackEvent(bool isDown);
	void mouseClicked(int x, int y, int buttonNum);
	void keyPressed(int eventKey);
	void keyboardNewChar(char inputChar);

private:
	void generate();
	void goBack();

	Btn072 bBack;
	Btn072 bCreative;
	Btn072 bSurvival;
	Btn072 bGenerate;
	bool creative;
	bool hasChosen;

	std::string levelName;
	std::string seedText;
	TextField* tfName;
	TextField* tfSeed;

	int headerH, panelX, panelY, panelW, panelH, labelX;
};

#endif /*NET_MINECRAFT_CLIENT_GUI_SCREENS__DemoChooseLevelScreen_H__*/
