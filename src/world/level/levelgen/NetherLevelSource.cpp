#include "NetherLevelSource.h"

#include <vector>
#include <set>
#include <cmath>
#include "../Level.h"
#include "../LightLayer.h"
#include "../ChunkPos.h"
#include "../chunk/LevelChunk.h"
#include "../tile/Tile.h"
#include "../tile/HeavyTile.h"
#include "../../entity/EntityTypes.h"
#include "../../entity/MobCategory.h"
#include "../../../util/Random.h"
#include "../material/Material.h"
#include "../tile/entity/ChestTileEntity.h"
#include "../tile/entity/MobSpawnerTileEntity.h"
#include "../tile/entity/NetherReactorTileEntity.h"
#include "../../item/ItemInstance.h"
#include "../../Facing.h"

namespace {
	const int GRID_XZ = 4;					// the noise is sampled every 4 blocks horizontally...
	const int GRID_Y  = 8;					// ... and every 8 blocks vertically, the rest is interpolated
	const int MAX_BUFFER_SIZE = 1024;
}

NetherLevelSource::NetherLevelSource(Level* level, long seed)
:	level(level),
	random(seed),
	lperlinNoise1(&random, 16),
	lperlinNoise2(&random, 16),
	perlinNoise1(&random, 8),
	perlinNoise2(&random, 4),
	perlinNoise3(&random, 4),
	buffer(NULL), pnr(NULL), ar(NULL), br(NULL)
{
	buffer = new float[MAX_BUFFER_SIZE];
	for (int i = 0; i < 256; ++i) sandBuffer[i] = gravelBuffer[i] = depthBuffer[i] = 0;
}

NetherLevelSource::~NetherLevelSource() {
	// the chunks themselves are owned (and deleted) by the ChunkCache
	delete[] buffer;
	delete[] pnr;
	delete[] ar;
	delete[] br;
}

bool NetherLevelSource::hasChunk(int x, int z) {
	return true;
}

LevelChunk* NetherLevelSource::create(int x, int z) {
	return getChunk(x, z);
}

LevelChunk* NetherLevelSource::getChunk(int xOffs, int zOffs) {
	int hashedPos = ChunkPos::hashCode(xOffs, zOffs);

	ChunkMap::iterator it = chunkMap.find(hashedPos);
	if (it != chunkMap.end())
		return it->second;

	random.setSeed((long)(xOffs * 341872712l + zOffs * 132899541l));

	unsigned char* blocks = new unsigned char[LevelChunk::ChunkBlockCount];
	LevelChunk* levelChunk = new LevelChunk(level, blocks, xOffs, zOffs);
	chunkMap.insert(std::make_pair(hashedPos, levelChunk));

	prepareHeights(xOffs, zOffs, blocks);
	buildSurfaces(xOffs, zOffs, blocks);

	levelChunk->recalcHeightmap();

	// the lava sea has to be lit once all the chunks around it exist (see tick())
	pendingLight.push_back(std::make_pair(xOffs, zOffs));

	return levelChunk;
}

// Interpolated 3D density. Everything with a density above zero becomes netherrack.
float* NetherLevelSource::getHeights(float* buf, int x, int y, int z, int xSize, int ySize, int zSize) {
	const int size = xSize * ySize * zSize;
	if (size > MAX_BUFFER_SIZE) {
		LOGI("NetherLevelSource::getHeights: too large buffer requested: %d (max %d)\n", size, MAX_BUFFER_SIZE);
		return buf;
	}

	const float s = 684.412f;
	const float hs = 684.412f * 3;

	pnr = perlinNoise1.getRegion(pnr, (float)x, (float)y, (float)z, xSize, ySize, zSize, s / 80.0f, hs / 60.0f, s / 80.0f);
	ar = lperlinNoise1.getRegion(ar, (float)x, (float)y, (float)z, xSize, ySize, zSize, s, hs, s);
	br = lperlinNoise2.getRegion(br, (float)x, (float)y, (float)z, xSize, ySize, zSize, s, hs, s);

	// A vertical profile: solid at the very bottom and the very top, wavy in between
	float yoffs[32];
	for (int yy = 0; yy < ySize && yy < 32; yy++) {
		yoffs[yy] = (float) cos(yy * 3.14159265f * 6.0f / ySize) * 2.0f;
		float dd = (float) yy;
		if (yy > ySize / 2) dd = (float) ((ySize - 1) - yy);
		if (dd < 4) {
			dd = 4 - dd;
			yoffs[yy] -= dd * dd * dd * 10;
		}
	}

	int p = 0;
	for (int xx = 0; xx < xSize; xx++) {
		for (int zz = 0; zz < zSize; zz++) {
			for (int yy = 0; yy < ySize; yy++) {
				float bb = ar[p] / 512;
				float cc = br[p] / 512;

				float v = (pnr[p] / 10 + 1) / 2;
				float val;
				if (v < 0) val = bb;
				else if (v > 1) val = cc;
				else val = bb + (cc - bb) * v;

				val -= yoffs[yy];
				buf[p] = val;
				p++;
			}
		}
	}
	return buf;
}

