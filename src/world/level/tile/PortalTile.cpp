#include "PortalTile.h"
#include "FireTile.h"
#include "../Level.h"
#include "../LevelSource.h"
#include "../material/Material.h"
#include "../../entity/Entity.h"
#include "../../entity/player/Player.h"
#include "../../phys/AABB.h"

PortalTile::PortalTile(int id, int tex)
:	Tile(id, tex, Material::portal)
{
	setShape(0, 0, 0.375f, 1, 1, 0.625f);
}

bool PortalTile::isCubeShaped() { return false; }
bool PortalTile::isSolidRender() { return false; }
int PortalTile::getRenderLayer() { return Tile::RENDERLAYER_BLEND; }
bool PortalTile::mayPick() { return false; }
int PortalTile::getResource(int data, Random* random) { return 0; }
int PortalTile::getResourceCount(Random* random) { return 0; }

// There is no collision: entities walk straight through.
AABB* PortalTile::getAABB(Level* level, int x, int y, int z) {
	return NULL;
}

bool PortalTile::shouldRenderFace(LevelSource* level, int x, int y, int z, int face) {
	// the side that touches the next portal block of the same plane is never visible
	if (level->getTile(x, y, z) == id) return false;
	return Tile::shouldRenderFace(level, x, y, z, face);
}

void PortalTile::updateShape(LevelSource* level, int x, int y, int z) {
	if ((level->getData(x, y, z) & 1) == 0) setShape(0, 0, 0.375f, 1, 1, 0.625f);
	else									setShape(0.375f, 0, 0, 0.625f, 1, 1);
}

// Every portal block needs obsidian (or another portal block) on all four sides inside its own plane.
// When the frame is broken the neighbour that lost its support disappears, which makes the next one
// disappear and so on - the whole portal is gone.
void PortalTile::neighborChanged(Level* level, int x, int y, int z, int type) {
	int axis = level->getData(x, y, z) & 1;
	int dx = (axis == 0) ? 1 : 0;
	int dz = (axis == 0) ? 0 : 1;

	int t[4];
	t[0] = level->getTile(x - dx, y, z - dz);
	t[1] = level->getTile(x + dx, y, z + dz);
	t[2] = level->getTile(x, y - 1, z);
	t[3] = level->getTile(x, y + 1, z);

	for (int i = 0; i < 4; ++i) {
		if (t[i] != Tile::obsidian->id && t[i] != id) {
			level->setTile(x, y, z, 0);
			return;
		}
	}
}

void PortalTile::entityInside(Level* level, int x, int y, int z, Entity* entity) {
	if (entity->isPlayer()) ((Player*) entity)->handleInsidePortal();
}

bool PortalTile::isInside(Level* level, int x, int y, int z) {
	int t = level->getTile(x, y, z);
	return t == 0 || t == Tile::fire->id;
}

// axis 0: the frame lies in the X/Y plane, axis 1: in the Z/Y plane
bool PortalTile::findFrame(Level* level, int x, int y, int z, int axis, int& cornerX, int& cornerY, int& cornerZ, int& width, int& height) {
	const int dx = (axis == 0) ? 1 : 0;
	const int dz = (axis == 0) ? 0 : 1;
	const int obs = Tile::obsidian->id;

	if (!isInside(level, x, y, z)) return false;

	// down to the floor
	int yb = y;
	while (yb > 1 && (y - yb) < MAX_HEIGHT && isInside(level, x, yb - 1, z)) yb--;
	if (level->getTile(x, yb - 1, z) != obs) return false;

	// left along the axis, still at the floor level
	int lx = 0;
	while (lx > -MAX_WIDTH && isInside(level, x + dx * (lx - 1), yb, z + dz * (lx - 1))) lx--;
	if (level->getTile(x + dx * (lx - 1), yb, z + dz * (lx - 1)) != obs) return false;

	// width: up to the obsidian on the right
	int w = 0;
	while (w <= MAX_WIDTH && isInside(level, x + dx * (lx + w), yb, z + dz * (lx + w))) w++;
	if (w < MIN_WIDTH || w > MAX_WIDTH) return false;
	if (level->getTile(x + dx * (lx + w), yb, z + dz * (lx + w)) != obs) return false;

	// the floor between the two sides
	for (int i = 0; i < w; ++i) {
		if (level->getTile(x + dx * (lx + i), yb - 1, z + dz * (lx + i)) != obs) return false;
	}

	// height: row by row up to a row that is solid obsidian (the top of the frame)
	int h = 0;
	for (; h <= MAX_HEIGHT; ++h) {
		bool allInside = true, allObsidian = true;
		for (int i = 0; i < w; ++i) {
			int tx = x + dx * (lx + i), tz = z + dz * (lx + i);
			int t = level->getTile(tx, yb + h, tz);
			if (t != obs) allObsidian = false;
			if (!(t == 0 || t == Tile::fire->id)) allInside = false;
		}
		if (allObsidian) break;
		if (!allInside) return false;
		if (level->getTile(x + dx * (lx - 1), yb + h, z + dz * (lx - 1)) != obs) return false;
		if (level->getTile(x + dx * (lx + w), yb + h, z + dz * (lx + w)) != obs) return false;
	}
	if (h < MIN_HEIGHT || h > MAX_HEIGHT) return false;

	cornerX = x + dx * lx;
	cornerY = yb;
	cornerZ = z + dz * lx;
	width = w;
	height = h;
	return true;
}

bool PortalTile::trySpawnPortal(Level* level, int x, int y, int z) {
	if (!Tile::portalTile) return false;

	for (int axis = 0; axis < 2; ++axis) {
		int cx, cy, cz, w, h;
		if (!findFrame(level, x, y, z, axis, cx, cy, cz, w, h)) continue;

		const int dx = (axis == 0) ? 1 : 0;
		const int dz = (axis == 0) ? 0 : 1;

		// the blocks next to each other would otherwise remove each other while the inside is still being filled
		bool oldNoNeighborUpdate = level->noNeighborUpdate;
		level->noNeighborUpdate = true;
		for (int i = 0; i < w; ++i)
			for (int j = 0; j < h; ++j)
				level->setTileAndData(cx + dx * i, cy + j, cz + dz * i, Tile::portalTile->id, axis);
		level->noNeighborUpdate = oldNoNeighborUpdate;
		return true;
	}
	return false;
}
