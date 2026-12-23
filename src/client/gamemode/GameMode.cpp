#include "../Stats.h"
#include "GameMode.h"
#include "../Minecraft.h"
#include "../../network/packet/UseItemPacket.h"
#include "../../network/packet/PlayerActionPacket.h"
#include "../../world/level/Level.h"
#include "../../world/item/ItemInstance.h"
#include "../player/LocalPlayer.h"
#ifndef STANDALONE_SERVER
#include "../sound/SoundEngine.h"
#include "../particle/ParticleEngine.h"
#endif
#include "../../network/RakNetInstance.h"
#include "../../network/packet/RemoveBlockPacket.h"
#ifndef STANDALONE_SERVER
#include "../renderer/LevelRenderer.h"
#endif
#include "../../world/level/material/Material.h"
#include "../../world/entity/player/Inventory.h"
#include <vector>
#include <cstdlib>

// --- placements of a LAN guest that the host has not confirmed yet ------------------------------
// The guest places a block on its own copy of the world and uses up the item right away. If the
// host refuses (a mob or player stands there, its world differs, ...) it sends the real block
// back. Then the item must go back to the guest, otherwise it is lost for nothing.
struct PendingPlacement { int x, y, z, tile, itemId, aux; long time; };
static std::vector<PendingPlacement> g_pendingPlacements;

void gm_forgetPlacement(int x, int y, int z) {
	for (unsigned int i = 0; i < g_pendingPlacements.size(); ++i)
		if (g_pendingPlacements[i].x == x && g_pendingPlacements[i].y == y && g_pendingPlacements[i].z == z) {
			g_pendingPlacements.erase(g_pendingPlacements.begin() + i);
			return;
		}
}

void gm_clearPlacements() { g_pendingPlacements.clear(); }

void gm_hostBlock(Minecraft* mc, int x, int y, int z, int tile) {
	if (g_pendingPlacements.empty() || !mc->level || !mc->player) return;
	long now = mc->level->getTime();
	for (unsigned int i = 0; i < g_pendingPlacements.size(); ) {
		PendingPlacement& e = g_pendingPlacements[i];
		if (std::labs(now - e.time) > 100) { g_pendingPlacements.erase(g_pendingPlacements.begin() + i); continue; }
		if (e.x == x && e.y == y && e.z == z) {
			if (e.tile != tile) {
				// the host did not accept it: give the item back
				mc->player->inventory->add(new ItemInstance(e.itemId, 1, e.aux));
			}
			g_pendingPlacements.erase(g_pendingPlacements.begin() + i);
			continue;
		}
		++i;
	}
}

GameMode::GameMode( Minecraft* minecraft)
:	minecraft(minecraft),
	destroyProgress(0),
	oDestroyProgress(0),
	destroyTicks(0),
	destroyDelay(0)
{
}

/*virtual*/
Player* GameMode::createPlayer(Level* level) {
    return new LocalPlayer(minecraft, level, minecraft->user, level->dimension->id, isCreativeType());
}

/*virtual*/
void GameMode::interact(Player* player, Entity* entity) {
    player->interact(entity);
}

/*virtual*/
void GameMode::attack(Player* player, Entity* entity) {
	if (minecraft->level->adventureSettings.noPvP && entity->isPlayer())
		return;
	if (minecraft->level->adventureSettings.noPvM && entity->isMob())
		return;
    player->attack(entity);
}

/* virtual */
void GameMode::startDestroyBlock( int x, int y, int z, int face ) {
	if(minecraft->player->getCarriedItem() != NULL && minecraft->player->getCarriedItem()->id == Item::bow->id)
		return;
	destroyBlock(x, y, z, face);
}

