#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__RedstoneTiles_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__RedstoneTiles_H__

// Redstone: dust, torch, lever, button, pressure plates, repeater.
// Signal direction convention (from Level::getSignal): the block that provides power is at
// target + vec(dir): dir 0 = below, 1 = above, 2 = z-1, 3 = z+1, 4 = x-1, 5 = x+1.

#include "../../../util/Random.h"
#include "../material/Material.h"
#include "../Level.h"
#include "../../entity/Entity.h"
#include "../../entity/player/Player.h"
#include "../../phys/AABB.h"
#include "../../item/ItemInstance.h"
#include "../../item/Item.h"
#include "Tile.h"
#include "TorchTile.h"

static inline bool rsSolid(LevelSource* l, int x, int y, int z) {
	return l->isSolidBlockingTile(x, y, z);
}

// ------------------------------------------------------------------------------------------
class RedStoneDustTile: public Tile
{
	typedef Tile super;
public:
	static bool wiresProvidePower;

	RedStoneDustTile(int id, int tex)
	:	super(id, tex, Material::decoration)
	{
		setShape(0, 0, 0, 1, 1 / 16.0f, 1);
	}

	AABB* getAABB(Level* level, int x, int y, int z) { return NULL; }
	bool blocksLight() { return false; }
	bool isSolidRender() { return false; }
	bool isCubeShaped() { return false; }
	int getRenderShape() { return Tile::SHAPE_RED_DUST; }
	int getRenderLayer() { return Tile::RENDERLAYER_ALPHATEST; }
	bool isSignalSource() { return true; }
	int getResource(int data, Random* random) { return Item::redStone->id; }
	int getResourceCount(Random* random) { return 1; }

	bool mayPlace(Level* level, int x, int y, int z, unsigned char face) {
		return level->isSolidBlockingTile(x, y - 1, z);
	}
	bool mayPlace(Level* level, int x, int y, int z) {
		return level->isSolidBlockingTile(x, y - 1, z);
	}

	// 0 = none, 1 = same level, 2 = climbs up the neighbour, 3 = goes down
	int connection(LevelSource* l, int x, int y, int z, int i) {
		static const int DX[4] = { -1, 1, 0, 0 };
		static const int DZ[4] = { 0, 0, -1, 1 };
		int nx = x + DX[i], nz = z + DZ[i];
		int t = l->getTile(nx, y, nz);
		if (t == id) return 1;
		if (t > 0 && t != id && Tile::tiles[t]->material != NULL) {
			if (isSource(t)) return 1;
		}
		bool upFree = !rsSolid(l, x, y + 1, z);
		bool sideSolid = rsSolid(l, nx, y, nz);
		if (sideSolid && upFree && l->getTile(nx, y + 1, nz) == id) return 2;
		if (!sideSolid && l->getTile(nx, y - 1, nz) == id) return 3;
		return 0;
	}

	static bool isSource(int t) {
		// the dust has to look at its neighbours even while its own isSignalSource() is off
		return t == Tile::notGate_on->id || t == Tile::notGate_off->id || t == Tile::lever->id || t == Tile::button->id ||
		       t == Tile::pressurePlate_stone->id || t == Tile::pressurePlate_wood->id ||
		       t == Tile::diode_on->id || t == Tile::diode_off->id || t == Tile::detectorRail->id;
	}

	bool getSignal(LevelSource* level, int x, int y, int z, int dir) {
		if (!wiresProvidePower) return false;
		if (level->getData(x, y, z) == 0) return false;
		if (dir == 1) return true;
		if (dir == 0) return false;
		bool w = connection(level, x, y, z, 0) != 0;
		bool e = connection(level, x, y, z, 1) != 0;
		bool n = connection(level, x, y, z, 2) != 0;
		bool s = connection(level, x, y, z, 3) != 0;
		if (!w && !e && !n && !s) return true;
		bool xc = w || e, zc = n || s;
		if (dir <= 3) return zc && !xc;
		return xc && !zc;
	}
	bool getDirectSignal(Level* level, int x, int y, int z, int dir) {
		return getSignal(level, x, y, z, dir);
	}