void NetherLevelSource::prepareHeights(int xOffs, int zOffs, unsigned char* blocks) {
	const int xChunks = 16 / GRID_XZ;
	const int xSize = xChunks + 1;
	const int ySize = 128 / GRID_Y + 1;
	const int zSize = xChunks + 1;

	buffer = getHeights(buffer, xOffs * xChunks, 0, zOffs * xChunks, xSize, ySize, zSize);

	const unsigned char rockId = (unsigned char) Tile::netherrack->id;
	const unsigned char lavaId = (unsigned char) Tile::calmLava->id;

	for (int xc = 0; xc < xChunks; xc++) {
		for (int zc = 0; zc < xChunks; zc++) {
			for (int yc = 0; yc < 128 / GRID_Y; yc++) {
				float yStep = 1 / (float) GRID_Y;
				float s0 = buffer[((xc + 0) * zSize + (zc + 0)) * ySize + (yc + 0)];
				float s1 = buffer[((xc + 0) * zSize + (zc + 1)) * ySize + (yc + 0)];
				float s2 = buffer[((xc + 1) * zSize + (zc + 0)) * ySize + (yc + 0)];
				float s3 = buffer[((xc + 1) * zSize + (zc + 1)) * ySize + (yc + 0)];

				float s0a = (buffer[((xc + 0) * zSize + (zc + 0)) * ySize + (yc + 1)] - s0) * yStep;
				float s1a = (buffer[((xc + 0) * zSize + (zc + 1)) * ySize + (yc + 1)] - s1) * yStep;
				float s2a = (buffer[((xc + 1) * zSize + (zc + 0)) * ySize + (yc + 1)] - s2) * yStep;
				float s3a = (buffer[((xc + 1) * zSize + (zc + 1)) * ySize + (yc + 1)] - s3) * yStep;

				for (int y = 0; y < GRID_Y; y++) {
					float xStep = 1 / (float) GRID_XZ;

					float _s0 = s0;
					float _s1 = s1;
					float _s0a = (s2 - s0) * xStep;
					float _s1a = (s3 - s1) * xStep;

					for (int x = 0; x < GRID_XZ; x++) {
						int offs = (x + xc * GRID_XZ) << 11 | (0 + zc * GRID_XZ) << 7 | (yc * GRID_Y + y);
						const int step = 1 << 7;
						float zStep = 1 / (float) GRID_XZ;

						float val = _s0;
						float vala = (_s1 - _s0) * zStep;
						for (int z = 0; z < GRID_XZ; z++) {
							int tileId = 0;
							if (yc * GRID_Y + y < LAVA_LEVEL) tileId = lavaId;
							if (val > 0) tileId = rockId;

							blocks[offs] = (unsigned char) tileId;
							offs += step;
							val += vala;
						}
						_s0 += _s0a;
						_s1 += _s1a;
					}

					s0 += s0a;
					s1 += s1a;
					s2 += s2a;
					s3 += s3a;
				}
			}
		}
	}
}

