#ifndef NET_MINECRAFT_CLIENT_GUI_SCREENS__PlayScreen_H__
#define NET_MINECRAFT_CLIENT_GUI_SCREENS__PlayScreen_H__

#include <string>
#include <vector>
#include "../Screen.h"
#include "../Ui072.h"
#include "../../../network/RakNetInstance.h"
#include "../../../world/level/storage/LevelStorageSource.h"

/**
 * "Play" screen in the style of Pocket Edition 0.7.x. One list for everything:
 * games found on the local network and added servers come first (coloured text, owner / address /
 * world name), then the saved worlds. Header: Back | Play | New | Edit.
 * Edit mode shows the seed of every world and a red X to delete worlds / servers, and an "Add server"
 * button appears in the header left of Cancel (servers are only added from there).
 */
class PlayScreen: public Screen
{
	typedef Screen super;
public:
	PlayScreen();
	virtual ~PlayScreen();

	virtual void init();
	virtual void setupPositions();
	virtual void tick();
	virtual void render(int xm, int ym, float a);
	virtual void buttonClicked(Button* button);
	virtual void mouseClicked(int x, int y, int buttonNum);
	virtual void mouseReleased(int x, int y, int buttonNum);
	virtual void mouseWheel(int dy);
	virtual bool handleBackEvent(bool isDown);
	virtual bool isInGameScreen() { return false; }

private:
	enum Kind { K_LAN, K_SERVER, K_WORLD };
	struct Entry {
		Entry(): kind(K_WORLD), serverIndex(-1), worldIndex(-1) {}
		int kind;
		std::string title, sub, seed;
		std::string address;        // K_SERVER
		PingedCompatibleServer lan; // K_LAN
		int serverIndex;            // K_SERVER: index in externalServers.txt
		int worldIndex;             // K_WORLD: index in 'worlds'
	};

	void loadWorlds();
	void buildEntries();
	std::string lanSignature();
	void goBack();
	void activate(int index);
	void deleteEntry(int index);
	void setEditMode(bool on);

	int  indexAt(int x, int y);
	bool hitDelete(int index, int x, int y);
	int  rowTop(int index);
	int  maxScroll();
	void clampScroll();

	Btn072 bBack, bNew, bEdit, bCancel, bAdd;
	LevelSummaryList worlds;
	std::vector<Entry> entries;
	std::string lanSig;
	bool editMode;

	int scroll;
	int pressed, pressY, scrollAtPress;
	bool dragging;

	int headerH, panelX, panelY, panelW, panelH, itemH, stride;
};

#endif
