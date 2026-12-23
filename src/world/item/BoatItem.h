#ifndef NET_MINECRAFT_WORLD_ITEM__BoatItem_H__
#define NET_MINECRAFT_WORLD_ITEM__BoatItem_H__

#include "Item.h"
#include "ItemInstance.h"
#include "../level/Level.h"
#include "../phys/Vec3.h"
#include "../phys/HitResult.h"
#include "../entity/player/Player.h"
#include "../entity/item/Boat.h"
#include "../../util/Mth.h"

// Right click at water (or the ground) within five blocks to put the boat down there.
class BoatItem: public Item
{
	typedef Item super;
public:
	BoatItem(int id)
	:	super(id)
	{
		maxStackSize = 1;
	}

	ItemInstance* use(ItemInstance* instance, Level* level, Player* player) {
		const float PI = Mth::PI;
		float xRot = player->xRotO + (player->xRot - player->xRotO);
		float yRot = player->yRotO + (player->yRot - player->yRotO);
		float px = player->x;
		float py = player->y + 1.62f - player->heightOffset;
		float pz = player->z;

		Vec3 from(px, py, pz);
		float yCos = Mth::cos(-yRot * PI / 180 - PI);
		float ySin = Mth::sin(-yRot * PI / 180 - PI);
		float xCos = -Mth::cos(-xRot * PI / 180);
		float xSin = Mth::sin(-xRot * PI / 180);
		float xa = ySin * xCos;
		float ya = xSin;
		float za = yCos * xCos;
		const float range = 5;
		Vec3 to(px + xa * range, py + ya * range, pz + za * range);

		HitResult hr = level->clip(from, to, true, false);
		if (!hr.isHit() || hr.type != TILE) return instance;

		if (!level->isClientSide) {
			level->addEntity(new Boat(level, hr.x + 0.5f, hr.y + 1.0f, hr.z + 0.5f));
		}
		if (!player->abilities.instabuild) instance->count--;
		return instance;
	}
};

#endif
