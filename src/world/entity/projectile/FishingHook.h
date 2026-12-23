#ifndef NET_MINECRAFT_WORLD_ENTITY_PROJECTILE__FishingHook_H__
#define NET_MINECRAFT_WORLD_ENTITY_PROJECTILE__FishingHook_H__

//package net.minecraft.world.entity.projectile;

#include "../Entity.h"
#include "../SynchedEntityData.h"

class Level;
class Player;
class CompoundTag;

// The bobber of a fishing rod. Flies, floats on the water, "bites" now and then
// (it dips and splashes), and when the player reels it in during a bite
// a raw fish flies towards the player.
class FishingHook: public Entity
{
	typedef Entity super;
public:
	FishingHook(Level* level);
	FishingHook(Level* level, Player* owner);

	void shoot(float xd, float yd, float zd, float pow, float uncertainty);
	void lerpMotion(float xd, float yd, float zd);

	void tick();

	// Reels the line in. Returns how much damage the rod takes. Removes the hook.
	int retrieve();
	// How much damage the rod takes if the line were reeled in right now.
	// Works on the host and on a guest (a guest reads the synced flags), so
	// the guest can wear out its own rod while the host does the real reeling.
	int getRetrieveDamage();

	Player* getOwner();
	Entity* getHookedEntity();
	bool isBiting() const { return nibble > 0; }

	bool shouldRenderAtSqrDistance(float distance);
	float getShadowHeightOffs();
	bool save(CompoundTag* entityTag);

	int getEntityTypeId() const;
	int getAuxData();

	// the bite / stuck / hooked state is sent to the guests with the entity data
	SynchedEntityData* getEntityData();
	const SynchedEntityData* getEntityData() const;

	void addAdditonalSaveData(CompoundTag* tag);
	void readAdditionalSaveData(CompoundTag* tag);

public:
	int ownerId;
	int hookedInId;
	// true when the rod must stay in the owner's selected slot (single player / host)
	bool checkHeldItem;
	static const int DATA_FLAGS = 16;
	static const int FLAG_BITING = 1;
	static const int FLAG_IN_GROUND = 2;
	static const int FLAG_HOOKED = 4;
private:
	void _init();
	void _syncState();
	void _onBite();

	SynchedEntityData entityData;

	int xTile, yTile, zTile;
	int lastTile;
	bool inGround;
	int life;
	int flightTime;
	int nibble;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_PROJECTILE__FishingHook_H__*/
