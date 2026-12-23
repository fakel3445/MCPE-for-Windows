#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__PortalTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__PortalTile_H__

//package net.minecraft.world.level.tile;

#include "Tile.h"

class Level;
class LevelSource;
class Entity;

// The purple membrane inside an obsidian frame.
//   data 0: the portal lies in the X/Y plane (thin along Z)
//   data 1: the portal lies in the Z/Y plane (thin along X)
class PortalTile: public Tile
{
public:
	static const int MIN_WIDTH  = 2;	// inner size of the frame, the classic frame is 2 x 3
	static const int MAX_WIDTH  = 21;
	static const int MIN_HEIGHT = 3;
	static const int MAX_HEIGHT = 21;

	PortalTile(int id, int tex);

	bool isCubeShaped();
	bool isSolidRender();
	int getRenderLayer();
	bool shouldRenderFace(LevelSource* level, int x, int y, int z, int face);
	void updateShape(LevelSource* level, int x, int y, int z);
	AABB* getAABB(Level* level, int x, int y, int z);
	bool mayPick();
	int getResource(int data, Random* random);
	int getResourceCount(Random* random);

	void neighborChanged(Level* level, int x, int y, int z, int type);
	void entityInside(Level* level, int x, int y, int z, Entity* entity);

	// (x, y, z) is an empty block inside a (possible) frame. If there is a complete obsidian frame around
	// it the whole inside is filled with portal blocks and true is returned.
	static bool trySpawnPortal(Level* level, int x, int y, int z);

	// Same search, but nothing is changed: is there a complete frame around (x, y, z)?
	// The lower-left inner corner and the size are returned on success.
	static bool findFrame(Level* level, int x, int y, int z, int axis, int& cornerX, int& cornerY, int& cornerZ, int& width, int& height);

private:
	static bool isInside(Level* level, int x, int y, int z);
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__PortalTile_H__*/
