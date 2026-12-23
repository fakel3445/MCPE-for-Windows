#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE_ENTITY__MobSpawnerTileEntity_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE_ENTITY__MobSpawnerTileEntity_H__

#include "TileEntity.h"

class ItemInstance;
class Mob;

class MobSpawnerTileEntity: public TileEntity
{
	typedef TileEntity super;
public:
	MobSpawnerTileEntity();
	~MobSpawnerTileEntity();

	bool save(CompoundTag* tag);
	void load(CompoundTag* tag);

	static const int MAX_BOOST = 8;
	int boost;            // 0..MAX_BOOST, each fed item makes it faster
	Mob* displayMob;      // client only: the little mob shown in the cage
	int displayKind;

	bool shouldSave() { return true; }
	void tick();

	// 1 zombie(feather) 2 spider(string) 3 skeleton(arrow) 4 creeper(gunpowder)
	// 5 pig(raw pork) 6 chicken(raw chicken) 7 cow(raw beef) 8 sheep(white wool)
	// 9 zombie pigman (no item for it: it is placed by the generator of the Nether)
	static int kindForItem(const ItemInstance& item);
	static int mobTypeFor(int kind);
private:
	int delay;
};

#endif
