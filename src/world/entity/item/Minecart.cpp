#include "Minecart.h"
#include "../Mob.h"
#include "../player/Player.h"
#include "../../level/Level.h"
#include "../../level/tile/Tile.h"
#include "../../level/tile/RailTile.h"
#include "../../item/Item.h"
#include "../../item/ItemInstance.h"
#include "../../../util/Mth.h"
#include "../../../nbt/CompoundTag.h"
#include "../../../network/packet/MoveEntityPacket.h"
#include "../../../network/RakNetInstance.h"
#include <cmath>

static const int EXITS[10][2][3] = {
	{ { 0, 0, -1 }, { 0, 0, 1 } },
	{ { -1, 0, 0 }, { 1, 0, 0 } },
	{ { -1, -1, 0 }, { 1, 0, 0 } },
	{ { -1, 0, 0 }, { 1, -1, 0 } },
	{ { 0, 0, -1 }, { 0, -1, 1 } },
	{ { 0, -1, -1 }, { 0, 0, 1 } },
	{ { 0, 0, 1 }, { 1, 0, 0 } },
	{ { 0, 0, 1 }, { -1, 0, 0 } },
	{ { 0, 0, -1 }, { -1, 0, 0 } },
	{ { 0, 0, -1 }, { 1, 0, 0 } }
};

Minecart::Minecart(Level* level)
:	super(level), type(0), fuel(0), riderId(0), damage(0), hurtTime(0), pushX(0), pushZ(0)
{
	init();
}

Minecart::Minecart(Level* level, float x, float y, float z, int type)
:	super(level), type(type), fuel(0), riderId(0), damage(0), hurtTime(0), pushX(0), pushZ(0)
{
	init();
	setPos(x, y + heightOffset, z);
	xo = xOld = x;
	yo = yOld = y + heightOffset;
	zo = zOld = z;
	sentX = x; sentY = y; sentZ = z;
}

void Minecart::init() {
	entityRendererId = ER_MINECART_RENDERER;
	blocksBuilding = true;
	setSize(0.98f, 0.7f);
	heightOffset = bbHeight / 2.0f;
	makeStepSound = false;
	xd = yd = zd = 0;
	sentX = sentY = sentZ = sentYRot = 0;
	dataTimer = 0;
	entityData.define(DATA_RIDER, (SynchedEntityData::TypeInt) 0);
}

SynchedEntityData* Minecart::getEntityData() { return &entityData; }
const SynchedEntityData* Minecart::getEntityData() const { return &entityData; }
int Minecart::getRiderId() { return riderId; }

void Minecart::positionRider(Mob* r) {
	r->setPos(x, y - heightOffset + 0.2f + r->heightOffset, z);
}

bool Minecart::isPickable() { return !removed; }
bool Minecart::isPushable() { return false; }
float Minecart::getShadowHeightOffs() { return 0; }
int Minecart::getEntityTypeId() const { return EntityTypes::IdMinecart; }
int Minecart::getAuxData() { return type; }

Mob* Minecart::getRider() {
	if (riderId == 0) return NULL;
	Entity* e = level->getEntity(riderId);
	if (e == NULL || e->removed || !e->isMob()) { riderId = 0; return NULL; }
	return (Mob*) e;
}

void Minecart::dismount() {
	Mob* r = getRider();
	if (r) {
		r->setRiding(false);
		r->setPos(x, y + 0.9f + r->heightOffset - 0.0f, z);
	}
	riderId = 0;
}

void Minecart::remove() {
	if (riderId != 0) dismount();
	super::remove();
}

void Minecart::lerpTo(float nx, float ny, float nz, float yRot, float xRot, int steps) {
	setPos(nx, ny + heightOffset, nz);
	setRot(yRot, xRot);
}

