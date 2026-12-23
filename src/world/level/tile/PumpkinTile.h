#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__PumpkinTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__PumpkinTile_H__

//package net.minecraft.world.level.tile;

#include "Tile.h"
#include "../Level.h"
#include "../material/Material.h"
#include "../../Facing.h"
#include "../../entity/Mob.h"
#include "../../../util/Mth.h"

// Pumpkin and jack o' lantern: the carved face looks at the player who placed it.
// terrain.png: top (6,6), side (6,7), face (7,7), lit face (8,7)
class PumpkinTile: public Tile
{
	typedef Tile super;
public:
	static const int TEX_TOP  = 6 + 6 * 16;
	static const int TEX_SIDE = 6 + 7 * 16;
	static const int TEX_FACE = 7 + 7 * 16;
	static const int TEX_FACE_LIT = 8 + 7 * 16;

	PumpkinTile(int id, bool lit)
	:	super(id, TEX_TOP, Material::vegetable),
		lit(lit)
	{
	}

	int getTexture(LevelSource* level, int x, int y, int z, int face) {
		if (face == Facing::UP || face == Facing::DOWN) return TEX_TOP;
		int dir = level->getData(x, y, z);
		if (face == dir) return lit ? TEX_FACE_LIT : TEX_FACE;
		return TEX_SIDE;
	}

	int getTexture(int face) {
		if (face == Facing::UP || face == Facing::DOWN) return TEX_TOP;
		if (face == Facing::SOUTH) return lit ? TEX_FACE_LIT : TEX_FACE;
		return TEX_SIDE;
	}

	int getTexture(int face, int data) {
		return getTexture(face);
	}

	void setPlacedBy(Level* level, int x, int y, int z, Mob* by) {
		int dir = (Mth::floor(by->yRot * 4 / 360 + 0.5f)) & 3;
		// same convention as the furnace: the carved side looks back at the player
		if (dir == 0) level->setData(x, y, z, Facing::NORTH);
		if (dir == 1) level->setData(x, y, z, Facing::EAST);
		if (dir == 2) level->setData(x, y, z, Facing::SOUTH);
		if (dir == 3) level->setData(x, y, z, Facing::WEST);
	}

private:
	bool lit;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__PumpkinTile_H__*/
