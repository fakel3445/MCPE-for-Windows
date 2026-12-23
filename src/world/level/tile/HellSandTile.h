#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__HellSandTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__HellSandTile_H__

//package net.minecraft.world.level.tile;

#include "Tile.h"
#include "../Level.h"
#include "../material/Material.h"
#include "../../entity/Entity.h"

// Soul sand: a bit lower than a full block, and everything that stands in it is slowed down.
class HellSandTile: public Tile
{
public:
	HellSandTile(int id, int tex, const Material* material)
	:	Tile(id, tex, material)
	{
		setShape(0, 0, 0, 1, 1 - 2 / 16.0f, 1); // drawn as low as it is walked on
	}

	bool isCubeShaped() { return false; }
	bool isSolidRender() { return false; } // neighbours must draw their faces next to it

	AABB* getAABB(Level* level, int x, int y, int z) {
		const float r = 2 / 16.0f;
		tmpBB.x0 = (float) x;
		tmpBB.y0 = (float) y;
		tmpBB.z0 = (float) z;
		tmpBB.x1 = (float) (x + 1);
		tmpBB.y1 = (float) (y + 1 - r);
		tmpBB.z1 = (float) (z + 1);
		return &tmpBB;
	}

	void entityInside(Level* level, int x, int y, int z, Entity* entity) {
		entity->xd *= 0.4f;
		entity->zd *= 0.4f;
	}
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__HellSandTile_H__*/
