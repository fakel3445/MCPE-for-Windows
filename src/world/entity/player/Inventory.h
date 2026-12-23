#ifndef NET_MINECRAFT_WORLD_ENTITY_PLAYER__JInventory_H__
#define NET_MINECRAFT_WORLD_ENTITY_PLAYER__JInventory_H__

//package net.minecraft.world.entity.player;

#include "../../inventory/FillingContainer.h"
#include <vector>

class Tile;
class Entity;
class Player;
class ListTag;
class CompoundTag;

class Inventory: public FillingContainer
{
	typedef FillingContainer super;
public:
	static const int INVENTORY_SIZE_DEMO = 27;
	static const int MAX_SELECTION_SIZE = 9; // Including "More..." right now
	static const int POP_TIME_DURATION = 5;

    Inventory(Player* player, bool creativeMode);
	~Inventory();

	void clearInventoryWithDefault();
	bool isCreative() const { return _isCreative; }
	void switchMode(bool creative);
	//
	// Selection slots
	//
	void			selectSlot(int slot);
    ItemInstance*	getSelected();
    
	static int		getSelectionSize();
	// Special for this "selection based" inventory
	bool			moveToSelectionSlot(int selectionSlot, int inventorySlot, bool propagate);
	bool			moveToSelectedSlot(int inventorySlot, bool propagate);
	bool			moveToEmptySelectionSlot(int inventorySlot);

	bool			removeItem(const ItemInstance* samePtr);

	void			doDrop(ItemInstance* item, bool randomly);
	bool			stillValid(Player* player);
	bool			add(ItemInstance* item);

	int				getAttackDamage(Entity* entity);
	float			getDestroySpeed(Tile* tile);
	bool			canDestroy(Tile* tile);

	// Creative inventory tabs (only when the creative inventory has been set up with them)
	enum { TAB_BLOCKS = 0, TAB_DECOR, TAB_MECHANISMS, TAB_TOOLS, TAB_MATERIALS, TAB_COUNT };
	bool			hasCreativeTabs() const { return !creativeTabOfSlot.empty(); }
	void			getCreativeTabSlots(int tab, std::vector<int>& out) const;
	static const char* getCreativeTabKey(int tab);
	static ItemInstance getCreativeTabIcon(int tab);
	int				addCreative(int tab, ItemInstance* item);
	// Creative only: puts the item into the selected hotbar slot (uses the matching palette entry, adds one if there is none)
	bool			giveCreative(const ItemInstance& item);
private:
	void			setupDefault();
	void			setupCreativeItems(int* Sel);
	std::vector<int> creativeTabOfSlot;
public:
	//ItemList armor;

    int selected;
	ListTag* survivalStash;
    Player* player;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_PLAYER__JInventory_H__*/