// Bedrock above and below, patches of gravel and soul sand next to the lava.
void NetherLevelSource::buildSurfaces(int xOffs, int zOffs, unsigned char* blocks) {
	const int seaLevel = LAVA_LEVEL;
	const unsigned char rockId = (unsigned char) Tile::netherrack->id;

	float s = 1 / 32.0f;
	perlinNoise2.getRegion(sandBuffer, (float)(xOffs * 16), (float)(zOffs * 16), 0, 16, 16, 1, s, s, 1);
	perlinNoise2.getRegion(gravelBuffer, (float)(xOffs * 16), 109.01340f, (float)(zOffs * 16), 16, 1, 16, s, 1, s);
	perlinNoise3.getRegion(depthBuffer, (float)(xOffs * 16), (float)(zOffs * 16), 0, 16, 16, 1, s * 2, s * 2, s * 2);

	for (int x = 0; x < 16; x++) {
		for (int z = 0; z < 16; z++) {
			bool sand = (sandBuffer[x + z * 16] + random.nextFloat() * 0.2f) > 0;
			bool gravel = (gravelBuffer[x + z * 16] + random.nextFloat() * 0.2f) > 0;
			int runDepth = (int) (depthBuffer[x + z * 16] / 3 + 3 + random.nextFloat() * 0.25f);

			int run = -1;
			unsigned char top = rockId;
			unsigned char material = rockId;

			for (int y = 127; y >= 0; y--) {
				int offs = (x << 11) | (z << 7) | y;

				if (y >= 127 - random.nextInt(5)) {
					blocks[offs] = (unsigned char) Tile::unbreakable->id;
				} else if (y <= 0 + random.nextInt(5)) {
					blocks[offs] = (unsigned char) Tile::unbreakable->id;
				} else {
					int old = blocks[offs];

					if (old == 0) {
						run = -1;
					} else if (old == rockId) {
						if (run == -1) {
							if (runDepth <= 0) {
								top = 0;
								material = rockId;
							} else if (y >= seaLevel - 4 && y <= seaLevel + 1) {
								top = rockId;
								material = rockId;
								if (gravel) {
									top = (unsigned char) Tile::gravel->id;
									material = rockId;
								}
								if (sand) {
									top = (unsigned char) Tile::hellSand->id;
									material = (unsigned char) Tile::hellSand->id;
								}
							}

							if (y < seaLevel && top == 0) top = (unsigned char) Tile::calmLava->id;

							run = runDepth;
							if (y >= seaLevel - 1) blocks[offs] = top;
							else blocks[offs] = material;
						} else if (run > 0) {
							run--;
							blocks[offs] = material;
						}
					}
				}
			}
		}
	}
}

// A glowstone cluster that hangs from the netherrack above (port of the classic LightGemFeature)
void NetherLevelSource::placeGlowstoneCluster(int x, int y, int z) {
	if (!level->isEmptyTile(x, y, z)) return;
	if (level->getTile(x, y + 1, z) != Tile::netherrack->id) return;

	const int glow = Tile::lightGem->id;
	level->setTile(x, y, z, glow);

	// Stay inside the 16x16 area that is guaranteed to be generated (see postProcess)
	const int x0 = (x & ~15) + 8, z0 = (z & ~15) + 8;
	for (int i = 0; i < 1500; i++) {
		int x2 = x + random.nextInt(8) - random.nextInt(8);
		int y2 = y - random.nextInt(12);
		int z2 = z + random.nextInt(8) - random.nextInt(8);
		if (x2 < x0 || x2 >= x0 + 14 || z2 < z0 || z2 >= z0 + 14 || y2 < 2) continue;
		if (level->getTile(x2, y2, z2) != 0) continue;

		int count = 0;
		if (level->getTile(x2 - 1, y2, z2) == glow) count++;
		if (level->getTile(x2 + 1, y2, z2) == glow) count++;
		if (level->getTile(x2, y2 - 1, z2) == glow) count++;
		if (level->getTile(x2, y2 + 1, z2) == glow) count++;
		if (level->getTile(x2, y2, z2 - 1) == glow) count++;
		if (level->getTile(x2, y2, z2 + 1) == glow) count++;

		if (count == 1) level->setTile(x2, y2, z2, glow);
	}
}

// ---------------------------------------------------------------------------------------------
// Rooms of nether brick
//
// A room is 9x9 blocks and 9 high (local x, z = 0..8, y = 0..8 above the floor 'by'):
//
//   y 8      roof (two glowstone blocks light the upper floor from above)
//   y 5..7   2nd level: the zombie pigman spawner stands in the middle of the back half
//   y 4      the floor of the 2nd level (two glowstone blocks light both levels), with a hole over the stairs
//   y 1..3   1st level: two chests with the loot of the Nether Reactor, one in each back corner
//   y 0      floor
//
// The stairs are made of full blocks (the player jumps up 1 block at a time), they climb along the north wall
// (z = 1) from x = 6 to x = 3. A 1x2 doorway is cut in the middle of the south, west or east wall.
// The room is built into whatever is there: its volume is cleared and the foundation is filled down to the ground.
// ---------------------------------------------------------------------------------------------
namespace {
	const int ROOM_SIZE = 9;
	const int ROOM_HEIGHT = 9;
	const int MAX_CORRIDOR = 8;