	int strengthAt(Level* level, int x, int y, int z) {
		if (level->getTile(x, y, z) != id) return 0;
		return level->getData(x, y, z);
	}

	void notifyAround(Level* level, int x, int y, int z) {
		level->updateNeighborsAt(x, y, z, id);
		level->updateNeighborsAt(x - 1, y, z, id);
		level->updateNeighborsAt(x + 1, y, z, id);
		level->updateNeighborsAt(x, y, z - 1, id);
		level->updateNeighborsAt(x, y, z + 1, id);
		level->updateNeighborsAt(x, y - 1, z, id);
		level->updateNeighborsAt(x, y + 1, z, id);
	}

	void recalc(Level* level, int x, int y, int z) {
		int old = level->getData(x, y, z);
		bool prev = wiresProvidePower;
		wiresProvidePower = false;
		bool powered = level->hasNeighborSignal(x, y, z);
		wiresProvidePower = prev;
		int strength = 0;
		if (powered) strength = 15;
		else {
			static const int DX[4] = { -1, 1, 0, 0 };
			static const int DZ[4] = { 0, 0, -1, 1 };
			for (int i = 0; i < 4; ++i) {
				int nx = x + DX[i], nz = z + DZ[i];
				int c = connection(level, x, y, z, i);
				int v = 0;
				if (c == 1) v = strengthAt(level, nx, y, nz);
				else if (c == 2) v = strengthAt(level, nx, y + 1, nz);
				else if (c == 3) v = strengthAt(level, nx, y - 1, nz);
				if (v > strength + 1) strength = v - 1;
			}
		}
		if (old != strength) {
			level->setData(x, y, z, strength);
			notifyAround(level, x, y, z);
		}
	}

	void onPlace(Level* level, int x, int y, int z) {
		super::onPlace(level, x, y, z);
		if (level->isClientSide) return;
		recalc(level, x, y, z);
		notifyAround(level, x, y, z);
	}

	void onRemove(Level* level, int x, int y, int z) {
		super::onRemove(level, x, y, z);
		if (level->isClientSide) return;
		notifyAround(level, x, y, z);
	}

	void neighborChanged(Level* level, int x, int y, int z, int type) {
		if (level->isClientSide) return;
		if (!level->isSolidBlockingTile(x, y - 1, z)) {
			spawnResources(level, x, y, z, level->getData(x, y, z));
			level->setTile(x, y, z, 0);
			return;
		}
		recalc(level, x, y, z);
		super::neighborChanged(level, x, y, z, type);
	}
};

// ------------------------------------------------------------------------------------------
class RedStoneTorchTile: public TorchTile
{
	typedef TorchTile super;
public:
	bool on;
	RedStoneTorchTile(int id, int tex, bool on)
	:	super(id, tex), on(on)
	{
	}

	bool isSignalSource() { return true; }

	int getResource(int data, Random* random) { return Tile::notGate_on->id; }
	int getResourceCount(Random* random) { return 1; }

	bool signalFrom(int d, int dir) {
		if (!on) return false;
		if (d == 5 && dir == 1) return false;
		if (d == 3 && dir == 3) return false;
		if (d == 4 && dir == 2) return false;
		if (d == 1 && dir == 5) return false;
		if (d == 2 && dir == 4) return false;
		return true;
	}
	bool getSignal(LevelSource* level, int x, int y, int z, int dir) {
		return signalFrom(level->getData(x, y, z), dir);
	}
	bool getDirectSignal(Level* level, int x, int y, int z, int dir) {
		if (dir == 0) return signalFrom(level->getData(x, y, z), dir);
		return false;
	}

