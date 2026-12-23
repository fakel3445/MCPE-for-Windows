#ifndef NET_MINECRAFT_WORLD_ITEM__FishingRodItem_H__
#define NET_MINECRAFT_WORLD_ITEM__FishingRodItem_H__

//package net.minecraft.world.item;

#include "Item.h"
#include "ItemInstance.h"
#include "../entity/player/Player.h"
#include "../entity/player/Inventory.h"
#include "../entity/projectile/FishingHook.h"
#include "../level/Level.h"

// Right click: cast the bobber. Right click again: reel it in
// (if a fish was biting, it flies to the player).
class FishingRodItem: public Item {
	typedef Item super;
public:
	FishingRodItem(int id)
	:	super(id)
	{
		setMaxDamage(64);
		maxStackSize = 1;
		handEquipped();
	}

	bool isMirroredArt() const {
		return true;
	}

	ItemInstance* use(ItemInstance* instance, Level* level, Player* player) {
		FishingHook* hook = NULL;
		if (player->fishingHookId) {
			Entity* e = level->getEntity(player->fishingHookId);
			if (e && !e->removed && e->getEntityTypeId() == EntityTypes::IdFishingHook)
				hook = (FishingHook*) e;
			else
				player->fishingHookId = 0;
		}

		if (hook != NULL) {
			if (!level->isClientSide) {
				int dmg = hook->retrieve();
				if (!player->abilities.instabuild && dmg > 0) instance->hurt(dmg);
			} else if (player->inventory != NULL && player->inventory->getSelected() == instance) {
				// A guest: the host reels the line in, but only with a copy of the rod,
				// so the guest wears out its own rod here (the hook is still in the world
				// at this moment and knows what would be pulled out).
				int dmg = hook->getRetrieveDamage();
				if (!player->abilities.instabuild && dmg > 0) instance->hurt(dmg);
			}
			player->fishingHookId = 0;
			player->swing();
		} else {
			level->playSound(player, "random.bow", 0.5f, 0.4f / (random.nextFloat() * 0.4f + 0.8f));
			if (!level->isClientSide) {
				FishingHook* h = new FishingHook(level, player);
				// the stack we are handed is the real inventory slot only for the local player
				h->checkHeldItem = (player->inventory != NULL && player->inventory->getSelected() == instance);
				level->addEntity(h);
				player->fishingHookId = h->entityId;
			}
			player->swing();
		}
		return instance;
	}
};

#endif /*NET_MINECRAFT_WORLD_ITEM__FishingRodItem_H__*/
