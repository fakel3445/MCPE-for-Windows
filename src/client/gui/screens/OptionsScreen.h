#ifndef NET_MINECRAFT_CLIENT_GUI_SCREENS__OptionsScreen_H__
#define NET_MINECRAFT_CLIENT_GUI_SCREENS__OptionsScreen_H__

#include <vector>
#include "../Screen.h"
#include "../Ui072.h"
#include "AchievementsScreen.h"

class OptionsPane;

/** Options in the style of Pocket Edition 0.7.x: icon tabs on the left (Game, Controls, Graphics,
    Audio, Achievements), header "Back | Options", the settings of the selected tab on the right.
    The last tab shows the achievements as a map. */
class OptionsScreen: public Screen
{
	typedef Screen super;
	void init();

	void generateOptionScreens();
	void commitNickname();

public:
	OptionsScreen(bool fromGame = false);
	~OptionsScreen();
	void setupPositions();
	void buttonClicked( Button* button );
	void render(int xm, int ym, float a);
	void removed();
	void selectCategory(int index);

	virtual void keyPressed( int eventKey );
	virtual void keyboardNewChar( char inputChar );
	virtual void mouseClicked( int x, int y, int buttonNum );
	virtual void mouseReleased( int x, int y, int buttonNum );
	virtual void mouseWheel( int dy );
	virtual bool handleBackEvent( bool isDown );
	virtual void tick();
	virtual bool isInGameScreen() { return fromGame; }
private:
	void showPane(int paneIndex);
	void layoutPane();
	int  contentHeight();
	void close();

	Btn072 bBack;
	Btn072 bQuit;	// "to the main menu", only in the settings opened from the game
	std::vector<Btn072*> tabs;
	std::vector<OptionsPane*> optionPanes;  // 0..3 = tabs, 4 = key bindings, 5 = about
	OptionsPane* currentOptionPane;
	AchievementsMap achMap;
	int currentPaneIndex;
	int selectedCategory;
	bool fromGame;
	int scrollY;
	int headerH, stripW, contentX, contentW;
};

#endif /*NET_MINECRAFT_CLIENT_GUI_SCREENS__OptionsScreen_H__*/
