#ifndef NET_MINECRAFT_WORLD_LEVEL__PortalForcer_H__
#define NET_MINECRAFT_WORLD_LEVEL__PortalForcer_H__

//package net.minecraft.world.level;

class Level;

// Decides where somebody who has just come through a portal ends up: in an existing portal close to
// the matching position (the world is only 256 x 256 so both dimensions use the same x/z), or in a new
// one (obsidian frame + platform) that is built on the best spot nearby.
class PortalForcer
{
public:
	static const int SEARCH_RADIUS = 24;
	static const int CREATE_RADIUS = 16;

	// Writes the feet position where the traveller is put (always inside a portal block).
	// Returns true if an already existing portal was used and false if a new one had to be built.
	static bool findOrCreatePortal(Level* level, float x, float y, float z, float& outX, float& outY, float& outZ);

	// The pieces, public so they can be tested separately
	static bool findPortal(Level* level, float x, float y, float z, int radius, int& bx, int& by, int& bz);
	static void createPortal(Level* level, int x, int y, int z, int& cx, int& cy, int& cz);

	// How many blocks would have to be removed for a portal whose lower inner corner is (cx, by, cz). Used for scoring spots.
	static int carveCost(Level* level, int cx, int by, int cz);
};

#endif /*NET_MINECRAFT_WORLD_LEVEL__PortalForcer_H__*/