bool Minecart::interact(Player* player) {
	if (level->isClientSide) return true; // only the host decides
	if (type == FURNACE) {
		ItemInstance* item = player->getSelectedItem();
		if (item != NULL && item->id == Item::coal->id) {
			if (!player->abilities.instabuild) --item->count;
			fuel += 3600;
			pushX = x - player->x;
			pushZ = z - player->z;
			return true;
		}
		return true;
	}
	if (type == CHEST) return true;
	// rideable
	Mob* r = getRider();
	if (r != NULL && r != player) return true;
	if (r == player) { dismount(); return true; }
	riderId = player->entityId;
	player->setRiding(true);
	return true;
}

void Minecart::playerTouch(Player* player) {
	if (level->isClientSide || removed) return;
	if (player->entityId == riderId) return;
	float dx = x - player->x, dz = z - player->z;
	float d = std::sqrt(dx * dx + dz * dz);
	if (d < 0.001f) return;
	xd += dx / d * 0.02f;
	zd += dz / d * 0.02f;
}

void Minecart::dropAsItems() {
	spawnAtLocation(Item::minecart->id, 1);
	if (type == CHEST) spawnAtLocation(Tile::chest->id, 1);
	if (type == FURNACE) spawnAtLocation(Tile::furnace->id, 1);
}

bool Minecart::hurt(Entity* source, int dmg) {
	if (level->isClientSide || removed) return true;
	hurtTime = 10;
	markHurt();
	damage += dmg * 10;
	bool creative = (source != NULL && source->isPlayer() && ((Player*) source)->abilities.instabuild);
	if (creative || damage > 40) {
		Mob* r = getRider();
		if (r != NULL && source == r) { damage = 0; return true; } // cannot smash it from the inside
		if (!creative) dropAsItems();
		remove();
	}
	return true;
}

float Minecart::railHeight(int xt, int yt, int zt, float px, float pz, int data) {
	float fx = px - xt, fz = pz - zt;
	if (fx < 0) fx = 0; if (fx > 1) fx = 1;
	if (fz < 0) fz = 0; if (fz > 1) fz = 1;
	switch (data) {
		case 2: return yt + fx;
		case 3: return yt + 1 - fx;
		case 4: return yt + 1 - fz;
		case 5: return yt + fz;
	}
	return (float) yt;
}

void Minecart::sendPos() {
	if (level->raknetInstance == NULL) return;
	if (std::abs(x - sentX) > .05f || std::abs(y - sentY) > .05f || std::abs(z - sentZ) > .05f || std::abs(yRot - sentYRot) > 1) {
		MoveEntityPacket_PosRot packet(this);
		level->raknetInstance->send(packet);
		sentX = x; sentY = y; sentZ = z; sentYRot = yRot;
	}
}

void Minecart::comeOffTrack(float maxSpeed) {
	if (xd < -maxSpeed) xd = -maxSpeed;
	if (xd > maxSpeed) xd = maxSpeed;
	if (zd < -maxSpeed) zd = -maxSpeed;
	if (zd > maxSpeed) zd = maxSpeed;
	if (onGround) { xd *= 0.5f; yd *= 0.5f; zd *= 0.5f; }
	move(xd, yd, zd);
	if (!onGround) { xd *= 0.95f; yd *= 0.95f; zd *= 0.95f; }
}

