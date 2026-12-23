#ifndef NET_MINECRAFT_WORLD_ITEM__SaddleItem_H__
#define NET_MINECRAFT_WORLD_ITEM__SaddleItem_H__

//package net.minecraft.world.item;

#include "Item.h"
#include "ItemInstance.h"
#include "../entity/EntityTypes.h"
#include "../entity/animal/Pig.h"

// Use on a pig to saddle it; then right click the pig to ride it.
class SaddleItem: public Item {
	typedef Item super;
public:
	SaddleItem(int id)
	:	super(id)
	{
		maxStackSize = 1;
	}

	void interactEnemy(ItemInstance* itemInstance, Mob* mob) {
		if (mob != NULL && mob->getEntityTypeId() == MobTypes::Pig) {
			Pig* pig = (Pig*) mob;
			if (!pig->hasSaddle() && !pig->isBaby()) {
				pig->setSaddle(true);
				itemInstance->count--;
			}
		}
	}
};

#endif /*NET_MINECRAFT_WORLD_ITEM__SaddleItem_H__*/
