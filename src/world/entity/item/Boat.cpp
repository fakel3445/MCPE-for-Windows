#include "Boat.h"
#include "../Mob.h"
#include "../player/Player.h"
#include "../../level/Level.h"
#include "../../level/material/Material.h"
#include "../../level/tile/Tile.h"
#include "../../item/Item.h"
#include "../../item/ItemInstance.h"
#include "../../../util/Mth.h"
#include "../../../nbt/CompoundTag.h"
#include "../../../network/packet/MoveEntityPacket.h"
#include "../../../network/RakNetInstance.h"
#include <cmath>

Boat::Boat(Level* level)
:	super(level), riderId(0), damage(0), hurtTime(0)
{
	init();
}

Boat::Boat(Level* level, float x, float y, float z)
:	super(level), riderId(0), damage(0), hurtTime(0)
{
	init();
	setPos(x, y + heightOffset, z);
	xo = xOld = x;
	yo = yOld = y + heightOffset;
	zo = zOld = z;
	sentX = x; sentY = y + heightOffset; sentZ = z;
}

void Boat::init() {
	entityRendererId = ER_BOAT_RENDERER;
	blocksBuilding = true;
	setSize(1.5f, 0.6f);
	heightOffset = bbHeight / 2.0f;
	makeStepSound = false;
	xd = yd = zd = 0;
	sentX = sentY = sentZ = sentYRot = 0;
	entityData.define(DATA_RIDER, (SynchedEntityData::TypeInt) 0);
}

SynchedEntityData* Boat::getEntityData() { return &entityData; }
const SynchedEntityData* Boat::getEntityData() const { return &entityData; }
int Boat::getRiderId() { return riderId; }

void Boat::positionRider(Mob* r) {
	r->setPos(x, bb.y0 + 0.2f + r->heightOffset, z);
}

bool Boat::isPickable() { return !removed; }
bool Boat::isPushable() { return false; }
float Boat::getShadowHeightOffs() { return 0; }
int Boat::getEntityTypeId() const { return EntityTypes::IdBoat; }

Mob* Boat::getRider() {
	if (riderId == 0) return NULL;
	Entity* e = level->getEntity(riderId);
	if (e == NULL || e->removed || !e->isMob()) { riderId = 0; return NULL; }
	return (Mob*) e;
}

void Boat::dismount() {
	Mob* r = getRider();
	if (r) {
		r->setRiding(false);
		r->setPos(x, bb.y1 + 0.1f + r->heightOffset, z);
	}
	riderId = 0;
}

void Boat::remove() {
	if (riderId != 0) dismount();
	super::remove();
}

void Boat::dropBoat() {
	spawnAtLocation(Item::boat->id, 1);
}

void Boat::dropWreck() {
	for (int i = 0; i < 3; i++) spawnAtLocation(Tile::wood->id, 1);
	for (int i = 0; i < 2; i++) spawnAtLocation(Item::stick->id, 1);
}

bool Boat::hurt(Entity* source, int dmg) {
	if (level->isClientSide || removed) return true;
	hurtTime = 10;
	markHurt();
	damage += dmg * 10;
	bool creative = (source != NULL && source->isPlayer() && ((Player*) source)->abilities.instabuild);
	if (creative || damage > 40) {
		Mob* r = getRider();
		if (r != NULL && source == r) { damage = 0; return true; } // cannot smash it from the inside
		if (!creative) dropBoat();
		remove();
	}
	return true;
}

void Boat::lerpTo(float nx, float ny, float nz, float yr, float xr, int steps) {
	setPos(nx, ny + heightOffset, nz);
	setRot(yr, xr);
}

bool Boat::interact(Player* player) {
	if (level->isClientSide) return true; // only the host decides
	Mob* r = getRider();
	if (r != NULL && r != player) return true;
	if (r == player) { dismount(); return true; }
	riderId = player->entityId;
	player->setRiding(true);
	return true;
}

void Boat::playerTouch(Player* player) {
	if (level->isClientSide || removed) return;
	if (player->entityId == riderId) return;
	float dx = x - player->x, dz = z - player->z;
	float d = std::sqrt(dx * dx + dz * dz);
	if (d < 0.001f) return;
	xd += dx / d * 0.02f;
	zd += dz / d * 0.02f;
}

