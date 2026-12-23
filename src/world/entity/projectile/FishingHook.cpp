#include "FishingHook.h"
#include "../Mob.h"
#include "../player/Player.h"
#include "../player/Inventory.h"
#include "../item/ItemEntity.h"
#include "../../item/Item.h"
#include "../../item/ItemInstance.h"
#include "../../level/Level.h"
#include "../../level/material/Material.h"
#include "../../level/tile/Tile.h"
#include "../../phys/HitResult.h"
#include "../../../util/Mth.h"
#include "../../../nbt/CompoundTag.h"
#include <cmath>

FishingHook::FishingHook(Level* level)
:	super(level),
	ownerId(0),
	hookedInId(0),
	checkHeldItem(false)
{
	_init();
}

FishingHook::FishingHook(Level* level, Player* owner)
:	super(level),
	ownerId(owner->entityId),
	hookedInId(0),
	checkHeldItem(false)
{
	_init();

	moveTo(owner->x, owner->y + 1.62f - owner->heightOffset, owner->z, owner->yRot, owner->xRot);

	x -= Mth::cos(yRot / 180 * Mth::PI) * 0.16f;
	y -= 0.1f;
	z -= Mth::sin(yRot / 180 * Mth::PI) * 0.16f;
	setPos(x, y, z);
	heightOffset = 0;

	const float speed = 0.4f;
	xd = -Mth::sin(yRot / 180 * Mth::PI) * Mth::cos(xRot / 180 * Mth::PI) * speed;
	zd =  Mth::cos(yRot / 180 * Mth::PI) * Mth::cos(xRot / 180 * Mth::PI) * speed;
	yd = -Mth::sin(xRot / 180 * Mth::PI) * speed;
	shoot(xd, yd, zd, 1.5f, 1);
}

void FishingHook::_init()
{
	entityRendererId = ER_FISHINGHOOK_RENDERER;
	setSize(0.25f, 0.25f);
	heightOffset = 0;

	xTile = -1;
	yTile = -1;
	zTile = -1;
	lastTile = 0;
	inGround = false;
	life = 0;
	flightTime = 0;
	nibble = 0;

	entityData.define(DATA_FLAGS, (SynchedEntityData::TypeChar) 0);
}

SynchedEntityData* FishingHook::getEntityData()
{
	return &entityData;
}

const SynchedEntityData* FishingHook::getEntityData() const
{
	return &entityData;
}

// Host: publish what the bobber is doing. Guest: take it over (the guest does not
// roll the dice itself, so only the host decides when a fish bites).
void FishingHook::_syncState()
{
	if (!level->isClientSide) {
		int f = 0;
		if (nibble > 0) f |= FLAG_BITING;
		if (inGround) f |= FLAG_IN_GROUND;
		if (hookedInId) f |= FLAG_HOOKED;
		entityData.set(DATA_FLAGS, (SynchedEntityData::TypeChar) f);
	} else {
		int f = entityData.getByte(DATA_FLAGS);
		if (f & FLAG_BITING) {
			if (nibble <= 0) _onBite();
			nibble = 10; // stays set for as long as the host says "biting"
		} else {
			nibble = 0;
		}
	}
}

// The bobber dips and splashes (done on the host and, from the synced flag, on the guests)
void FishingHook::_onBite()
{
	yd -= 0.2f;
	level->playSound(this, "random.splash", 0.25f, 1 + (sharedRandom.nextFloat() - sharedRandom.nextFloat()) * 0.4f);

	float yt = (float) Mth::floor(bb.y0);
	for (int i = 0; i < 1 + bbWidth * 20; i++) {
		float xo = (sharedRandom.nextFloat() * 2 - 1) * bbWidth;
		float zo = (sharedRandom.nextFloat() * 2 - 1) * bbWidth;
		level->addParticle("bubble", x + xo, yt + 1, z + zo, xd, yd - sharedRandom.nextFloat() * 0.2f, zd);
	}
	for (int i = 0; i < 1 + bbWidth * 20; i++) {
		float xo = (sharedRandom.nextFloat() * 2 - 1) * bbWidth;
		float zo = (sharedRandom.nextFloat() * 2 - 1) * bbWidth;
		level->addParticle("splash", x + xo, yt + 1, z + zo, xd, yd, zd);
	}
}

void FishingHook::shoot(float xd, float yd, float zd, float pow, float uncertainty)
{
	float dist = Mth::sqrt(xd * xd + yd * yd + zd * zd);
	if (dist < 0.0001f) dist = 1;

	xd /= dist;
	yd /= dist;
	zd /= dist;

	const float radius = 0.0075f * uncertainty;
	xd += sharedRandom.nextGaussian() * radius;
	yd += sharedRandom.nextGaussian() * radius;
	zd += sharedRandom.nextGaussian() * radius;

	xd *= pow;
	yd *= pow;
	zd *= pow;

	this->xd = xd;
	this->yd = yd;
	this->zd = zd;

	float sd = Mth::sqrt(xd * xd + zd * zd);
	yRotO = this->yRot = (float) (std::atan2(xd, zd) * Mth::RADDEG);
	xRotO = this->xRot = (float) (std::atan2(yd, sd) * Mth::RADDEG);
	life = 0;
}

