#ifndef NET_MINECRAFT_WORLD_ITEM__MinecartItem_H__
#define NET_MINECRAFT_WORLD_ITEM__MinecartItem_H__

#include "Item.h"
#include "ItemInstance.h"
#include "../level/Level.h"
#include "../level/tile/RailTile.h"
#include "../entity/player/Player.h"
#include "../entity/item/Minecart.h"

class MinecartItem: public Item
{
	typedef Item super;
public:
	MinecartItem(int id, int cartType)
	:	super(id), cartType(cartType)
	{
		maxStackSize = 1;
	}

	bool useOn(ItemInstance* itemInstance, Player* player, Level* level, int x, int y, int z, int face, float clickX, float clickY, float clickZ) {
		if (!RailTile::isRail(level->getTile(x, y, z))) return false;
		if (!level->isClientSide) {
			float yy = y + 0.0625f;
			level->addEntity(new Minecart(level, x + 0.5f, yy + 0.125f, z + 0.5f, cartType));
		}
		if (!player->abilities.instabuild) --itemInstance->count;
		return true;
	}

	int cartType;
};

#endif
