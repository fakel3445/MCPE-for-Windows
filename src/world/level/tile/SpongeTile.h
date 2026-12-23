#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__SpongeTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__SpongeTile_H__

//package net.minecraft.world.level.tile;

#include "Tile.h"
#include "../Level.h"
#include "../material/Material.h"

// Soaks up all the water around it (a 5x5x5 cube) when it is placed.
class SpongeTile: public Tile
{
public:
	SpongeTile(int id, int tex)
	:	Tile(id, tex, Material::sponge)
	{
	}

	void onPlace(Level* level, int x, int y, int z) {
		if (level->isClientSide) return;
		const int r = 2;
		for (int xx = x - r; xx <= x + r; xx++)
			for (int yy = y - r; yy <= y + r; yy++)
				for (int zz = z - r; zz <= z + r; zz++) {
					if (level->getMaterial(xx, yy, zz) == Material::water) {
						level->setTile(xx, yy, zz, 0);
					}
				}
	}
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__SpongeTile_H__*/
