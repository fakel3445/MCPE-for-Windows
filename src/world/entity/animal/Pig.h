#ifndef NET_MINECRAFT_WORLD_ENTITY_ANIMAL__Pig_H__
#define NET_MINECRAFT_WORLD_ENTITY_ANIMAL__Pig_H__

//package net.minecraft.world.entity.animal;

#include "Animal.h"

class Player;
class CompoundTag;

class Pig: public Animal
{
	typedef Animal super;
    static const int DATA_SADDLE_ID = 16;
    static const int DATA_RIDER_ID = 17; // entity id of the rider, for the guests

public:
    Pig(Level* level);

	int getEntityTypeId() const;

    bool interact(Player* player);

	int getMaxHealth();

    bool hasSaddle();
    void setSaddle(bool value);

	// Riding (only decided by the host, like the minecart)
	Mob* getRider();
	void dismount();
	int getRiderId();
	void positionRider(Mob* rider);
	void tick();
	void remove();
	void die(Entity* source);
	void travel(float xa, float ya);
	bool isImmobile();
	bool isPushable();
	using Entity::push;
	void push(float xa, float ya, float za);

	void addAdditonalSaveData(CompoundTag* tag);
	void readAdditionalSaveData(CompoundTag* tag);

public:
	int riderId;

protected:
	void dropDeathLoot();
    const char* getAmbientSound();
    std::string getHurtSound();
    std::string getDeathSound();

	int getDeathLoot();

    //@Override
    Animal* getBreedOffspring(Animal* target);
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_ANIMAL__Pig_H__*/