	void notifyAround(Level* level, int x, int y, int z) {
		level->updateNeighborsAt(x, y - 1, z, id);
		level->updateNeighborsAt(x, y + 1, z, id);
		level->updateNeighborsAt(x - 1, y, z, id);
		level->updateNeighborsAt(x + 1, y, z, id);
		level->updateNeighborsAt(x, y, z - 1, id);
		level->updateNeighborsAt(x, y, z + 1, id);
	}

	void onPlace(Level* level, int x, int y, int z) {
		if (level->getData(x, y, z) == 0) super::onPlace(level, x, y, z);
		if (on && !level->isClientSide) notifyAround(level, x, y, z);
	}
	void onRemove(Level* level, int x, int y, int z) {
		if (on && !level->isClientSide) notifyAround(level, x, y, z);
	}

	bool poweredFromBack(Level* level, int x, int y, int z) {
		int d = level->getData(x, y, z);
		if (d == 5) return level->getSignal(x, y - 1, z, 0);
		if (d == 3) return level->getSignal(x, y, z - 1, 2);
		if (d == 4) return level->getSignal(x, y, z + 1, 3);
		if (d == 1) return level->getSignal(x - 1, y, z, 4);
		if (d == 2) return level->getSignal(x + 1, y, z, 5);
		return false;
	}

	void neighborChanged(Level* level, int x, int y, int z, int type) {
		super::neighborChanged(level, x, y, z, type);
		if (level->isClientSide) return;
		if (level->getTile(x, y, z) == id)
			level->addToTickNextTick(x, y, z, id, 2);
	}

	void tick(Level* level, int x, int y, int z, Random* random) {
		if (level->isClientSide) return;
		if (level->getData(x, y, z) == 0) { super::tick(level, x, y, z, random); return; }
		bool p = poweredFromBack(level, x, y, z);
		int d = level->getData(x, y, z);
		if (on && p) level->setTileAndData(x, y, z, Tile::notGate_off->id, d);
		else if (!on && !p) level->setTileAndData(x, y, z, Tile::notGate_on->id, d);
	}

	void animateTick(Level* level, int xt, int yt, int zt, Random* random) {
		if (!on) return;
		int dir = level->getData(xt, yt, zt);
		float x = xt + 0.5f + (random->nextFloat() - 0.5f) * 0.2f;
		float y = yt + 0.7f + (random->nextFloat() - 0.5f) * 0.2f;
		float z = zt + 0.5f + (random->nextFloat() - 0.5f) * 0.2f;
		float h = 0.22f, r = 0.27f;
		if (dir == 1) { x -= r; y += h; }
		else if (dir == 2) { x += r; y += h; }
		else if (dir == 3) { z -= r; y += h; }
		else if (dir == 4) { z += r; y += h; }
		level->addParticle(PARTICLETYPE(reddust), x, y, z, 0, 0, 0);
	}
};

// ------------------------------------------------------------------------------------------
// shared helpers for lever and button (attached to a wall)
static inline bool rsAttachedSignal(int d, int dir) {
	// d: 1 = block at x-1, 2 = x+1, 3 = z-1, 4 = z+1, 5/6 = block below
	if (d == 6 || d == 5) return dir == 1;
	if (d == 4) return dir == 2;
	if (d == 3) return dir == 3;
	if (d == 2) return dir == 4;
	if (d == 1) return dir == 5;
	return false;
}

static inline void rsNotifyAttached(Level* level, int x, int y, int z, int d, int id) {
	level->updateNeighborsAt(x, y, z, id);
	if (d == 1) level->updateNeighborsAt(x - 1, y, z, id);
	else if (d == 2) level->updateNeighborsAt(x + 1, y, z, id);
	else if (d == 3) level->updateNeighborsAt(x, y, z - 1, id);
	else if (d == 4) level->updateNeighborsAt(x, y, z + 1, id);
	else level->updateNeighborsAt(x, y - 1, z, id);
}

class LeverTile: public Tile
{
	typedef Tile super;
public:
	LeverTile(int id, int tex)
	:	super(id, tex, Material::decoration)
	{
	}

