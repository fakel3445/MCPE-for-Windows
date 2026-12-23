#ifndef NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__NetherLevelSource_H__
#define NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__NetherLevelSource_H__

//
// Terrain generator of the Nether (test version).
//
// Port of the idea of the classic HellRandomLevelSource: a solid block of netherrack that is cut by
// 3D noise into huge caverns ("voids"), a lava sea below y=32, bedrock floor and ceiling,
// patches of gravel / soul sand along the lava shore and glowstone clusters hanging from the ceiling.
//
// Here and there a two-storey room of nether brick (9x9, see buildBrickRoom) stands in the caverns:
// two chests with the loot of the old Nether Reactor on the ground floor and a zombie pigman spawner upstairs.
//

#include <map>
#include <string>
#include <vector>
#include <utility>
#include "../chunk/ChunkSource.h"
#include "synth/PerlinNoise.h"
#include "../../../util/Random.h"

class Level;
class LevelChunk;

class NetherLevelSource: public ChunkSource
{
public:
	NetherLevelSource(Level* level, long seed);
	~NetherLevelSource();

	bool hasChunk(int x, int z);
	LevelChunk* create(int x, int z);
	LevelChunk* getChunk(int x, int z);
	void postProcess(ChunkSource* parent, int x, int z);
	bool tick();
	bool shouldSave();
	Biome::MobList getMobsAt(const MobCategory& mobCategory, int x, int y, int z);
	std::string gatherStats();

	static const int LAVA_LEVEL = 32;	// everything below this height that is not rock is lava

private:
	void prepareHeights(int xOffs, int zOffs, unsigned char* blocks);
	void buildSurfaces(int xOffs, int zOffs, unsigned char* blocks);
	float* getHeights(float* buffer, int x, int y, int z, int xSize, int ySize, int zSize);
	void placeGlowstoneCluster(int x, int y, int z);
	void placeBrickRoom(int xt, int zt);
	bool buildBrickRoom(Random& rnd, int x0, int z0);

	typedef std::map<int, LevelChunk*> ChunkMap;
	ChunkMap chunkMap;
	std::vector<std::pair<int, int> > pendingLight;	// chunks whose lava sea still has to be lit

	Level* level;
	Random random;
	PerlinNoise lperlinNoise1;
	PerlinNoise lperlinNoise2;
	PerlinNoise perlinNoise1;
	PerlinNoise perlinNoise2;
	PerlinNoise perlinNoise3;

	float* buffer;
	float* pnr;
	float* ar;
	float* br;
	float sandBuffer[16 * 16];
	float gravelBuffer[16 * 16];
	float depthBuffer[16 * 16];
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__NetherLevelSource_H__*/
