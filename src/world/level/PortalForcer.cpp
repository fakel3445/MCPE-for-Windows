#include "PortalForcer.h"
#include "Level.h"
#include "material/Material.h"
#include "tile/Tile.h"
#include "tile/PortalTile.h"
#include "../../util/Mth.h"
#include <cmath>

// The frame always lies in the X/Y plane (portal blocks have data 0):
//
//   inner size 2 x 3, lower inner corner (cx, by, cz)
//   obsidian: x = cx-1 and x = cx+2 for y = by .. by+2, the floor y = by-1 (x = cx .. cx+1), the top y = by+3 (x = cx .. cx+1)
//   platform: obsidian at y = by-1 for x = cx-1 .. cx+2, z = cz-1 .. cz+1
//   room:     air for x = cx-1 .. cx+2, z = cz-1 .. cz+1, y = by .. by+3 (before the frame is put into it)

static const int MIN_X = 3;
static const int MAX_X = 252;	// cx + 2 must stay inside the 256 wide world with some air around it
static const int MIN_Z = 3;
static const int MAX_Z = 252;
static const int MIN_Y = 6;		// below this is the bedrock floor of the Nether
static const int MAX_Y = 118;	// by + 3 stays under the bedrock ceiling

static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

int PortalForcer::carveCost(Level* level, int cx, int by, int cz) {
	int cost = 0;
	for (int x = cx - 1; x <= cx + 2; ++x)
		for (int z = cz - 1; z <= cz + 1; ++z) {
			for (int y = by; y <= by + 3; ++y) {
				int t = level->getTile(x, y, z);
				if (t == 0) continue;
				Tile* tile = Tile::tiles[t];
				if (tile && tile->material->isLiquid()) cost += 20;	// never build into lava or water
				else cost += 1;
			}
			// the platform: lava/water below is bad, a hole in the ground is only a bit bad
			int f = level->getTile(x, by - 1, z);
			if (f == 0) cost += 1;
			else {
				Tile* tile = Tile::tiles[f];
				if (tile && tile->material->isLiquid()) cost += 6;
			}
		}
	return cost;
}

bool PortalForcer::findPortal(Level* level, float fx, float fy, float fz, int radius, int& bx, int& by, int& bz) {
	if (!Tile::portalTile) return false;
	const int portalId = Tile::portalTile->id;

	int x0 = clampi((int) Mth::floor(fx) - radius, 0, 255);
	int x1 = clampi((int) Mth::floor(fx) + radius, 0, 255);
	int z0 = clampi((int) Mth::floor(fz) - radius, 0, 255);
	int z1 = clampi((int) Mth::floor(fz) + radius, 0, 255);

	double best = -1;
	for (int x = x0; x <= x1; ++x)
		for (int z = z0; z <= z1; ++z) {
			for (int y = Level::DEPTH - 1; y >= 1; --y) {
				if (level->getTile(x, y, z) != portalId) continue;
				// only the lowest block of a column counts
				if (level->getTile(x, y - 1, z) == portalId) continue;
				double dx = x + 0.5 - fx, dy = y - fy, dz = z + 0.5 - fz;
				double d = dx * dx + dy * dy + dz * dz;
				if (best < 0 || d < best) {
					best = d;
					bx = x; by = y; bz = z;
				}
			}
		}
	return best >= 0;
}

void PortalForcer::createPortal(Level* level, int x, int y, int z, int& outCx, int& outCy, int& outCz) {
	int bestCost = 0x7fffffff;
	int bcx = clampi(x, MIN_X + 1, MAX_X - 1), bcy = clampi(y, MIN_Y, MAX_Y), bcz = clampi(z, MIN_Z + 1, MAX_Z - 1);

	const int R = CREATE_RADIUS;
	for (int cx = clampi(x - R, MIN_X + 1, MAX_X - 1); cx <= clampi(x + R, MIN_X + 1, MAX_X - 1); cx += 2) {
		for (int cz = clampi(z - R, MIN_Z + 1, MAX_Z - 1); cz <= clampi(z + R, MIN_Z + 1, MAX_Z - 1); cz += 2) {
			int dx = cx - x, dz = cz - z;
			int distPenalty = (dx * dx + dz * dz) / 64;
			for (int by = MIN_Y; by <= MAX_Y; ++by) {
				int dy = by - y;
				int cost = carveCost(level, cx, by, cz) * 4 + distPenalty + (dy < 0 ? -dy : dy) / 4;
				if (cost < bestCost) {
					bestCost = cost;
					bcx = cx; bcy = by; bcz = cz;
				}
			}
		}
	}

	const int obs = Tile::obsidian->id;
	const bool oldNoNeighbor = level->noNeighborUpdate;
	level->noNeighborUpdate = true;

	// room first
	for (int x2 = bcx - 1; x2 <= bcx + 2; ++x2)
		for (int z2 = bcz - 1; z2 <= bcz + 1; ++z2)
			for (int y2 = bcy; y2 <= bcy + 3; ++y2)
				level->setTile(x2, y2, z2, 0);

	// platform
	for (int x2 = bcx - 1; x2 <= bcx + 2; ++x2)
		for (int z2 = bcz - 1; z2 <= bcz + 1; ++z2)
			level->setTile(x2, bcy - 1, z2, obs);

	// frame
	for (int y2 = bcy; y2 <= bcy + 2; ++y2) {
		level->setTile(bcx - 1, y2, bcz, obs);
		level->setTile(bcx + 2, y2, bcz, obs);
	}
	level->setTile(bcx,     bcy + 3, bcz, obs);
	level->setTile(bcx + 1, bcy + 3, bcz, obs);

	level->noNeighborUpdate = oldNoNeighbor;

	// fill it with portal blocks (also checks that the frame is right)
	if (!PortalTile::trySpawnPortal(level, bcx, bcy, bcz)) {
		level->noNeighborUpdate = true;
		for (int x2 = bcx; x2 <= bcx + 1; ++x2)
			for (int y2 = bcy; y2 <= bcy + 2; ++y2)
				level->setTileAndData(x2, y2, bcz, Tile::portalTile->id, 0);
		level->noNeighborUpdate = oldNoNeighbor;
	}

	outCx = bcx; outCy = bcy; outCz = bcz;
}

bool PortalForcer::findOrCreatePortal(Level* level, float x, float y, float z, float& outX, float& outY, float& outZ) {
	int bx, by, bz;
	if (findPortal(level, x, y, z, SEARCH_RADIUS, bx, by, bz)) {
		outX = bx + 0.5f;
		outY = (float) by;
		outZ = bz + 0.5f;
		return true;
	}

	int cx, cy, cz;
	createPortal(level, (int) Mth::floor(x), (int) Mth::floor(y), (int) Mth::floor(z), cx, cy, cz);
	outX = cx + 1.0f;	// the middle of the 2 wide opening
	outY = (float) cy;
	outZ = cz + 0.5f;
	return false;
}