void Minecart::moveAlongTrack(int xt, int yt, int zt, int tileId, int data) {
	const float maxSpeed = 0.4f;
	const float slideSpeed = 1 / 128.0f;
	fallDistance = 0;
	bool railPowered = (data & 8) != 0;
	data &= 7;
	if (data > 9) data = 0;

	float oldRailY = railHeight(xt, yt, zt, x, z, data);
	float baseY = (float) yt;
	if (data >= 2 && data <= 5) baseY = yt + 1.0f;

	if (data == 2) xd -= slideSpeed;
	if (data == 3) xd += slideSpeed;
	if (data == 4) zd += slideSpeed;
	if (data == 5) zd -= slideSpeed;

	const int (*ex)[3] = EXITS[data];
	float xD = (float)(ex[1][0] - ex[0][0]);
	float zD = (float)(ex[1][2] - ex[0][2]);
	float dd = std::sqrt(xD * xD + zD * zD);
	float flip = xd * xD + zd * zD;
	if (flip < 0) { xD = -xD; zD = -zD; }
	float pw = std::sqrt(xd * xd + zd * zd);
	xd = pw * xD / dd;
	zd = pw * zD / dd;

	// golden rail: boosts when powered, brakes when not
	if (tileId == 27 && !railPowered) {
		float speed = std::sqrt(xd * xd + zd * zd);
		if (speed < 0.03f) { xd = yd = zd = 0; }
		else { xd *= 0.5f; zd *= 0.5f; }
	} else if (tileId == 27) {
		float speed = std::sqrt(xd * xd + zd * zd);
		if (speed > 0.01f) {
			xd += xd / speed * 0.06f;
			zd += zd / speed * 0.06f;
		} else if (data == 1) {
			if (level->isSolidBlockingTile(xt - 1, yt, zt)) xd = 0.02f;
			else if (level->isSolidBlockingTile(xt + 1, yt, zt)) xd = -0.02f;
		} else if (data == 0) {
			if (level->isSolidBlockingTile(xt, yt, zt - 1)) zd = 0.02f;
			else if (level->isSolidBlockingTile(xt, yt, zt + 1)) zd = -0.02f;
		}
	}

	// snap onto the track line
	float xx0 = xt + 0.5f + ex[0][0] * 0.5f;
	float zz0 = zt + 0.5f + ex[0][2] * 0.5f;
	float xx1 = xt + 0.5f + ex[1][0] * 0.5f;
	float zz1 = zt + 0.5f + ex[1][2] * 0.5f;
	xD = xx1 - xx0;
	zD = zz1 - zz0;
	float nx = x, nz = z, progress;
	if (xD == 0) { nx = xt + 0.5f; progress = z - zt; }
	else if (zD == 0) { nz = zt + 0.5f; progress = x - xt; }
	else {
		float ax = x - xx0, az = z - zz0;
		progress = (ax * xD + az * zD) * 2;
	}
	nx = xx0 + xD * progress;
	nz = zz0 + zD * progress;
	if (xD == 0) nx = xt + 0.5f;
	if (zD == 0) nz = zt + 0.5f;
	setPos(nx, baseY + 0.125f + heightOffset, nz);

	Mob* rider = getRider();
	float xdd = xd, zdd = zd;
	if (rider) { xdd *= 0.75f; zdd *= 0.75f; }
	if (xdd < -maxSpeed) xdd = -maxSpeed;
	if (xdd > maxSpeed) xdd = maxSpeed;
	if (zdd < -maxSpeed) zdd = -maxSpeed;
	if (zdd > maxSpeed) zdd = maxSpeed;
	move(xdd, 0, zdd);

	// which block are we over now?
	int xn = Mth::floor(x), zn = Mth::floor(z);
	int yn = yt;
	int ndata = data;
	bool onRail = true;
	if (xn != xt || zn != zt) {
		onRail = false;
		int cand[3] = { yt, yt - 1, yt + 1 };
		for (int i = 0; i < 3; ++i) {
			if (RailTile::isRail(level, xn, cand[i], zn)) {
				yn = cand[i];
				ndata = level->getData(xn, yn, zn) & 7;
				onRail = true;
				break;
			}
		}
	}
	if (onRail) {
		float ry = railHeight(xn, yn, zn, x, z, ndata);
		setPos(x, ry + 0.125f + heightOffset, z);

		// slopes: faster down, slower up
		float slope = (oldRailY - ry) * 0.05f;
		float p2 = std::sqrt(xd * xd + zd * zd);
		if (p2 > 0 && std::abs(slope) < 0.5f) {
			xd = xd / p2 * (p2 + slope);
			zd = zd / p2 * (p2 + slope);
			if (p2 + slope < 0) { xd = 0; zd = 0; }
		}
	}

	if (rider) { xd *= 0.997f; yd = 0; zd *= 0.997f; }
	else {
		if (type == FURNACE) { xd *= 0.8f; yd = 0; zd *= 0.8f; }
		else { xd *= 0.96f; yd = 0; zd *= 0.96f; }
	}

	// turn the momentum when we step onto the next block
	if (onRail && (xn != xt || zn != zt)) {
		float p3 = std::sqrt(xd * xd + zd * zd);
		(void) p3;
	}

	if (type == FURNACE) {
		float dist = pushX * pushX + pushZ * pushZ;
		if (dist > 0.0001f && xd * xd + zd * zd > 0.001f) {
			dist = std::sqrt(dist);
			pushX /= dist; pushZ /= dist;
			if (pushX * xd + pushZ * zd < 0) { pushX = 0; pushZ = 0; }
			else { pushX = xd; pushZ = zd; }
		}
	}
}