void FishingHook::lerpMotion(float xd, float yd, float zd)
{
	this->xd = xd;
	this->yd = yd;
	this->zd = zd;
}

Player* FishingHook::getOwner()
{
	if (!ownerId) return NULL;
	Entity* e = level->getEntity(ownerId);
	if (e && e->isPlayer() && !e->removed) return (Player*) e;
	return NULL;
}

Entity* FishingHook::getHookedEntity()
{
	if (!hookedInId) return NULL;
	Entity* e = level->getEntity(hookedInId);
	if (e && !e->removed) return e;
	return NULL;
}

void FishingHook::tick()
{
	super::tick();

	const bool server = !level->isClientSide;
	_syncState();

	if (server) {
		Player* owner = getOwner();
		bool drop = (owner == NULL) || !owner->isAlive();
		if (!drop && checkHeldItem) {
			ItemInstance* sel = owner->inventory->getSelected();
			drop = (sel == NULL || Item::fishingRod == NULL || sel->id != Item::fishingRod->id);
		}
		if (!drop && owner->distanceToSqr(this) > 32.0f * 32.0f) drop = true;
		if (drop) {
			if (owner && owner->fishingHookId == entityId) owner->fishingHookId = 0;
			remove();
			return;
		}
	}

	// stuck on a creature: ride along with it
	if (hookedInId) {
		Entity* h = getHookedEntity();
		if (h) {
			x = h->x;
			y = h->bb.y0 + h->bbHeight * 0.8f;
			z = h->z;
			xd = yd = zd = 0;
			setPos(x, y, z);
			return;
		}
		hookedInId = 0;
	}

	if (inGround) {
		int tile = level->getTile(xTile, yTile, zTile);
		if (tile != lastTile) {
			inGround = false;

			xd *= sharedRandom.nextFloat() * 0.2f;
			yd *= sharedRandom.nextFloat() * 0.2f;
			zd *= sharedRandom.nextFloat() * 0.2f;
			life = 0;
			flightTime = 0;
		} else {
			if (++life == 60 * SharedConstants::TicksPerSecond) {
				Player* owner = getOwner();
				if (owner && owner->fishingHookId == entityId) owner->fishingHookId = 0;
				if (server) remove();
			}
			return;
		}
	} else {
		flightTime++;
	}

	Vec3 from(x, y, z);
	Vec3 to(x + xd, y + yd, z + zd);
	HitResult res = level->clip(from, to, false, true);

	from.set(x, y, z);
	to.set(x + xd, y + yd, z + zd);
	if (res.isHit()) {
		to.set(res.pos.x, res.pos.y, res.pos.z);
	}

	Entity* hitEntity = NULL;
	{
		EntityList& objects = level->getEntities(this, this->bb.expand(xd, yd, zd).grow(1, 1, 1));
		float nearest = 0;
		for (unsigned int i = 0; i < objects.size(); i++) {
			Entity* e = objects[i];
			if (!e->isPickable() || (e->entityId == ownerId && flightTime < 5)) continue;

			float rr = 0.3f;
			AABB ebb = e->bb.grow(rr, rr, rr);
			HitResult p = ebb.clip(from, to);
			if (p.isHit()) {
				float dd = from.distanceTo(p.pos);
				if (dd < nearest || nearest == 0) {
					hitEntity = e;
					nearest = dd;
				}
			}
		}
	}

	if (hitEntity != NULL) {
		res = HitResult(hitEntity);
	}

	if (res.isHit()) {
		if (res.type == ENTITY) {
			if (server) {
				Player* owner = getOwner();
				if (res.entity->hurt(owner, 0)) hookedInId = res.entity->entityId;
			} else {
				hookedInId = res.entity->entityId;
			}
		} else {
			xTile = res.x;
			yTile = res.y;
			zTile = res.z;
			lastTile = level->getTile(xTile, yTile, zTile);
			// settle right on the surface that was hit
			float hx = (float) (res.pos.x - x);
			float hy = (float) (res.pos.y - y);
			float hz = (float) (res.pos.z - z);
			float hd = Mth::sqrt(hx * hx + hy * hy + hz * hz);
			if (hd > 0.001f) {
				x = (float) res.pos.x - (hx / hd) * 0.05f;
				y = (float) res.pos.y - (hy / hd) * 0.05f;
				z = (float) res.pos.z - (hz / hd) * 0.05f;
				setPos(x, y, z);
			}
			xd = yd = zd = 0;
			inGround = true;
		}
	}
	if (inGround || hookedInId) return;

	move(xd, yd, zd);

	float sd = Mth::sqrt(xd * xd + zd * zd);
	yRot = (float) (std::atan2(xd, zd) * Mth::RADDEG);
	xRot = (float) (std::atan2(yd, sd) * Mth::RADDEG);

	while (xRot - xRotO < -180)
		xRotO -= 360;
	while (xRot - xRotO >= 180)
		xRotO += 360;

	while (yRot - yRotO < -180)
		yRotO -= 360;
	while (yRot - yRotO >= 180)
		yRotO += 360;

	xRot = xRotO + (xRot - xRotO) * 0.2f;
	yRot = yRotO + (yRot - yRotO) * 0.2f;

	float inertia = 0.92f;
	if (onGround || horizontalCollision) inertia = 0.5f;

	// how much of the bobber is under water
	const int steps = 5;
	float waterPercentage = 0;
	for (int i = 0; i < steps; i++) {
		float y0 = bb.y0 + (bb.y1 - bb.y0) * (i + 0) / steps;
		float y1 = bb.y0 + (bb.y1 - bb.y0) * (i + 1) / steps;
		AABB slice(bb.x0, y0, bb.z0, bb.x1, y1, bb.z1);
		if (level->containsLiquid(slice, Material::water)) waterPercentage += 1.0f / steps;
	}

	if (waterPercentage > 0 && server) {
		if (nibble > 0) {
			nibble--;
		} else if (sharedRandom.nextInt(500) == 0) {
			// a fish bites
			nibble = sharedRandom.nextInt(30) + 10;
			_onBite();
		}
	}

	if (nibble > 0) {
		yd -= sharedRandom.nextFloat() * sharedRandom.nextFloat() * sharedRandom.nextFloat() * 0.2f;
	}

	float force = waterPercentage * 2 - 1;
	yd += 0.04f * force;

	if (waterPercentage > 0) {
		inertia *= 0.9f;
		yd *= 0.8f;
	}

	xd *= inertia;
	yd *= inertia;
	zd *= inertia;

	setPos(x, y, z);
}