	AABB* getAABB(Level* level, int x, int y, int z) { return NULL; }
	bool blocksLight() { return false; }
	bool isSolidRender() { return false; }
	bool isCubeShaped() { return false; }
	int getRenderShape() { return Tile::SHAPE_LEVER; }
	int getRenderLayer() { return Tile::RENDERLAYER_ALPHATEST; }
	bool isSignalSource() { return true; }
	int getResourceCount(Random* random) { return 1; }
	int getResource(int data, Random* random) { return id; }

	bool mayPlace(Level* level, int x, int y, int z, unsigned char face) { return mayPlace(level, x, y, z); }
	bool mayPlace(Level* level, int x, int y, int z) {
		return level->isSolidBlockingTile(x - 1, y, z) || level->isSolidBlockingTile(x + 1, y, z) ||
		       level->isSolidBlockingTile(x, y, z - 1) || level->isSolidBlockingTile(x, y, z + 1) ||
		       level->isSolidBlockingTile(x, y - 1, z);
	}

	int getPlacedOnFaceDataValue(Level* level, int x, int y, int z, int face, float cx, float cy, float cz, int itemValue) {
		int dir = 0;
		if (face == 1 && level->isSolidBlockingTile(x, y - 1, z)) dir = 5;
		if (face == 2 && level->isSolidBlockingTile(x, y, z + 1)) dir = 4;
		if (face == 3 && level->isSolidBlockingTile(x, y, z - 1)) dir = 3;
		if (face == 4 && level->isSolidBlockingTile(x + 1, y, z)) dir = 2;
		if (face == 5 && level->isSolidBlockingTile(x - 1, y, z)) dir = 1;
		if (dir == 0) dir = fallback(level, x, y, z);
		return dir;
	}
	int fallback(Level* level, int x, int y, int z) {
		if (level->isSolidBlockingTile(x, y - 1, z)) return 5;
		if (level->isSolidBlockingTile(x - 1, y, z)) return 1;
		if (level->isSolidBlockingTile(x + 1, y, z)) return 2;
		if (level->isSolidBlockingTile(x, y, z - 1)) return 3;
		if (level->isSolidBlockingTile(x, y, z + 1)) return 4;
		return 5;
	}

	bool attachedOk(Level* level, int x, int y, int z, int d) {
		if (d == 1) return level->isSolidBlockingTile(x - 1, y, z);
		if (d == 2) return level->isSolidBlockingTile(x + 1, y, z);
		if (d == 3) return level->isSolidBlockingTile(x, y, z - 1);
		if (d == 4) return level->isSolidBlockingTile(x, y, z + 1);
		return level->isSolidBlockingTile(x, y - 1, z);
	}

	void onPlace(Level* level, int x, int y, int z) {
		super::onPlace(level, x, y, z);
		int data = level->getData(x, y, z);
		int d = data & 7;
		if (d == 0 || d == 6 || d == 7 || !attachedOk(level, x, y, z, d))
			level->setData(x, y, z, (data & 8) | fallback(level, x, y, z));
	}

	void neighborChanged(Level* level, int x, int y, int z, int type) {
		if (level->isClientSide) return;
		int d = level->getData(x, y, z) & 7;
		if (!attachedOk(level, x, y, z, d)) {
			spawnResources(level, x, y, z, level->getData(x, y, z));
			level->setTile(x, y, z, 0);
		}
	}

	void updateShape(LevelSource* level, int x, int y, int z) {
		int d = level->getData(x, y, z) & 7;
		float r = 0.1875f;
		if (d == 1) setShape(0, 0.2f, 0.5f - r, r * 2, 0.8f, 0.5f + r);
		else if (d == 2) setShape(1 - r * 2, 0.2f, 0.5f - r, 1, 0.8f, 0.5f + r);
		else if (d == 3) setShape(0.5f - r, 0.2f, 0, 0.5f + r, 0.8f, r * 2);
		else if (d == 4) setShape(0.5f - r, 0.2f, 1 - r * 2, 0.5f + r, 0.8f, 1);
		else setShape(0.25f, 0, 0.25f, 0.75f, 0.6f, 0.75f);
	}