	bool isSolidTile(Level* level, int x, int y, int z) {
		int t = level->getTile(x, y, z);
		return t != 0 && Tile::tiles[t] != NULL && Tile::tiles[t]->material->blocksMotion();
	}
	bool isLiquidTile(Level* level, int x, int y, int z) {
		int t = level->getTile(x, y, z);
		return t != 0 && Tile::tiles[t] != NULL && Tile::tiles[t]->material->isLiquid();
	}

	// Can somebody who stands at (sx, sy, sz) (the 3x3 around it will get a floor) walk (step up 1 block, drop down
	// up to 4) at least 'dist' blocks away over the natural ground, not counting the box (bx0..bx1, bz0..bz1) where
	// the room is going to be built? Used so that no room has its doorway on an island.
	bool hasWayOut(Level* level, int sx, int sy, int sz, int dist, int bx0, int bz0, int bx1, int bz1) {
		std::set<unsigned> seen;
		std::vector<int> work;
		work.push_back(sx); work.push_back(sy); work.push_back(sz);
		seen.insert(((unsigned)(sy & 255) << 16) | ((unsigned)(sx & 255) << 8) | (unsigned)(sz & 255));
		static const int D[4][2] = { {1,0},{-1,0},{0,1},{0,-1} };
		for (unsigned int head = 0; head + 2 < work.size() && work.size() < 3 * 6000; head += 3) {
			const int cx = work[head], cy = work[head + 1], cz = work[head + 2];
			for (int i = 0; i < 4; ++i) {
				const int nx = cx + D[i][0], nz = cz + D[i][1];
				if (nx < 1 || nz < 1 || nx >= LEVEL_WIDTH - 1 || nz >= LEVEL_DEPTH - 1) continue;
				if (nx - sx > dist + 1 || sx - nx > dist + 1 || nz - sz > dist + 1 || sz - nz > dist + 1) continue;
				if (nx >= bx0 && nx <= bx1 && nz >= bz0 && nz <= bz1) continue;	// where the room will stand (still rock now)
				for (int dy = 1; dy >= -4; --dy) {
					const int ny = cy + dy;
					if (ny < 2 || ny >= LEVEL_HEIGHT - 4) break;
					if (isSolidTile(level, nx, ny, nz) || isSolidTile(level, nx, ny + 1, nz)) continue;
					if (isLiquidTile(level, nx, ny, nz) || isLiquidTile(level, nx, ny + 1, nz)) continue;
					const bool platform = (ny == sy && nx - sx >= -1 && nx - sx <= 1 && nz - sz >= -1 && nz - sz <= 1);
					if (!platform && !isSolidTile(level, nx, ny - 1, nz)) continue;
					if (dy == 1 && isSolidTile(level, cx, cy + 2, cz)) continue;	// no room for the jump
					const unsigned key = ((unsigned)(ny & 255) << 16) | ((unsigned)(nx & 255) << 8) | (unsigned)(nz & 255);
					if (seen.count(key)) break;
					seen.insert(key);
					int ddx = nx - sx, ddz = nz - sz;
					if (ddx < 0) ddx = -ddx;
					if (ddz < 0) ddz = -ddz;
					if (ddx >= dist || ddz >= dist) return true;
					work.push_back(nx); work.push_back(ny); work.push_back(nz);
					break;
				}
			}
		}
		return false;
	}

	// free for a player to stand in: 2 blocks of non-solid, non-liquid space
	bool isOpenCell(Level* level, int x, int y, int z) {
		for (int dy = 0; dy < 2; ++dy) {
			int t = level->getTile(x, y + dy, z);
			if (t != 0 && Tile::tiles[t] != NULL && (Tile::tiles[t]->material->blocksMotion() || Tile::tiles[t]->material->isLiquid())) return false;
		}
		return true;
	}
}