void Minecart::tick() {
	if (hurtTime > 0) hurtTime--;
	if (damage > 0) damage--;
	if (level->isClientSide) {
		xo = x; yo = y; zo = z;
		riderId = entityData.getInt(DATA_RIDER); // who sits in it, as the host says
		return;
	}
	entityData.set(DATA_RIDER, (SynchedEntityData::TypeInt) riderId);
	// now and then again, for guests that joined later
	if (++dataTimer >= 100) { dataTimer = 0; entityData.markDirty(DATA_RIDER); }

	xo = x; yo = y; zo = z;

	yd -= 0.04f;
	int xt = Mth::floor(x);
	int yt = Mth::floor(y - heightOffset + 0.0625f);
	int zt = Mth::floor(z);
	if (RailTile::isRail(level, xt, yt - 1, zt)) yt--;

	if (type == FURNACE) {
		if (fuel > 0) {
			fuel--;
			if (pushX == 0 && pushZ == 0) { pushX = xd; pushZ = zd; }
			if (pushX == 0 && pushZ == 0) pushX = 0.0001f;
		} else { pushX = pushZ = 0; }
	}

	int t = level->getTile(xt, yt, zt);
	if (RailTile::isRail(t)) {
		moveAlongTrack(xt, yt, zt, t, level->getData(xt, yt, zt));
		if (type == FURNACE && fuel > 0 && (pushX != 0 || pushZ != 0)) {
			float sp = std::sqrt(xd * xd + zd * zd);
			float pl = std::sqrt(pushX * pushX + pushZ * pushZ);
			if (pl > 0) {
				if (sp < 0.2f) { xd += pushX / pl * 0.04f; zd += pushZ / pl * 0.04f; }
			}
		}
	} else {
		comeOffTrack(0.4f);
	}

	// face the direction of movement
	if (xd * xd + zd * zd > 0.0004f) {
		float target = std::atan2(zd, xd) * 180.0f / Mth::PI;
		yRotO = yRot;
		yRot = target;
	}
	xRot = 0;

	Mob* rider = getRider();
	if (rider != NULL) {
		if (rider->getRiderSneak()) {
			dismount();
		} else {
			rider->setRiding(true);
			rider->fallDistance = 0;
			rider->xd = rider->zd = rider->yd = 0;
			positionRider(rider);
		}
	}

	// the furnace cart smokes while it burns
	if (type == FURNACE && fuel > 0 && (tickCount & 3) == 0) {
		level->addParticle(PARTICLETYPE(largesmoke), x, y + 0.8f, z, 0, 0, 0);
	}

	sendPos();
}

void Minecart::addAdditonalSaveData(CompoundTag* tag) {
	tag->putInt("Type", type);
	tag->putInt("Fuel", fuel);
}

void Minecart::readAdditionalSaveData(CompoundTag* tag) {
	type = tag->getInt("Type");
	fuel = tag->getInt("Fuel");
}