	bool use(Level* level, int x, int y, int z, Player* player) {
		if (level->isClientSide) return true;
		int data = level->getData(x, y, z);
		int d = data & 7;
		level->setData(x, y, z, data ^ 8);
		level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "random.click", 0.3f, (data & 8) ? 0.5f : 0.6f);
		rsNotifyAttached(level, x, y, z, d, id);
		return true;
	}

	void onRemove(Level* level, int x, int y, int z) {
		if (level->isClientSide) return;
		if (level->getData(x, y, z) & 8) rsNotifyAttached(level, x, y, z, level->getData(x, y, z) & 7, id);
	}

	bool getSignal(LevelSource* level, int x, int y, int z, int dir) {
		return (level->getData(x, y, z) & 8) != 0;
	}
	bool getDirectSignal(Level* level, int x, int y, int z, int dir) {
		int data = level->getData(x, y, z);
		if (!(data & 8)) return false;
		return rsAttachedSignal(data & 7, dir);
	}
};

// ------------------------------------------------------------------------------------------
class ButtonTile: public Tile
{
	typedef Tile super;
public:
	ButtonTile(int id, int tex)
	:	super(id, tex, Material::decoration)
	{
		setTicking(false);
	}

	AABB* getAABB(Level* level, int x, int y, int z) { return NULL; }
	bool blocksLight() { return false; }
	bool isSolidRender() { return false; }
	bool isCubeShaped() { return false; }
	int getRenderLayer() { return Tile::RENDERLAYER_OPAQUE; }
	bool isSignalSource() { return true; }
	int getTickDelay() { return 20; }
	int getResourceCount(Random* random) { return 1; }
	int getResource(int data, Random* random) { return id; }

	bool mayPlace(Level* level, int x, int y, int z, unsigned char face) { return mayPlace(level, x, y, z); }
	bool mayPlace(Level* level, int x, int y, int z) {
		return level->isSolidBlockingTile(x - 1, y, z) || level->isSolidBlockingTile(x + 1, y, z) ||
		       level->isSolidBlockingTile(x, y, z - 1) || level->isSolidBlockingTile(x, y, z + 1);
	}
	bool attachedOk(Level* level, int x, int y, int z, int d) {
		if (d == 1) return level->isSolidBlockingTile(x - 1, y, z);
		if (d == 2) return level->isSolidBlockingTile(x + 1, y, z);
		if (d == 3) return level->isSolidBlockingTile(x, y, z - 1);
		if (d == 4) return level->isSolidBlockingTile(x, y, z + 1);
		return false;
	}
	int fallback(Level* level, int x, int y, int z) {
		if (level->isSolidBlockingTile(x - 1, y, z)) return 1;
		if (level->isSolidBlockingTile(x + 1, y, z)) return 2;
		if (level->isSolidBlockingTile(x, y, z - 1)) return 3;
		return 4;
	}
	int getPlacedOnFaceDataValue(Level* level, int x, int y, int z, int face, float cx, float cy, float cz, int itemValue) {
		int dir = 0;
		if (face == 2 && level->isSolidBlockingTile(x, y, z + 1)) dir = 4;
		if (face == 3 && level->isSolidBlockingTile(x, y, z - 1)) dir = 3;
		if (face == 4 && level->isSolidBlockingTile(x + 1, y, z)) dir = 2;
		if (face == 5 && level->isSolidBlockingTile(x - 1, y, z)) dir = 1;
		if (dir == 0) dir = fallback(level, x, y, z);
		return dir;
	}
	void onPlace(Level* level, int x, int y, int z) {
		super::onPlace(level, x, y, z);
		int d = level->getData(x, y, z) & 7;
		if (!attachedOk(level, x, y, z, d)) level->setData(x, y, z, fallback(level, x, y, z));
	}
	void neighborChanged(Level* level, int x, int y, int z, int type) {
		if (level->isClientSide) return;
		int d = level->getData(x, y, z) & 7;
		if (!attachedOk(level, x, y, z, d)) {
			spawnResources(level, x, y, z, level->getData(x, y, z));
			level->setTile(x, y, z, 0);
		}
	}
	// shape of the item (inventory icon, held and dropped item): a small button in the middle of the cube
	// instead of a full block that looks like the stone/planks it is made of
	void updateDefaultShape() {
		setShape(3 / 16.0f, 5.5f / 16.0f, 5 / 16.0f, 13 / 16.0f, 10.5f / 16.0f, 11 / 16.0f);
	}
	void updateShape(LevelSource* level, int x, int y, int z) {
		int data = level->getData(x, y, z);
		int d = data & 7;
		bool pressed = (data & 8) != 0;
		float t = pressed ? 1 / 16.0f : 2 / 16.0f;
		float a = 6 / 16.0f, b = 10 / 16.0f, c = 5 / 16.0f, e = 11 / 16.0f;
		if (d == 1) setShape(0, a, c, t, b, e);
		else if (d == 2) setShape(1 - t, a, c, 1, b, e);
		else if (d == 3) setShape(c, a, 0, e, b, t);
		else setShape(c, a, 1 - t, e, b, 1);
	}

