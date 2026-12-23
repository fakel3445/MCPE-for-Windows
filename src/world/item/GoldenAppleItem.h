#ifndef NET_MINECRAFT_WORLD_ITEM__GoldenAppleItem_H__
#define NET_MINECRAFT_WORLD_ITEM__GoldenAppleItem_H__

//package net.minecraft.world.item;

#include "FoodItem.h"

// Golden apple: restores all hearts at once and gives 2 extra (golden) hearts for 2 minutes.
// Unlike other food it can be eaten at full health, because of the extra hearts.
class GoldenAppleItem: public FoodItem
{
	typedef FoodItem super;
public:
	static const int EXTRA_HEALTH = 4;           // 2 hearts
	static const int EXTRA_HEALTH_TICKS = 2400;  // 2 minutes

	GoldenAppleItem(int id)
	:	super(id, Player::MAX_HEALTH, false)
	{
	}

	ItemInstance useTimeDepleted(ItemInstance* instance, Level* level, Player* player) {
		instance->count--;
		player->heal(Player::MAX_HEALTH);
		player->setAbsorption(EXTRA_HEALTH, EXTRA_HEALTH_TICKS);
		level->playSound(player, "random.burp", 0.5f, level->random.nextFloat() * 0.1f + 0.9f);
		return *instance;
	}

	ItemInstance* use(ItemInstance* instance, Level* level, Player* player) {
		if (!player->abilities.invulnerable) {
			player->startUsingItem(*instance, getUseDuration(instance));
		}
		return instance;
	}
};

#endif /*NET_MINECRAFT_WORLD_ITEM__GoldenAppleItem_H__*/
