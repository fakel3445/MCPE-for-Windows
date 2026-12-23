#include "Pig.h"
#include "../player/Player.h"
#include "../../item/Item.h"
#include "../../level/Level.h"
#include "../../../nbt/CompoundTag.h"

Pig::Pig( Level* level ) :	super(level), riderId(0)
{
	entityRendererId = ER_PIG_RENDERER;

	textureName = "mob/pig.png";
	setSize(0.9f, 0.9f);

	entityData.define(DATA_SADDLE_ID, (SynchedEntityData::TypeChar) 0);
	entityData.define(DATA_RIDER_ID, (SynchedEntityData::TypeInt) 0);
}

int Pig::getEntityTypeId() const
{
	return MobTypes::Pig;
}

bool Pig::interact( Player* player )
{
	// without a saddle there is nothing to do here (the saddle item itself is handled by SaddleItem)
	if (!hasSaddle() || isBaby()) return false;
	if (level->isClientSide) return true; // only the host decides

	Mob* r = getRider();
	if (r != NULL && r != player) return true;
	if (r == player) { dismount(); return true; }

	riderId = player->entityId;
	player->setRiding(true);
	return true;
}

bool Pig::hasSaddle()
{
	return (entityData.getByte(DATA_SADDLE_ID) & 1) != 0;
}

void Pig::setSaddle( bool value )
{
	if (value) {
		entityData.set(DATA_SADDLE_ID, (SynchedEntityData::TypeChar) 1);
	} else {
		entityData.set(DATA_SADDLE_ID, (SynchedEntityData::TypeChar) 0);
	}
}

Mob* Pig::getRider()
{
	if (riderId == 0) return NULL;
	Entity* e = level->getEntity(riderId);
	if (e == NULL || e->removed || !e->isMob()) { riderId = 0; return NULL; }
	return (Mob*) e;
}

void Pig::dismount()
{
	Mob* r = getRider();
	if (r) {
		r->setRiding(false);
		r->setPos(x, bb.y1 + 0.1f + r->heightOffset, z);
	}
	riderId = 0;
}

int Pig::getRiderId()
{
	return riderId;
}

void Pig::positionRider( Mob* r )
{
	r->setPos(x, bb.y0 + bbHeight * 0.75f + r->heightOffset, z);
}

void Pig::remove()
{
	if (riderId != 0) dismount();
	super::remove();
}

void Pig::die( Entity* source )
{
	if (riderId != 0) dismount();
	super::die(source);
}

bool Pig::isImmobile()
{
	// a ridden pig does not wander on its own
	return super::isImmobile() || (riderId != 0 && getRider() != NULL);
}

bool Pig::isPushable()
{
	// the rider must not shove the pig around (he sits in the same spot)
	return super::isPushable() && getRider() == NULL;
}

void Pig::push( float xa, float ya, float za )
{
	// the rider's own collision with the pig must not shove it around
	if (getRider() != NULL) return;
	super::push(xa, ya, za);
}

void Pig::travel( float xa, float ya )
{
	Mob* r = level->isClientSide ? NULL : getRider(); // only the host steers
	if (r != NULL && hasSaddle()) {
		// steer with the rider
		yRotO = yRot;
		yRot = r->yRot;
		xRot = r->xRot * 0.5f;
		yBodyRot = yRot;
		xa = r->getRiderStrafe() * 0.5f;
		ya = r->getRiderForward();
		// a ridden pig is not "thinking" (see isImmobile), so keep it afloat and let the rider make it jump
		if (isInWater() || isInLava()) {
			yd += 0.032f; // what an ordinary pig gets from its random swimming jumps
		} else if (r->getRiderJump() && onGround) {
			jumpFromGround();
		}
	}
	super::travel(xa, ya);
}

void Pig::tick()
{
	super::tick();

	if (level->isClientSide) {
		// the guests only learn who sits on the pig; the host does the rest
		riderId = entityData.getInt(DATA_RIDER_ID);
		return;
	}

	if (riderId != 0) {
		Mob* r = getRider();
		if (r != NULL) {
			if (r->getRiderSneak() || !hasSaddle() || health <= 0) {
				dismount();
			} else {
				r->setRiding(true);
				r->fallDistance = 0;
				r->xd = r->yd = r->zd = 0;
				positionRider(r);
			}
		}
	}
	entityData.set(DATA_RIDER_ID, (SynchedEntityData::TypeInt) riderId);
	// now and then again, for guests that joined later
	if ((tickCount % 100) == 0) entityData.markDirty(DATA_RIDER_ID);
}

void Pig::dropDeathLoot()
{
	super::dropDeathLoot();
	if (hasSaddle()) spawnAtLocation(Item::saddle->id, 1);
}

void Pig::addAdditonalSaveData( CompoundTag* tag )
{
	super::addAdditonalSaveData(tag);
	tag->putBoolean("Saddle", hasSaddle());
}

void Pig::readAdditionalSaveData( CompoundTag* tag )
{
	super::readAdditionalSaveData(tag);
	setSaddle(tag->getBoolean("Saddle"));
}

const char* Pig::getAmbientSound()
{
	return "mob.pig";
}

std::string Pig::getHurtSound()
{
	return "mob.pig";
}

std::string Pig::getDeathSound()
{
	return "mob.pigdeath";
}

int Pig::getDeathLoot()
{
	if (isOnFire())
		return Item::porkChop_cooked->id;
	return Item::porkChop_raw->id;
}

Animal* Pig::getBreedOffspring( Animal* target )
{
	return new Pig(level);
}

int Pig::getMaxHealth()
{
	return 10;
}