int FishingHook::getRetrieveDamage()
{
	bool hooked, ground, biting;
	if (level->isClientSide) {
		int f = entityData.getByte(DATA_FLAGS);
		hooked  = (f & FLAG_HOOKED) != 0;
		ground  = (f & FLAG_IN_GROUND) != 0;
		biting  = (f & FLAG_BITING) != 0;
	} else {
		hooked  = getHookedEntity() != NULL;
		ground  = inGround;
		biting  = nibble > 0;
	}
	int dmg = 0;
	if (hooked) dmg = 3;
	else if (biting && !ground) dmg = 1;
	if (ground) dmg = 2;
	return dmg;
}

int FishingHook::retrieve()
{
	Player* owner = getOwner();
	int dmg = 0;

	if (owner) {
		Entity* hooked = getHookedEntity();
		if (hooked) {
			float xa = owner->x - x;
			float ya = owner->y - y;
			float za = owner->z - z;
			float dist = Mth::sqrt(xa * xa + ya * ya + za * za);
			const float speed = 0.1f;
			hooked->xd += xa * speed;
			hooked->yd += ya * speed + Mth::sqrt(dist) * 0.08f;
			hooked->zd += za * speed;
			dmg = 3;
		} else if (nibble > 0 && !inGround) {
			ItemEntity* fish = new ItemEntity(level, x, y, z, ItemInstance(Item::fish_raw, 1));
			float xa = owner->x - x;
			float ya = owner->y - y;
			float za = owner->z - z;
			float dist = Mth::sqrt(xa * xa + ya * ya + za * za);
			const float speed = 0.1f;
			fish->xd = xa * speed;
			fish->yd = ya * speed + Mth::sqrt(dist) * 0.08f;
			fish->zd = za * speed;
			level->addEntity(fish);
			dmg = 1;
		}
	}
	if (inGround) dmg = 2;

	if (owner && owner->fishingHookId == entityId) owner->fishingHookId = 0;
	remove();
	return dmg;
}

bool FishingHook::shouldRenderAtSqrDistance(float distance)
{
	return distance < 64.0f * 64.0f;
}

float FishingHook::getShadowHeightOffs()
{
	return 0;
}

bool FishingHook::save(CompoundTag* entityTag)
{
	// a bobber never goes into the save file
	return false;
}

int FishingHook::getEntityTypeId() const
{
	return EntityTypes::IdFishingHook;
}

int FishingHook::getAuxData()
{
	return ownerId;
}

void FishingHook::addAdditonalSaveData(CompoundTag* tag)
{
}

void FishingHook::readAdditionalSaveData(CompoundTag* tag)
{
}
