#ifndef NET_MINECRAFT_WORLD_ENTITY_ITEM__Boat_H__
#define NET_MINECRAFT_WORLD_ENTITY_ITEM__Boat_H__

#include "../Entity.h"
#include "../SynchedEntityData.h"

class Level;
class CompoundTag;
class Player;
class Mob;

// A wooden boat: floats on water, is steered by the rider (move forward / back, turn with the view).
// Right click to get in or out (or sneak to get out), hit it to break it.
class Boat: public Entity
{
	typedef Entity super;
public:
	Boat(Level* level);
	Boat(Level* level, float x, float y, float z);

	bool isPickable();
	bool isPushable();
	void tick();
	bool interact(Player* player);
	void playerTouch(Player* player);
	bool hurt(Entity* source, int damage);
	void lerpTo(float x, float y, float z, float yRot, float xRot, int steps);
	void remove();

	int getEntityTypeId() const;
	float getShadowHeightOffs();

	void dismount();
	Mob* getRider();

	// the rider is sent to the guests with the entity data, so that a guest can sit in the boat too
	SynchedEntityData* getEntityData();
	const SynchedEntityData* getEntityData() const;
	int getRiderId();
	void positionRider(Mob* rider);

	int riderId;
	int damage;
	int hurtTime;

protected:
	void addAdditonalSaveData(CompoundTag* tag);
	void readAdditionalSaveData(CompoundTag* tag);

private:
	void init();
	void sendPos();
	void dropBoat();
	void dropWreck();

	static const int DATA_RIDER = 16;
	SynchedEntityData entityData;

	float sentX, sentY, sentZ, sentYRot;
};

#endif
