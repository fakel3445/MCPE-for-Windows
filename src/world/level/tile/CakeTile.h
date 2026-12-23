#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__CakeTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__CakeTile_H__

//package net.minecraft.world.level.tile;

#include "Tile.h"
#include "../Level.h"
#include "../material/Material.h"
#include "../../Facing.h"
#include "../../entity/player/Player.h"

// A cake with seven slices (data 0..6 = bites taken). Right click to eat a slice.
// terrain.png: top (9,7), side (10,7), cut side (11,7), bottom (12,7)
class CakeTile: public Tile
{
	typedef Tile super;
public:
	static const int TEX_TOP    = 9  + 7 * 16;
	static const int TEX_SIDE   = 10 + 7 * 16;
	static const int TEX_CUT    = 11 + 7 * 16;
	static const int TEX_BOTTOM = 12 + 7 * 16;
	static const int MAX_BITES  = 6;

	CakeTile(int id)
	:	super(id, TEX_SIDE, Material::cake)
	{
		setTicking(true);
	}

	void updateShape(LevelSource* level, int x, int y, int z) {
		int d = level->getData(x, y, z);
		const float r = 1 / 16.0f;
		const float w = (1 + d * 2) / 16.0f;
		setShape(w, 0, r, 1 - r, 0.5f, 1 - r);
	}

	void updateDefaultShape() {
		const float r = 1 / 16.0f;
		setShape(r, 0, r, 1 - r, 0.5f, 1 - r);
	}

	AABB* getAABB(Level* level, int x, int y, int z) {
		int d = level->getData(x, y, z);
		const float r = 1 / 16.0f;
		const float w = (1 + d * 2) / 16.0f;
		tmpBB.x0 = x + w;
		tmpBB.y0 = (float) y;
		tmpBB.z0 = z + r;
		tmpBB.x1 = x + 1 - r;
		tmpBB.y1 = y + 0.5f - r;
		tmpBB.z1 = z + 1 - r;
		return &tmpBB;
	}

	bool isCubeShaped() { return false; }
	bool isSolidRender() { return false; }

	int getTexture(int face, int data) {
		if (face == Facing::UP) return TEX_TOP;
		if (face == Facing::DOWN) return TEX_BOTTOM;
		if (data > 0 && face == Facing::WEST) return TEX_CUT;
		return TEX_SIDE;
	}

	int getTexture(int face) {
		return getTexture(face, 0);
	}

	bool mayPlace(Level* level, int x, int y, int z) {
		if (!super::mayPlace(level, x, y, z)) return false;
		return canSurvive(level, x, y, z);
	}

	bool canSurvive(Level* level, int x, int y, int z) {
		return level->getMaterial(x, y - 1, z)->isSolid();
	}

	void neighborChanged(Level* level, int x, int y, int z, int type) {
		if (!canSurvive(level, x, y, z)) {
			level->setTile(x, y, z, 0);
		}
	}

	bool use(Level* level, int x, int y, int z, Player* player) {
		if (level->isClientSide) return true;
		eat(level, x, y, z, player);
		return true;
	}

	void attack(Level* level, int x, int y, int z, Player* player) {
		// punching a cake does nothing; eating is on right click
	}

	int getResource(int data, Random* random) { return 0; }
	int getResourceCount(Random* random) { return 0; }

private:
	void eat(Level* level, int x, int y, int z, Player* player) {
		player->heal(2);
		int d = level->getData(x, y, z) + 1;
		if (d > MAX_BITES) {
			level->setTile(x, y, z, 0);
		} else {
			level->setData(x, y, z, d);
		}
	}
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__CakeTile_H__*/
