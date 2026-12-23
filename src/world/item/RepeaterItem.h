#ifndef NET_MINECRAFT_WORLD_ITEM__RepeaterItem_H__
#define NET_MINECRAFT_WORLD_ITEM__RepeaterItem_H__

#include "Item.h"
#include "ItemInstance.h"
#include "ItemCategory.h"
#include "../Facing.h"
#include "../level/Level.h"
#include "../level/tile/Tile.h"
#include "../entity/player/Player.h"
#include "../../util/Mth.h"

class RepeaterItem: public Item
{
	typedef Item super;
public:
	RepeaterItem(int id) : super(id) {
		setIcon(6, 5);
		setCategory(ItemCategory::Mechanisms);
		setDescriptionId("diode");
	}

	bool useOn(ItemInstance* instance, Player* player, Level* level, int x, int y, int z, int face, float cx, float cy, float cz) {
		switch (face) {
			case Facing::DOWN : y--; break;
			case Facing::UP   : y++; break;
			case Facing::NORTH: z--; break;
			case Facing::SOUTH: z++; break;
			case Facing::WEST : x--; break;
			case Facing::EAST : x++; break;
		}
		if (instance->count == 0) return false;
		if (!level->mayPlace(Tile::diode_off->id, x, y, z, false, face)) return false;
		// output points away from the player: yaw 0 looks to +z (south)
		int dir = ((Mth::floor(player->yRot * 4.0f / 360.0f + 0.5f) & 3) + 2) & 3;
		if (level->setTileAndData(x, y, z, Tile::diode_off->id, dir)) {
			Tile::diode_off->onPlace(level, x, y, z);
			if (!player->abilities.instabuild) --instance->count;
			return true;
		}
		return false;
	}
};

#endif