void Boat::sendPos() {
	if (level->raknetInstance == NULL) return;
	if (std::abs(x - sentX) > .05f || std::abs(y - sentY) > .05f || std::abs(z - sentZ) > .05f || std::abs(yRot - sentYRot) > 1) {
		MoveEntityPacket_PosRot packet(this);
		level->raknetInstance->send(packet);
		sentX = x; sentY = y; sentZ = z; sentYRot = yRot;
	}
}

void Boat::tick() {
	super::tick();

	if (hurtTime > 0) hurtTime--;
	if (damage > 0) damage--;

	xo = x;
	yo = y;
	zo = z;

	if (level->isClientSide) {
		riderId = entityData.getInt(DATA_RIDER); // who sits in it, as the host says
		return; // the position comes from the host
	}
	entityData.set(DATA_RIDER, (SynchedEntityData::TypeInt) riderId);
	// now and then again, for guests that joined later
	if ((tickCount % 100) == 0) entityData.markDirty(DATA_RIDER);

	// how much of the hull is in the water
	const int steps = 5;
	float waterPercentage = 0;
	for (int i = 0; i < steps; i++) {
		float y0 = bb.y0 + (bb.y1 - bb.y0) * (i + 0) / steps - 0.125f;
		float y1 = bb.y0 + (bb.y1 - bb.y0) * (i + 1) / steps - 0.125f;
		AABB slice(bb.x0, y0, bb.z0, bb.x1, y1, bb.z1);
		if (level->containsLiquid(slice, Material::water)) waterPercentage += 1.0f / steps;
	}

	float lastSpeed = std::sqrt(xd * xd + zd * zd);

	// spray when going fast
	if (lastSpeed > 0.15f) {
		float xa = std::cos(yRot * Mth::PI / 180);
		float za = std::sin(yRot * Mth::PI / 180);
		for (int i = 0; i < 1 + lastSpeed * 20; i++) {
			float side = sharedRandom.nextFloat() * 2 - 1;
			float side2 = (sharedRandom.nextInt(2) * 2 - 1) * 0.7f;
			float xx = x - xa * side * 0.8f + za * side2;
			float zz = z - za * side * 0.8f - xa * side2;
			level->addParticle("splash", xx, y - 0.125f, zz, xd, yd, zd);
		}
	}

	if (waterPercentage < 1) {
		float dd = waterPercentage * 2 - 1;
		yd += 0.04f * dd;
	} else {
		if (yd < 0) yd /= 2;
		yd += 0.007f;
	}

	Mob* rider = getRider();
	if (rider != NULL) {
		if (rider->getRiderSneak()) {
			dismount();
			rider = NULL;
		} else {
			// push the boat the way the rider looks
			float forward = rider->getRiderForward();
			float yr = rider->yRot * Mth::PI / 180;
			xd += -std::sin(yr) * forward * 0.02f;
			zd +=  std::cos(yr) * forward * 0.02f;
		}
	}

	const float max = 0.4f;
	if (xd < -max) xd = -max;
	if (xd > max) xd = max;
	if (zd < -max) zd = -max;
	if (zd > max) zd = max;

	if (onGround) {
		xd *= 0.5f;
		yd *= 0.5f;
		zd *= 0.5f;
	}
	move(xd, yd, zd);

	if (horizontalCollision && lastSpeed > 0.22f) {
		// ran into the shore at speed: the boat falls apart
		if (rider) dismount();
		dropWreck();
		remove();
		return;
	}
	xd *= 0.99f;
	yd *= 0.95f;
	zd *= 0.99f;

	xRot = 0;
	float yrd = yRot;
	float xDiff = xo - x;
	float zDiff = zo - z;
	if (xDiff * xDiff + zDiff * zDiff > 0.001f) {
		yrd = (float) (std::atan2(zDiff, xDiff) * 180 / Mth::PI);
	}
	float rotDiff = yrd - yRot;
	while (rotDiff >= 180) rotDiff -= 360;
	while (rotDiff < -180) rotDiff += 360;
	if (rotDiff > 20) rotDiff = 20;
	if (rotDiff < -20) rotDiff = -20;
	yRotO = yRot;
	yRot += rotDiff;
	setRot(yRot, xRot);

	if (rider != NULL) {
		rider->setRiding(true);
		rider->fallDistance = 0;
		rider->xd = rider->yd = rider->zd = 0;
		positionRider(rider);
	}

	sendPos();
}

void Boat::addAdditonalSaveData(CompoundTag* tag) {
}

void Boat::readAdditionalSaveData(CompoundTag* tag) {
}