	bool use(Level* level, int x, int y, int z, Player* player) {
		if (level->isClientSide) return true;
		int data = level->getData(x, y, z);
		if (data & 8) return true;
		level->setData(x, y, z, data | 8);
		level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "random.click", 0.3f, 0.6f);
		rsNotifyAttached(level, x, y, z, data & 7, id);
		level->addToTickNextTick(x, y, z, id, 20);
		return true;
	}
	void tick(Level* level, int x, int y, int z, Random* random) {
		if (level->isClientSide) return;
		int data = level->getData(x, y, z);
		if (data & 8) {
			level->setData(x, y, z, data & 7);
			rsNotifyAttached(level, x, y, z, data & 7, id);
			level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "random.click", 0.3f, 0.5f);
		}
	}
	void onRemove(Level* level, int x, int y, int z) {
		if (level->isClientSide) return;
		int data = level->getData(x, y, z);
		if (data & 8) rsNotifyAttached(level, x, y, z, data & 7, id);
	}
	bool getSignal(LevelSource* level, int x, int y, int z, int dir) {
		return (level->getData(x, y, z) & 8) != 0;
	}
	bool getDirectSignal(Level* level, int x, int y, int z, int dir) {
		int data = level->getData(x, y, z);
		if (!(data & 8)) return false;
		return rsAttachedSignal(data & 7, dir);
	}
};

// ------------------------------------------------------------------------------------------
class PressurePlateTile: public Tile
{
	typedef Tile super;
public:
	bool everything; // wood plates react to items and arrows too
	PressurePlateTile(int id, int tex, const Material* m, bool everything)
	:	super(id, tex, m), everything(everything)
	{
	}

	AABB* getAABB(Level* level, int x, int y, int z) { return NULL; }
	bool blocksLight() { return false; }
	bool isSolidRender() { return false; }
	bool isCubeShaped() { return false; }
	bool isSignalSource() { return true; }
	int getTickDelay() { return 20; }
	int getResourceCount(Random* random) { return 1; }
	int getResource(int data, Random* random) { return id; }

	bool mayPlace(Level* level, int x, int y, int z, unsigned char face) { return level->isSolidBlockingTile(x, y - 1, z); }
	bool mayPlace(Level* level, int x, int y, int z) { return level->isSolidBlockingTile(x, y - 1, z); }

