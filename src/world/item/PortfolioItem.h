#ifndef NET_MINECRAFT_WORLD_ITEM__PortfolioItem_H__
#define NET_MINECRAFT_WORLD_ITEM__PortfolioItem_H__

#include "Item.h"
#include "ItemInstance.h"
#include "../entity/player/Player.h"
#ifndef STANDALONE_SERVER
#include "../../client/gui/screens/PhotoAlbumScreen.h"
#endif

// Book with the photos taken by the camera
class PortfolioItem: public Item
{
	typedef Item super;
public:
	PortfolioItem(int id): super(id) { maxStackSize = 1; }

	ItemInstance* use(ItemInstance* itemInstance, Level* level, Player* player) {
#ifndef STANDALONE_SERVER
		PhotoAlbumScreen::open(player);
#endif
		return itemInstance;
	}
};

#endif
