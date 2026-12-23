#ifndef NET_MINECRAFT_WORLD_ITEM__CameraItem_H__
#define NET_MINECRAFT_WORLD_ITEM__CameraItem_H__

#include "Item.h"
#include "ItemInstance.h"
#include "../level/Level.h"
#include "../Facing.h"
#include "../entity/player/Player.h"
#include "../entity/item/TripodCamera.h"

class CameraItem: public Item
{
	typedef Item super;

public:
    CameraItem(int id)
    :	super(id)
	{
    }

	// aimed at a block: stand the camera on / next to that block
	bool useOn(ItemInstance* itemInstance, Player* player, Level* level, int x, int y, int z, int face, float clickX, float clickY, float clickZ) {
		int bx = x + Facing::STEP_X[face], by = y + Facing::STEP_Y[face], bz = z + Facing::STEP_Z[face];
		// feet of the camera on the floor of the free block (the entity origin is 0.125 above them)
		level->addEntity( new TripodCamera(level, player, bx + 0.5f, by + 0.125f, bz + 0.5f) );
		if (!player->abilities.instabuild) --itemInstance->count;
		return true;
	}

	// not aimed at a block: drop it two steps in front of the player (it falls to the ground)
	ItemInstance* use(ItemInstance* itemInstance, Level* level, Player* player) {
		Vec3 eye = player->getPos(1);
		Vec3 dir = player->getViewVector(1);
		level->addEntity( new TripodCamera(level, player, eye.x + dir.x * 2.0f, eye.y + dir.y * 2.0f, eye.z + dir.z * 2.0f) );
		if (!player->abilities.instabuild) --itemInstance->count;
		return itemInstance;
	}
};

#endif /*NET_MINECRAFT_WORLD_ITEM__CameraItem_H__*/