	// shape of the item (inventory icon, held and dropped item): a flat plate, thicker than in the world so it is visible
	void updateDefaultShape() {
		setShape(1 / 16.0f, 6.5f / 16.0f, 1 / 16.0f, 15 / 16.0f, 9.5f / 16.0f, 15 / 16.0f);
	}
	void updateShape(LevelSource* level, int x, int y, int z) {
		float r = 1 / 16.0f;
		if (level->getData(x, y, z) == 1) setShape(r, 0, r, 1 - r, 0.5f / 16.0f, 1 - r);
		else setShape(r, 0, r, 1 - r, 1 / 16.0f, 1 - r);
	}

	void neighborChanged(Level* level, int x, int y, int z, int type) {
		if (level->isClientSide) return;
		if (!level->isSolidBlockingTile(x, y - 1, z)) {
			spawnResources(level, x, y, z, level->getData(x, y, z));
			level->setTile(x, y, z, 0);
		}
	}

	void notifyAround(Level* level, int x, int y, int z) {
		level->updateNeighborsAt(x, y, z, id);
		level->updateNeighborsAt(x, y - 1, z, id);
	}

	bool counts(Entity* e) {
		if (e->removed) return false;
		if (everything) return true;
		return e->isMob();
	}

	void entityInside(Level* level, int x, int y, int z, Entity* e) {
		if (level->isClientSide) return;
		if (!counts(e)) return;
		if (level->getData(x, y, z) == 1) return;
		level->setData(x, y, z, 1);
		notifyAround(level, x, y, z);
		level->playSound(x + 0.5f, y + 0.1f, z + 0.5f, "random.click", 0.3f, 0.6f);
		level->addToTickNextTick(x, y, z, id, 20);
	}

	void tick(Level* level, int x, int y, int z, Random* random) {
		if (level->isClientSide) return;
		if (level->getData(x, y, z) == 0) return;
		float r = 2 / 16.0f;
		AABB box(x + r, (float)y, z + r, x + 1 - r, y + 0.25f, z + 1 - r);
		EntityList& list = level->getEntities(NULL, box);
		bool any = false;
		for (unsigned int i = 0; i < list.size(); ++i) if (counts(list[i])) { any = true; break; }
		if (any) { level->addToTickNextTick(x, y, z, id, 20); return; }
		level->setData(x, y, z, 0);
		notifyAround(level, x, y, z);
		level->playSound(x + 0.5f, y + 0.1f, z + 0.5f, "random.click", 0.3f, 0.5f);
	}

	void onRemove(Level* level, int x, int y, int z) {
		if (level->isClientSide) return;
		if (level->getData(x, y, z) == 1) notifyAround(level, x, y, z);
	}

	bool getSignal(LevelSource* level, int x, int y, int z, int dir) {
		return level->getData(x, y, z) == 1;
	}
	bool getDirectSignal(Level* level, int x, int y, int z, int dir) {
		return dir == 1 && level->getData(x, y, z) == 1;
	}
};

// ------------------------------------------------------------------------------------------
// data bits 0-1: facing (output side: 0 = north/z-1, 1 = east/x+1, 2 = south/z+1, 3 = west/x-1), bits 2-3: delay
class DiodeTile: public Tile
{
	typedef Tile super;
public:
	bool on;
	DiodeTile(int id, bool on)
	:	super(id, on ? 147 : 131, Material::decoration), on(on)
	{
		setShape(0, 0, 0, 1, 2 / 16.0f, 1);
		if (on) setLightEmission(10 / 16.0f);
	}

	bool isSolidRender() { return false; }
	bool isCubeShaped() { return false; }
	bool blocksLight() { return false; }
	bool isSignalSource() { return true; }
	int getRenderShape() { return Tile::SHAPE_DIODE; }
	int getResource(int data, Random* random) { return Item::diode->id; }
	int getResourceCount(Random* random) { return 1; }

	int getTexture(int face, int data) {
		if (face == 1) return on ? 147 : 131;
		return 6;
	}
	int getTexture(int face) { return getTexture(face, 0); }