/*virtual*/
bool GameMode::destroyBlock(int x, int y, int z, int face) {
    Level* level = minecraft->level;
    Tile* oldTile = Tile::tiles[level->getTile(x, y, z)];
	if (!oldTile)
		return false;

    if (level->adventureSettings.immutableWorld) {
        if (oldTile != (Tile*)Tile::leaves
         && oldTile->material != Material::plant) {
             return false;
        }
    }
#ifndef STANDALONE_SERVER
	minecraft->particleEngine->destroy(x, y, z);
#endif
	int data = level->getData(x, y, z);
    bool changed = level->setTile(x, y, z, 0);
    if (changed) {
        gm_forgetPlacement(x, y, z);
        ++Stats::blocksBroken;
#ifndef STANDALONE_SERVER
        minecraft->soundEngine->play(oldTile->soundType->getBreakSound(), x + 0.5f, y + 0.5f, z + 0.5f, (oldTile->soundType->getVolume() + 1) / 2, oldTile->soundType->getPitch() * 0.8f);
#endif
        oldTile->destroy(level, x, y, z, data);
		if (minecraft->options.destroyVibration) minecraft->platform()->vibrate(24);

		if (minecraft->isOnline()) {
			RemoveBlockPacket packet(minecraft->player, x, y, z);
			minecraft->raknetInstance->send(packet);
		}
	}
    return changed;
}
/*virtual*/
bool GameMode::useItemOn(Player* player, Level* level, ItemInstance* item, int x, int y, int z, int face, const Vec3& hit) {
	float clickX = hit.x - x;
	float clickY = hit.y - y;
	float clickZ = hit.z - z;
	// the host handles guests with the item from their packet; only our own player falls back to the hand
	if (item == NULL && player == minecraft->player) item = player->inventory->getSelected();
	if(level->isClientSide) {
		UseItemPacket packet(x, y, z, face, item, player->entityId, clickX, clickY, clickZ);
		minecraft->raknetInstance->send(packet);
	}
    int t = level->getTile(x, y, z);
	if (t == Tile::invisible_bedrock->id) return false;
    if (t > 0 && Tile::tiles[t]->use(level, x, y, z, player))
		return true;

	if (item == NULL) return false;
	if(isCreativeType()) {
		int aux = item->getAuxValue();
		int count = item->count;
		bool success = item->useOn(player, level, x, y, z, face, clickX, clickY, clickZ);
		if (success && item->id > 0 && item->id < 256) ++Stats::blocksPlaced;
		item->setAuxValue(aux);
		item->count = count;
		return success;
	} else {
		int tileItem = (item->id > 0 && item->id < 256);
		static const int FX[6] = {0, 0, 0, 0, -1, 1}, FY[6] = {-1, 1, 0, 0, 0, 0}, FZ[6] = {0, 0, -1, 1, 0, 0};
		int bx = x, by = y, bz = z;
		if (face >= 0 && face < 6) { bx += FX[face]; by += FY[face]; bz += FZ[face]; }
		int oldA = level->getTile(x, y, z), oldB = level->getTile(bx, by, bz);
		int before = item->count, itemId = item->id, aux = item->getAuxValue();
		bool success = item->useOn(player, level, x, y, z, face, clickX, clickY, clickZ);
		if (success && tileItem) ++Stats::blocksPlaced;
		if (success && level->isClientSide && item->count < before) {
			int nowA = level->getTile(x, y, z), nowB = level->getTile(bx, by, bz);
			PendingPlacement e;
			e.itemId = itemId; e.aux = aux; e.time = level->getTime();
			bool ok = false;
			if (nowB != oldB) { e.x = bx; e.y = by; e.z = bz; e.tile = nowB; ok = true; }
			else if (nowA != oldA) { e.x = x; e.y = y; e.z = z; e.tile = nowA; ok = true; }
			if (ok) {
				gm_forgetPlacement(e.x, e.y, e.z);
				if (g_pendingPlacements.size() > 32) g_pendingPlacements.erase(g_pendingPlacements.begin());
				g_pendingPlacements.push_back(e);
			}
		}
		return success;
	}
}

bool GameMode::useItem( Player* player, Level* level, ItemInstance* item ) {
	int oldCount = item->count;

	ItemInstance* itemInstance = item->use(level, player);
	if(level->isClientSide) {
		UseItemPacket packet(item, player->entityId, player->aimDirection);
		minecraft->raknetInstance->send(packet);
	}
	if (itemInstance != item || (itemInstance != NULL && itemInstance->count != oldCount)) {
	    //player.inventory.items[player.inventory.selected] = itemInstance;
	    //if (itemInstance.count == 0) {
	    //    player.inventory.items[player.inventory.selected] = NULL;
	    //}
	    return true;
	}
	return false;
}

ItemInstance* GameMode::handleInventoryMouseClick( int containerId, int slotNum, int buttonNum, Player* player ) {
	//return player.containerMenu.clicked(slotNum, buttonNum, player);
	return NULL;
}

void GameMode::handleCloseInventory( int containerId, Player* player ) {
	//player.containerMenu.removed(player);
	//player.containerMenu = player.inventoryMenu;
}

float GameMode::getPickRange() {
	return 5.0f;
}

void GameMode::initPlayer( Player* player ) {
	initAbilities(player->abilities);
}

void GameMode::releaseUsingItem(Player* player){
	if(minecraft->level->isClientSide) {
		PlayerActionPacket packet(PlayerActionPacket::RELEASE_USE_ITEM,  0, 0, 0, 0, player->entityId);
		minecraft->raknetInstance->send(packet);
	}
	player->releaseUsingItem();
}

void GameMode::tick() {
	oDestroyProgress = destroyProgress;
}

void GameMode::render( float a ) {
#ifndef STANDALONE_SERVER
	if (destroyProgress <= 0) {
		minecraft->gui.progress = 0;
		minecraft->levelRenderer->destroyProgress = 0;
	} else {
		float dp = oDestroyProgress + (destroyProgress - oDestroyProgress) * a;
		minecraft->gui.progress = dp;
		minecraft->levelRenderer->destroyProgress = dp;
	}
#endif
}
