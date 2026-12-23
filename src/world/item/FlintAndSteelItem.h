#ifndef NET_MINECRAFT_WORLD_ITEM__FlintAndSteelItem_H__
#define NET_MINECRAFT_WORLD_ITEM__FlintAndSteelItem_H__

//package net.minecraft.world.item;

#include "Item.h"
#include "../level/Level.h"
#include "../level/tile/Tile.h"
#include "../level/tile/PortalTile.h"
#include "../level/tile/FireTile.h"
#include "../entity/player/Player.h"

class FlintAndSteelItem: public Item
{
    typedef Item super;
public:
    FlintAndSteelItem(int id)
    :   super(id)
    {
		setMaxStackSize(1);
		setMaxDamage(64);
    }

    // Lights a Nether portal if the clicked spot is inside an obsidian frame, otherwise it puts a fire block
    // into the free spot next to the clicked face (the fire then spreads to everything that burns).
    bool useOn(ItemInstance* instance, Player* player, Level* level, int x, int y, int z, int face, float clickX, float clickY, float clickZ) {
        if (level->isClientSide) return false;
        if (face == 0) y--;
        if (face == 1) y++;
        if (face == 2) z--;
        if (face == 3) z++;
        if (face == 4) x--;
        if (face == 5) x++;

        if (level->getTile(x, y, z) != 0) return false;

        if (PortalTile::trySpawnPortal(level, x, y, z)) {
            level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "random.click", 1.0f, 0.6f);
            instance->hurt(1);
            return true;
        }

        // a fire needs something to stand on or something to cling to
        if (!Tile::fire->mayPlace(level, x, y, z, (unsigned char) face)) return false;

        level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "random.click", 1.0f, level->random.nextFloat() * 0.4f + 0.8f);
        level->setTile(x, y, z, ((Tile*)Tile::fire)->id);
        instance->hurt(1);
        return true;
    }
};

#endif /*NET_MINECRAFT_WORLD_ITEM__FlintAndSteelItem_H__*/