bool NetherLevelSource::buildBrickRoom(Random& rnd, int x0, int z0) {
	const int brick = Tile::netherBrick->id;

	// the whole room (and the foundation) must lie inside the world and inside the area that exists
	if (x0 < 1 || z0 < 1 || x0 + ROOM_SIZE >= LEVEL_WIDTH - 1 || z0 + ROOM_SIZE >= LEVEL_DEPTH - 1) return false;

	// find the floor of a cavern: a solid block with 2 blocks of air above it
	const int cx = x0 + ROOM_SIZE / 2, cz = z0 + ROOM_SIZE / 2;
	int by = -1;
	for (int y = 44 + rnd.nextInt(52); y >= LAVA_LEVEL + 4; --y) {
		int t = level->getTile(cx, y, cz);
		if (t == 0 || Tile::tiles[t] == NULL || Tile::tiles[t]->material->isLiquid()) continue;
		if (level->getTile(cx, y + 1, cz) == 0 && level->getTile(cx, y + 2, cz) == 0) { by = y; break; }
	}
	if (by < 0 || by + ROOM_HEIGHT >= LEVEL_HEIGHT - 4) return false;

	// no lava or water in or right next to the room (it would flow into the doorway)
	for (int x = x0 - 1; x <= x0 + ROOM_SIZE; ++x)
		for (int z = z0 - 1; z <= z0 + ROOM_SIZE; ++z)
			for (int y = by; y <= by + ROOM_HEIGHT; ++y) {
				int t = level->getTile(x, y, z);
				if (t != 0 && Tile::tiles[t] != NULL && Tile::tiles[t]->material->isLiquid()) return false;
			}

	// which wall gets the doorway: 0 = south (z max), 1 = west (x min), 2 = east (x max).
	// The room may be built into the rock, so the doorway has to lead to open air (a cavern) within a few blocks;
	// the blocks in between are dug out as a short corridor.
	static const int DOOR_DX[3] = { 0, -1, 1 };
	static const int DOOR_DZ[3] = { 1, 0, 0 };
	int door = -1, doorLen = 0;
	const int firstSide = rnd.nextInt(3);
	for (int i = 0; i < 3 && door < 0; ++i) {
		const int side = (firstSide + i) % 3;
		int dx = x0 + 4, dz = z0 + 4;
		if (side == 0) dz = z0 + ROOM_SIZE - 1; else if (side == 1) dx = x0; else dx = x0 + ROOM_SIZE - 1;
		for (int k = 1; k <= MAX_CORRIDOR; ++k) {
			const int ox = dx + DOOR_DX[side] * k, oz = dz + DOOR_DZ[side] * k;
			if (ox < 1 || oz < 1 || ox >= LEVEL_WIDTH - 1 || oz >= LEVEL_DEPTH - 1) break;
			// a real cavern: a free 3x3 area (not just a one block pocket)
			bool open = true;
			for (int ax = -1; ax <= 1 && open; ++ax)
				for (int az = -1; az <= 1 && open; ++az)
					if (!isOpenCell(level, ox + ax, by + 1, oz + az)) open = false;
			if (open && hasWayOut(level, ox, by + 1, oz, 8, x0, z0, x0 + ROOM_SIZE - 1, z0 + ROOM_SIZE - 1)) { door = side; doorLen = k; break; }
		}
	}
	if (door < 0) return false;

	for (int lx = 0; lx < ROOM_SIZE; ++lx) {
		for (int lz = 0; lz < ROOM_SIZE; ++lz) {
			const int x = x0 + lx, z = z0 + lz;
			const bool edge = (lx == 0 || lz == 0 || lx == ROOM_SIZE - 1 || lz == ROOM_SIZE - 1);

			// foundation: no hovering rooms above a lava sea or an abyss
			for (int y = by - 1; y >= by - 12 && y >= 1; --y) {
				int t = level->getTile(x, y, z);
				if (t != 0 && Tile::tiles[t] != NULL && !Tile::tiles[t]->material->isLiquid()) break;
				level->setTileNoUpdate(x, y, z, brick);
			}

			for (int ly = 0; ly < ROOM_HEIGHT; ++ly) {
				const int y = by + ly;
				int id = 0;
				if (ly == 0 || ly == ROOM_HEIGHT - 1 || edge) id = brick;			// floor, roof, walls
				else if (ly == 4) id = brick;										// floor of the 2nd level
				level->setTileAndDataNoUpdate(x, y, z, id, 0);
			}
		}
	}

	// doorway, 1 wide and 2 high, and the corridor from it to the open air (3 high so that a mob can come through)
	{
		int dx = x0 + 4, dz = z0 + 4;
		if (door == 0) dz = z0 + ROOM_SIZE - 1;
		else if (door == 1) dx = x0;
		else dx = x0 + ROOM_SIZE - 1;
		level->setTileAndDataNoUpdate(dx, by + 1, dz, 0, 0);
		level->setTileAndDataNoUpdate(dx, by + 2, dz, 0, 0);
		for (int k = 1; k <= doorLen; ++k) {
			const int ox = dx + DOOR_DX[door] * k, oz = dz + DOOR_DZ[door] * k;
			for (int y = by + 1; y <= by + 3; ++y) {
				if (k == doorLen && y > by + 2) break;		// the open cell itself is already free
				level->setTileAndDataNoUpdate(ox, y, oz, 0, 0);
			}
			// a floor in the corridor and a 3x3 landing platform in front of it (a ledge over an abyss or lava)
			for (int ax = -1; ax <= 1; ++ax)
				for (int az = -1; az <= 1; ++az) {
					if (k < doorLen && (ax != 0 || az != 0)) continue;
					const int fx = ox + ax, fz = oz + az;
					int ft = level->getTile(fx, by, fz);
					if (ft == 0 || (Tile::tiles[ft] != NULL && Tile::tiles[ft]->material->isLiquid())) level->setTileAndDataNoUpdate(fx, by, fz, brick, 0);
				}
			if (k < doorLen) {
				// walls of the corridor: nothing may flow in from the sides
				for (int side = -1; side <= 1; side += 2) {
					const int wx = ox + (DOOR_DZ[door] != 0 ? side : 0), wz = oz + (DOOR_DX[door] != 0 ? side : 0);
					for (int y = by + 1; y <= by + 3; ++y) {
						int wt = level->getTile(wx, y, wz);
						if (wt == 0 || (Tile::tiles[wt] != NULL && Tile::tiles[wt]->material->isLiquid())) level->setTileAndDataNoUpdate(wx, y, wz, brick, 0);
					}
				}
			}
		}
	}

	// stairs: blocks at x = 6 (1 high), 5 (2 high), 4 (3 high), 3 (3 high + the floor of the 2nd level)
	for (int i = 0; i < 3; ++i)
		for (int h = 1; h <= i + 1; ++h)
			level->setTileAndDataNoUpdate(x0 + 6 - i, by + h, z0 + 1, brick, 0);
	level->setTileAndDataNoUpdate(x0 + 3, by + 1, z0 + 1, brick, 0);
	level->setTileAndDataNoUpdate(x0 + 3, by + 2, z0 + 1, brick, 0);
	level->setTileAndDataNoUpdate(x0 + 3, by + 3, z0 + 1, brick, 0);
	// hole in the floor of the 2nd level over the 3 steps (head room for the jumps)
	level->setTileAndDataNoUpdate(x0 + 6, by + 4, z0 + 1, 0, 0);
	level->setTileAndDataNoUpdate(x0 + 5, by + 4, z0 + 1, 0, 0);
	level->setTileAndDataNoUpdate(x0 + 4, by + 4, z0 + 1, 0, 0);

	// light
	const int glow = Tile::lightGem->id;
	level->setTileAndDataNoUpdate(x0 + 2, by + 4, z0 + 5, glow, 0);
	level->setTileAndDataNoUpdate(x0 + 6, by + 4, z0 + 5, glow, 0);
	level->setTileAndDataNoUpdate(x0 + 2, by + ROOM_HEIGHT - 1, z0 + 3, glow, 0);
	level->setTileAndDataNoUpdate(x0 + 6, by + ROOM_HEIGHT - 1, z0 + 3, glow, 0);

	// the spawner of zombie pigmen on the 2nd level (kind 9, see MobSpawnerTileEntity)
	level->setTileAndDataNoUpdate(x0 + 4, by + 5, z0 + 5, Tile::mobSpawner->id, 9);

	// two chests with the loot of the Nether Reactor, one in each back corner of the 1st level
	const int chestX[2] = { x0 + 1, x0 + ROOM_SIZE - 2 };
	for (int c = 0; c < 2; ++c) {
		const int x = chestX[c], y = by + 1, z = z0 + ROOM_SIZE - 2;
		level->setTileAndDataNoUpdate(x, y, z, Tile::chest->id, Facing::NORTH);
		ChestTileEntity* chest = (ChestTileEntity*) level->getTileEntity(x, y, z);
		level->setDataNoUpdate(x, y, z, Facing::NORTH);	// ChestTile::onPlace picks its own direction
		if (!chest) continue;
		const int rolls = 8 + rnd.nextInt(7);
		for (int r = 0; r < rolls; ++r) {
			ItemInstance item = NetherReactorTileEntity::rollSpawnItem(rnd);
			if (item.id <= 0 || item.count <= 0) continue;
			const int slot = rnd.nextInt(chest->getContainerSize());
			ItemInstance* old = chest->getItem(slot);
			if (old && !old->isNull()) continue;	// the slot is taken, the roll is lost
			chest->setItem(slot, &item);
		}
	}

	// the lights have to be recalculated
	level->updateLight(LightLayer::Block, x0, by, z0, x0 + ROOM_SIZE, by + ROOM_HEIGHT, z0 + ROOM_SIZE);
	return true;
}

