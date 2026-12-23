#ifndef NET_MINECRAFT_CLIENT_GUI__PhotoAlbumScreen_H__
#define NET_MINECRAFT_CLIENT_GUI__PhotoAlbumScreen_H__

#include "../Screen.h"
#include <string>
#include <vector>

class Button;
class Minecraft;
class Player;

// "Portfolio": a book that shows every photo taken with the camera
class PhotoAlbumScreen: public Screen
{
	typedef Screen super;
public:
	PhotoAlbumScreen();
	~PhotoAlbumScreen();

	static void setMinecraft(Minecraft* mc);
	static void open(Player* who); // only does something for the local player

	void init();
	void setupPositions();
	void render(int xm, int ym, float a);
protected:
	void buttonClicked(Button* button);
private:
	Button* bBack;
	Button* bPrev;
	Button* bNext;
	Button* bDelete;
	int index;
	std::string folder;
	std::vector<std::string> files;
};

#endif
