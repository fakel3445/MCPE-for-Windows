#include "MobSpawnerTile.h"
#include "entity/MobSpawnerTileEntity.h"
#include "../Level.h"
#include "../../../locale/I18n.h"
#include <stdio.h>
#include "../material/Material.h"
#include "../../entity/player/Player.h"
#include "../../entity/player/Inventory.h"
#include "../../item/ItemInstance.h"
#include "../../item/Item.h"

MobSpawnerTile::MobSpawnerTile(int id, int tex)
:	super(id, tex, Material::metal)
{
}

TileEntity* MobSpawnerTile::newTileEntity() {
	return TileEntityFactory::createTileEntity(TileEntityType::MobSpawner);
}

std::string MobSpawnerTile::describe(int kind, int boost) {
	char key[32];
	sprintf(key, "spawner.mob%d", kind);
	char num[16];
	sprintf(num, "%d", 1 + boost);
	return I18n::get("spawner.title") + " " + I18n::get(key) + ", " + I18n::get("spawner.speed") + " x" + num;
}

bool MobSpawnerTile::use(Level* level, int x, int y, int z, Player* player) {
	ItemInstance* item = player->inventory->getSelected();
	int kind = item? MobSpawnerTileEntity::kindForItem(*item) : 0;
	int current = level->getData(x, y, z);
	MobSpawnerTileEntity* te = (MobSpawnerTileEntity*) level->getTileEntity(x, y, z);

	if (kind == 0) {
		if (item) return false;            // a block/tool in hand: act like a normal block
		if (level->isClientSide) return false; // empty hand: the host tells the player what is inside
		if (current == 0) player->displayClientMessage(I18n::get("spawner.empty"));
		else player->displayClientMessage(describe(current, te? te->boost : 0));
		return true;
	}
	if (level->isClientSide) return true;  // the host does the work

	if (current == kind) {
		if (!te || te->boost >= MobSpawnerTileEntity::MAX_BOOST) {
			player->displayClientMessage(describe(current, te? te->boost : 0));
			return true;
		}
		++te->boost;
	} else {
		level->setData(x, y, z, kind);
		if (te) te->boost = 0;
	}
	if (!player->abilities.instabuild) {
		// Only take one item. A stack that gets empty is removed by the caller
		// (Minecraft::handleBuildAction checks 'item->count <= 0' after the use): clearing the slot here as well
		// freed the ItemInstance under the caller's hands and crashed the game on the last item of a stack.
		--item->count;
	}
	player->displayClientMessage(describe(kind, te? te->boost : 0));
	return true;
}