// About one of 6 windows of 16x16 blocks gets a room. The window is the area that is guaranteed to be generated.
void NetherLevelSource::placeBrickRoom(int xt, int zt) {
	Random rnd;
	rnd.setSeed(((long) xt * 341873128L + (long) zt * 132897987L) ^ (level->getSeed() * 31L + 7L));
	if (rnd.nextInt(6) != 0) return;
	for (int attempt = 0; attempt < 3; ++attempt) {
		const int x0 = xt * 16 + 8 + rnd.nextInt(16 - ROOM_SIZE + 1);
		const int z0 = zt * 16 + 8 + rnd.nextInt(16 - ROOM_SIZE + 1);
		if (buildBrickRoom(rnd, x0, z0)) return;
	}
}

void NetherLevelSource::postProcess(ChunkSource* parent, int xt, int zt) {
	level->isGeneratingTerrain = true;
	HeavyTile::instaFall = true;

	int xo = xt * 16;
	int zo = zt * 16;

	random.setSeed(level->getSeed());
	int xScale = random.nextInt() / 2 * 2 + 1;
	int zScale = random.nextInt() / 2 * 2 + 1;
	random.setSeed(((xt * xScale) + (zt * zScale)) ^ level->getSeed());

	// Glowstone: pick a spot, then walk down until there is an air block right below the netherrack ceiling.
	int attempts = 6 + random.nextInt(8);
	for (int i = 0; i < attempts; i++) {
		int x = xo + 8 + 1 + random.nextInt(12);
		int z = zo + 8 + 1 + random.nextInt(12);
		int y = 20 + random.nextInt(100);
		for (int k = 0; k < 24 && y > 3; k++, y--) {
			if (level->isEmptyTile(x, y, z) && level->getTile(x, y + 1, z) == Tile::netherrack->id) {
				placeGlowstoneCluster(x, y, z);
				break;
			}
		}
	}

	placeBrickRoom(xt, zt);

	HeavyTile::instaFall = false;
	level->isGeneratingTerrain = false;
}

// Lights the lava sea. The chunks only exist inside the level once the source has returned them,
// so this is done afterwards - and when all neighbours exist, so the light flows over chunk borders.
bool NetherLevelSource::tick() {
	if (pendingLight.empty()) return false;

	std::vector<std::pair<int, int> > work;
	work.swap(pendingLight);

	for (unsigned int i = 0; i < work.size(); ++i) {
		int x0 = work[i].first * 16;
		int z0 = work[i].second * 16;
		level->updateLight(LightLayer::Block, x0, LAVA_LEVEL - 1, z0, x0 + 15, LAVA_LEVEL + 1, z0 + 15);
	}
	while (level->updateLights())
		;
	return false;
}

bool NetherLevelSource::shouldSave() {
	return true;
}

Biome::MobList NetherLevelSource::getMobsAt(const MobCategory& mobCategory, int x, int y, int z) {
	// Only zombie pigmen live here (no cows, sheep or the overworld monsters).
	Biome::MobList list;
	if (&mobCategory == &MobCategory::monster)
		list.push_back(Biome::MobSpawnerData(MobTypes::PigZombie, 20, 2, 4));
	return list;
}

std::string NetherLevelSource::gatherStats() {
	return "NetherLevelSource";
}