	bool mayPlace(Level* level, int x, int y, int z, unsigned char face) { return level->isSolidBlockingTile(x, y - 1, z); }
	bool mayPlace(Level* level, int x, int y, int z) { return level->isSolidBlockingTile(x, y - 1, z); }

	AABB* getAABB(Level* level, int x, int y, int z) {
		setShape(0, 0, 0, 1, 2 / 16.0f, 1);
		return super::getAABB(level, x, y, z);
	}

	bool getInput(Level* level, int x, int y, int z, int data) {
		switch (data & 3) {
			case 0: return level->getSignal(x, y, z + 1, 3);
			case 1: return level->getSignal(x - 1, y, z, 4);
			case 2: return level->getSignal(x, y, z - 1, 2);
			case 3: return level->getSignal(x + 1, y, z, 5);
		}
		return false;
	}

	int delayTicks(int data) { return (((data & 12) >> 2) + 1) * 2; }

	bool outputsTo(int data, int dir) {
		if (!on) return false;
		int d = data & 3;
		return (d == 0 && dir == 3) || (d == 1 && dir == 4) || (d == 2 && dir == 2) || (d == 3 && dir == 5);
	}
	bool getSignal(LevelSource* level, int x, int y, int z, int dir) {
		return outputsTo(level->getData(x, y, z), dir);
	}
	bool getDirectSignal(Level* level, int x, int y, int z, int dir) {
		return outputsTo(level->getData(x, y, z), dir);
	}

	void notifyFront(Level* level, int x, int y, int z) {
		int d = level->getData(x, y, z) & 3;
		int fx = x, fz = z;
		if (d == 0) fz = z - 1; else if (d == 1) fx = x + 1; else if (d == 2) fz = z + 1; else fx = x - 1;
		level->updateNeighborsAt(fx, y, fz, id);
		level->updateNeighborsAt(fx, y - 1, fz, id);
		level->updateNeighborsAt(fx, y + 1, fz, id);
		level->updateNeighborsAt(fx + (fx - x), y, fz + (fz - z), id);
	}

	void onPlace(Level* level, int x, int y, int z) {
		super::onPlace(level, x, y, z);
		if (level->isClientSide) return;
		notifyFront(level, x, y, z);
		// only react when the state does not match the input. A tick scheduled unconditionally switched an idle
		// repeater on (and its next placement off, and so on): it made a signal out of thin air.
		int data = level->getData(x, y, z);
		if (on != getInput(level, x, y, z, data))
			level->addToTickNextTick(x, y, z, id, delayTicks(data));
	}
	void onRemove(Level* level, int x, int y, int z) {
		if (level->isClientSide) return;
		if (on) notifyFront(level, x, y, z);
	}

	void neighborChanged(Level* level, int x, int y, int z, int type) {
		if (level->isClientSide) return;
		if (!level->isSolidBlockingTile(x, y - 1, z)) {
			spawnResources(level, x, y, z, level->getData(x, y, z));
			level->setTile(x, y, z, 0);
			return;
		}
		int data = level->getData(x, y, z);
		bool in = getInput(level, x, y, z, data);
		if (on != in) level->addToTickNextTick(x, y, z, id, delayTicks(data));
	}

	void tick(Level* level, int x, int y, int z, Random* random) {
		if (level->isClientSide) return;
		int data = level->getData(x, y, z);
		bool in = getInput(level, x, y, z, data);
		if (on && !in) {
			level->setTileAndData(x, y, z, Tile::diode_off->id, data);
		} else if (!on) {
			level->setTileAndData(x, y, z, Tile::diode_on->id, data);
			if (!in) level->addToTickNextTick(x, y, z, Tile::diode_on->id, delayTicks(data));
		}
	}

	bool use(Level* level, int x, int y, int z, Player* player) {
		if (level->isClientSide) return true;
		int data = level->getData(x, y, z);
		int delay = ((data & 12) >> 2);
		delay = (delay + 1) << 2;
		level->setData(x, y, z, (delay & 12) | (data & 3));
		return true;
	}
};

#endif
