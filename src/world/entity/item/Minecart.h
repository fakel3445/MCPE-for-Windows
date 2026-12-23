#ifndef NET_MINECRAFT_WORLD_ENTITY_ITEM__Minecart_H__
#define NET_MINECRAFT_WORLD_ENTITY_ITEM__Minecart_H__

#include "../Entity.h"
#include "../SynchedEntityData.h"

class Level;
class CompoundTag;
class Player;
class Mob;

class Minecart: public Entity
{
	typedef Entity super;
public:
	static const int RIDEABLE = 0;
	static const int CHEST = 1;
	static const int FURNACE = 2;

	Minecart(Level* level);
	Minecart(Level* level, float x, float y, float z, int type);

	void init();

	bool isPickable();
	bool isPushable();
	void tick();
	bool interact(Player* player);
	void playerTouch(Player* player);
	bool hurt(Entity* source, int damage);
	void lerpTo(float x, float y, float z, float yRot, float xRot, int steps);
	void remove();

	int getEntityTypeId() const;
	int getAuxData();
	float getShadowHeightOffs();

	void dropAsItems();
	void dismount();

	// the rider is sent to the guests with the entity data, so that a guest can sit in the cart too
	SynchedEntityData* getEntityData();
	const SynchedEntityData* getEntityData() const;
	int getRiderId();
	void positionRider(Mob* rider);

	int type;
	int fuel;
	int riderId;
	int damage;
	int hurtTime;
	float pushX, pushZ;

protected:
	void addAdditonalSaveData(CompoundTag* tag);
	void readAdditionalSaveData(CompoundTag* tag);

private:
	void moveAlongTrack(int xt, int yt, int zt, int tileId, int data);
	void comeOffTrack(float maxSpeed);
	float railHeight(int xt, int yt, int zt, float px, float pz, int data);
	Mob* getRider();
	void sendPos();

	static const int DATA_RIDER = 16;
	SynchedEntityData entityData;
	int dataTimer;

	float sentX, sentY, sentZ, sentYRot;
};

#endif
