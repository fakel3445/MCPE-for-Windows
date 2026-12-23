#include "Inventory.h"
#include "../../level/material/Material.h"
#include "../../level/tile/QuartzBlockTile.h"
#include "../../level/tile/TreeTile.h"
#include "../../level/tile/StoneSlabTile.h"
#include "../../item/DyePowderItem.h"
#include "../../item/crafting/Recipe.h"
#include "../../../nbt/CompoundTag.h"
#include "../../item/CoalItem.h"
#include "../../level/tile/SandStoneTile.h"
#include "../../level/tile/NetherReactor.h"

Inventory::Inventory( Player* player, bool creativeMode )
:   super(	36 + Inventory::MAX_SELECTION_SIZE,
			MAX_SELECTION_SIZE,
			ContainerType::INVENTORY,
			creativeMode),
	player(player),
	selected(0),
	survivalStash(NULL)
{
	setupDefault();
	compressLinkedSlotList(0);
}

void Inventory::switchMode(bool creative) {
	if (creative == _isCreative) return;
	if (creative) {
		delete survivalStash;
		survivalStash = save(new ListTag());
		_isCreative = true;
		clearInventoryWithDefault();
	} else {
		_isCreative = false;
		creativeTabOfSlot.clear();
		clearInventory();
		if (survivalStash) { load(survivalStash); delete survivalStash; survivalStash = NULL; }
		else setupDefault();
	}
	selected = 0;
	compressLinkedSlotList(0);
}

Inventory::~Inventory() {
	delete survivalStash;
}

ItemInstance* Inventory::getSelected() {
	return getLinked(selected);
}

void Inventory::selectSlot( int slot ) {
	if (slot < MAX_SELECTION_SIZE && slot >= 0)
		selected = slot;
}

bool Inventory::moveToSelectedSlot( int inventorySlot, bool propagate ) {
	return linkSlot(selected, inventorySlot, propagate);
}

int Inventory::getSelectionSize() {
	return MAX_SELECTION_SIZE;
}

void Inventory::setupDefault() {
	clearInventory();
	creativeTabOfSlot.clear();
	int Sel[MAX_SELECTION_SIZE] = {0};

#ifdef DEMO_MODE
	if (_isCreative) {
		Sel[0] = addItem(new ItemInstance(Item::shovel_stone));
		addItem(new ItemInstance(Item::pickAxe_stone));
		addItem(new ItemInstance(Item::hatchet_stone));
		addItem(new ItemInstance((Item*)Item::shears));
		addItem(new ItemInstance(Tile::ladder));
		Sel[3] = addItem(new ItemInstance(Tile::torch));
		addItem(new ItemInstance(Item::door_wood));

		Sel[4] = addItem(new ItemInstance(Tile::stoneBrick));
		Sel[5] = addItem(new ItemInstance(Tile::wood));
		Sel[2] = addItem(new ItemInstance(Tile::redBrick));
		Sel[1] = addItem(new ItemInstance(Tile::dirt));
		addItem(new ItemInstance(Tile::sandStone));
		addItem(new ItemInstance(Tile::gravel));
		addItem(new ItemInstance(Tile::rock));
		addItem(new ItemInstance(Tile::sand));
		//addItem(new ItemInstance(Tile::clay));

		addItem(new ItemInstance(Tile::cloth, 1, 15));
		addItem(new ItemInstance(Tile::cloth, 1, 14));
		addItem(new ItemInstance(Tile::cloth, 1, 13));
		Sel[7] = addItem(new ItemInstance(Tile::cloth, 1, 12));
		addItem(new ItemInstance(Tile::cloth, 1, 11));
		addItem(new ItemInstance(Tile::cloth, 1, 10));
		Sel[8] = addItem(new ItemInstance(Tile::cloth, 1, 9));
		addItem(new ItemInstance(Tile::cloth, 1, 8));
		Sel[6] = addItem(new ItemInstance(Tile::glass));
		addItem(new ItemInstance(Tile::thinGlass));
		addItem(new ItemInstance(Tile::stairs_stone));
        addItem(new ItemInstance(Tile::bookshelf));
        addItem(new ItemInstance(Tile::workBench));
		addItem(new ItemInstance(Tile::chest));
		addItem(new ItemInstance(Tile::furnace));

		addItem(new ItemInstance(((Tile*)Tile::flower)));
		addItem(new ItemInstance(Tile::cactus));

		//
		// Those below are inactive due to demo
		//
		addItem(new ItemInstance(Item::sword_stone));
		addItem(new ItemInstance(Tile::treeTrunk, 1, 0));
		addItem(new ItemInstance(Tile::treeTrunk, 1, 1));
		addItem(new ItemInstance(Tile::treeTrunk, 1, 2));
		addItem(new ItemInstance(Tile::fence));
		addItem(new ItemInstance(Tile::fenceGate));
		addItem(new ItemInstance(Item::reeds));
		addItem(new ItemInstance(((Tile*)Tile::rose)));
		addItem(new ItemInstance(((Tile*)Tile::mushroom2)));
		addItem(new ItemInstance(((Tile*)Tile::mushroom1)));
		addItem(new ItemInstance(Tile::cloth, 1, 7));
		addItem(new ItemInstance(Tile::cloth, 1, 6));
		addItem(new ItemInstance(Tile::cloth, 1, 5));
		addItem(new ItemInstance(Tile::cloth, 1, 4));
		addItem(new ItemInstance(Tile::cloth, 1, 3));
		addItem(new ItemInstance(Tile::stairs_wood));
		addItem(new ItemInstance(Tile::goldBlock));
		addItem(new ItemInstance(Tile::ironBlock));
		addItem(new ItemInstance(Tile::emeraldBlock));
		addItem(new ItemInstance(Tile::lapisBlock));
		addItem(new ItemInstance(Tile::obsidian));
		addItem(new ItemInstance((Tile*)Tile::leaves, 1, 0));
		addItem(new ItemInstance((Tile*)Tile::leaves, 1, 1));
		addItem(new ItemInstance((Tile*)Tile::leaves, 1, 2));
		addItem(new ItemInstance(Tile::stoneSlabHalf));
	} else {
		// Survival: start with an empty inventory
	}
#else
	if (_isCreative) {
		setupCreativeItems(Sel);
	} else {
		// Survival: start with an empty inventory
	}
#endif

	for (unsigned int i = 0; i < items.size(); ++i) {
		ItemInstance* item = items[i];

		if (i < MAX_SELECTION_SIZE) {
			if (item)
				LOGE("Error: Should not have items on slot %i\n", i);

			items[i] = NULL;
			continue;
		}

		if (item && _isCreative)
			item->count = (item->getMaxStackSize() > 1) ? 5 : 1;
	}

	for (int i = 0; i < MAX_SELECTION_SIZE; ++i) {
		linkedSlots[i] = LinkedSlot(Sel[i]);
	}

	//LOGI("Inventory has %d items\n", (int)items.size());
}

// ---------------------------------------------------------------------------------------------
// The creative inventory: every item the game really has, sorted into tabs.
// Left out on purpose: bedrock, water, lava, fire, crops/stems, farmland, lit furnaces and ores, the "off" redstone
// torch and repeater blocks, door/sign/bed/dust tiles (their items are here), the "update game" and reserved
// blocks, invisible bedrock, glowing obsidian, carried blocks, music discs (no audio) and the debug wand.
// ---------------------------------------------------------------------------------------------
int Inventory::addCreative(int tab, ItemInstance* item) {
	int slot = addItem(item);
	if ((int)creativeTabOfSlot.size() <= slot) creativeTabOfSlot.resize(slot + 1, -1);
	creativeTabOfSlot[slot] = tab;
	return slot;
}

bool Inventory::giveCreative(const ItemInstance& item) {
	if (!_isCreative || item.isNull() || item.id <= 0) return false;
	int slot = getSlot(item.id, item.getAuxValue());
	if (slot < 0) {
		ItemInstance* copy = new ItemInstance(item);
		copy->count = 1;
		slot = addItem(copy);
	}
	return moveToSelectedSlot(slot, true);
}

void Inventory::getCreativeTabSlots(int tab, std::vector<int>& out) const {
	out.clear();
	for (unsigned int i = 0; i < creativeTabOfSlot.size(); ++i)
		if (creativeTabOfSlot[i] == tab && i >= (unsigned int)MAX_SELECTION_SIZE && i < items.size() && items[i])
			out.push_back((int)i);
}

const char* Inventory::getCreativeTabKey(int tab) {
	switch (tab) {
	case TAB_BLOCKS:     return "creative.tab.blocks";
	case TAB_DECOR:      return "creative.tab.decor";
	case TAB_MECHANISMS: return "creative.tab.mechanisms";
	case TAB_TOOLS:      return "creative.tab.tools";
	case TAB_MATERIALS:  return "creative.tab.materials";
	}
	return "";
}

ItemInstance Inventory::getCreativeTabIcon(int tab) {
	switch (tab) {
	case TAB_BLOCKS:     return ItemInstance(Tile::redBrick);
	case TAB_DECOR:      return ItemInstance((Tile*)Tile::rose);
	case TAB_MECHANISMS: return ItemInstance(Item::redStone);
	case TAB_TOOLS:      return ItemInstance(Item::pickAxe_iron);
	case TAB_MATERIALS:  return ItemInstance(Item::apple);
	}
	return ItemInstance();
}

#define ADD(tab, ...) addCreative(tab, new ItemInstance(__VA_ARGS__))

void Inventory::setupCreativeItems(int* Sel) {
	creativeTabOfSlot.clear();
	const int B = TAB_BLOCKS, D = TAB_DECOR, M = TAB_MECHANISMS, T = TAB_TOOLS, F = TAB_MATERIALS;

	// ===== Blocks
#ifdef RPI
	Sel[3] = ADD(B, Tile::rock);
#else
	Sel[0] = ADD(B, Tile::rock);
#endif
	Sel[4] = ADD(B, Tile::dirt);
	ADD(B, Tile::grass);
	Sel[1] = ADD(B, Tile::stoneBrick);
	ADD(B, Tile::stoneBrickSmooth, 1, 0);
	ADD(B, Tile::stoneBrickSmooth, 1, 1);
	ADD(B, Tile::stoneBrickSmooth, 1, 2);
	ADD(B, Tile::mossStone);
	Sel[5] = ADD(B, Tile::wood);
	Sel[2] = ADD(B, Tile::redBrick);
	ADD(B, Tile::clay);
	ADD(B, Tile::sandStone, 1, 0);
	ADD(B, Tile::sandStone, 1, 1);
	ADD(B, Tile::sandStone, 1, 2);
	ADD(B, Tile::sand);
	ADD(B, Tile::gravel);
	Sel[7] = ADD(B, Tile::treeTrunk, 1, 0);
	ADD(B, Tile::treeTrunk, 1, 1);
	ADD(B, Tile::treeTrunk, 1, 2);
	ADD(B, Tile::netherBrick);
	ADD(B, Tile::netherrack);
	ADD(B, Tile::hellSand);
	ADD(B, Tile::obsidian);
	ADD(B, Tile::snow);
	ADD(B, Tile::ice);
	ADD(B, Tile::sponge);
	ADD(B, Tile::glass);
	ADD(B, Tile::thinGlass);
	ADD(B, Tile::lightGem);
	ADD(B, Tile::stairs_stone);
	ADD(B, Tile::stairs_wood);
	Sel[6] = ADD(B, Tile::stairs_brick);
	ADD(B, Tile::stairs_sandStone);
	ADD(B, Tile::stairs_stoneBrickSmooth);
	ADD(B, Tile::stairs_netherBricks);
	ADD(B, Tile::stairs_quartz);
	ADD(B, Tile::stoneSlabHalf, 1, StoneSlabTile::STONE_SLAB);
	ADD(B, Tile::stoneSlabHalf, 1, StoneSlabTile::COBBLESTONE_SLAB);
	ADD(B, Tile::stoneSlabHalf, 1, StoneSlabTile::WOOD_SLAB);
	ADD(B, Tile::stoneSlabHalf, 1, StoneSlabTile::BRICK_SLAB);
	ADD(B, Tile::stoneSlabHalf, 1, StoneSlabTile::SAND_SLAB);
	ADD(B, Tile::stoneSlabHalf, 1, StoneSlabTile::SMOOTHBRICK_SLAB);
	ADD(B, Tile::quartzBlock, 1, QuartzBlockTile::TYPE_DEFAULT);
	ADD(B, Tile::quartzBlock, 1, QuartzBlockTile::TYPE_LINES);
	ADD(B, Tile::quartzBlock, 1, QuartzBlockTile::TYPE_CHISELED);
	ADD(B, Tile::coalOre);
	ADD(B, Tile::ironOre);
	ADD(B, Tile::goldOre);
	ADD(B, Tile::emeraldOre);
	ADD(B, Tile::lapisOre);
	ADD(B, Tile::redStoneOre);
	ADD(B, Tile::goldBlock);
	ADD(B, Tile::ironBlock);
	ADD(B, Tile::emeraldBlock);
	ADD(B, Tile::lapisBlock);
	if (NetherReactor::isEnabled()) ADD(B, Tile::netherReactor);		// only after /old_nether
	ADD(B, Tile::mobSpawner);

	// ===== Nature and decoration
	ADD(D, ((Tile*)Tile::flower));
	ADD(D, ((Tile*)Tile::rose));
	ADD(D, ((Tile*)Tile::mushroom1));
	ADD(D, ((Tile*)Tile::mushroom2));
	ADD(D, Tile::tallgrass, 1, 1);
	ADD(D, Tile::tallgrass, 1, 3);
	ADD(D, Tile::tallgrass, 1, 0);
	ADD(D, Tile::web);
	Sel[8] = ADD(D, Tile::sapling, 1, 0);
	ADD(D, Tile::sapling, 1, 1);
	ADD(D, Tile::sapling, 1, 2);
	ADD(D, (Tile*)Tile::leaves, 1, 0);
	ADD(D, (Tile*)Tile::leaves, 1, 1);
	ADD(D, (Tile*)Tile::leaves, 1, 2);
	ADD(D, Tile::cactus);
	ADD(D, Item::reeds);
	ADD(D, Tile::melon);
	ADD(D, Tile::pumpkin);
	ADD(D, Tile::litPumpkin);
	{
		static const int woolOrder[16] = { 0, 7, 6, 5, 4, 3, 2, 1, 15, 14, 13, 12, 11, 10, 9, 8 };
		for (int i = 0; i < 16; ++i) ADD(D, Tile::cloth, 1, woolOrder[i]);
	}
#ifdef RPI
	ADD(D, Tile::torch);
#else
	Sel[3] = ADD(D, Tile::torch);
#endif
	ADD(D, Tile::ladder);
	ADD(D, Tile::fence);
	ADD(D, Item::bed);
	ADD(D, Tile::bookshelf);
	ADD(D, Item::painting);
	ADD(D, Item::sign);
	ADD(D, Tile::workBench);
	ADD(D, Tile::stonecutterBench);
	ADD(D, Tile::chest);
	ADD(D, Tile::furnace);

	// ===== Mechanisms and transport
	ADD(M, Item::redStone);
	ADD(M, Tile::notGate_on);
	ADD(M, Item::diode);
	ADD(M, Tile::lever);
	ADD(M, Tile::button);
	ADD(M, Tile::pressurePlate_stone);
	ADD(M, Tile::pressurePlate_wood);
	ADD(M, Item::door_wood);
	ADD(M, Item::door_iron);
	ADD(M, Tile::trapdoor);
	ADD(M, Tile::fenceGate);
	ADD(M, Tile::tnt);
	ADD(M, Tile::rail);
	ADD(M, Tile::goldenRail);
	ADD(M, Tile::detectorRail);
	ADD(M, Item::minecart);
	ADD(M, Item::minecart_chest);
	ADD(M, Item::minecart_furnace);
	ADD(M, Item::boat);
	ADD(M, Item::saddle);

	// ===== Tools, weapons and armor
	ADD(T, Item::sword_wood);   ADD(T, Item::shovel_wood);   ADD(T, Item::pickAxe_wood);   ADD(T, Item::hatchet_wood);   ADD(T, Item::hoe_wood);
	ADD(T, Item::sword_stone);  ADD(T, Item::shovel_stone);  ADD(T, Item::pickAxe_stone);  ADD(T, Item::hatchet_stone);  ADD(T, Item::hoe_stone);
#ifdef RPI
	Sel[0] = ADD(T, Item::sword_iron);
#else
	ADD(T, Item::sword_iron);
#endif
	ADD(T, Item::shovel_iron);  ADD(T, Item::pickAxe_iron);  ADD(T, Item::hatchet_iron);  ADD(T, Item::hoe_iron);
	ADD(T, Item::sword_gold);   ADD(T, Item::shovel_gold);   ADD(T, Item::pickAxe_gold);   ADD(T, Item::hatchet_gold);   ADD(T, Item::hoe_gold);
	ADD(T, Item::sword_emerald);ADD(T, Item::shovel_emerald);ADD(T, Item::pickAxe_emerald);ADD(T, Item::hatchet_emerald);ADD(T, Item::hoe_emerald);
	ADD(T, Item::bow);
	ADD(T, Item::arrow);
	ADD(T, Item::fishingRod);
	ADD(T, (Item*)Item::shears);
	ADD(T, Item::flintAndSteel);
	ADD(T, Item::compass);
	ADD(T, Item::clock);
	ADD(T, Item::camera);
	ADD(T, Item::portfolio);
	ADD(T, Item::bucket_empty);
	ADD(T, Item::bucket_water);
	ADD(T, Item::bucket_lava);
	ADD(T, Item::milk);
	ADD(T, Item::helmet_cloth);   ADD(T, Item::chestplate_cloth);   ADD(T, Item::leggings_cloth);   ADD(T, Item::boots_cloth);
	ADD(T, Item::helmet_chain);   ADD(T, Item::chestplate_chain);   ADD(T, Item::leggings_chain);   ADD(T, Item::boots_chain);
	ADD(T, Item::helmet_iron);    ADD(T, Item::chestplate_iron);    ADD(T, Item::leggings_iron);    ADD(T, Item::boots_iron);
	ADD(T, Item::helmet_gold);    ADD(T, Item::chestplate_gold);    ADD(T, Item::leggings_gold);    ADD(T, Item::boots_gold);
	ADD(T, Item::helmet_diamond); ADD(T, Item::chestplate_diamond); ADD(T, Item::leggings_diamond); ADD(T, Item::boots_diamond);

	// ===== Food and materials
	ADD(F, Item::apple);
	ADD(F, Item::apple_gold);
	ADD(F, Item::bread);
	ADD(F, Item::mushroomStew);
	ADD(F, Item::porkChop_raw);
	ADD(F, Item::porkChop_cooked);
	ADD(F, Item::beef_raw);
	ADD(F, Item::beef_cooked);
	ADD(F, Item::chicken_raw);
	ADD(F, Item::chicken_cooked);
	ADD(F, Item::fish_raw);
	ADD(F, Item::fish_cooked);
	ADD(F, Item::melon);
	ADD(F, Item::cake);
	ADD(F, Item::egg);
	ADD(F, Item::seeds_wheat);
	ADD(F, Item::seeds_melon);
	ADD(F, Item::wheat);
	ADD(F, Item::sugar);
	ADD(F, Item::coal, 1, CoalItem::STONE_COAL);
	ADD(F, Item::coal, 1, CoalItem::CHAR_COAL);
	ADD(F, Item::emerald);
	ADD(F, Item::ironIngot);
	ADD(F, Item::goldIngot);
	ADD(F, Item::brick);
	ADD(F, Item::netherbrick);
	ADD(F, Item::netherQuartz);
	ADD(F, Item::clay);
	ADD(F, Item::flint);
	ADD(F, Item::stick);
	ADD(F, Item::bowl);
	ADD(F, Item::string);
	ADD(F, Item::feather);
	ADD(F, Item::sulphur);
	ADD(F, Item::yellowDust);
	ADD(F, Item::leather);
	ADD(F, Item::paper);
	ADD(F, Item::book);
	ADD(F, Item::slimeBall);
	ADD(F, Item::snowBall);
	ADD(F, Item::bone);
	for (int c = 0; c < 16; ++c) ADD(F, Item::dye_powder, 1, c);
}

#undef ADD

void Inventory::clearInventoryWithDefault()
{
	clearInventory();
	setupDefault();
}

int Inventory::getAttackDamage( Entity* entity )
{
	ItemInstance* item = getSelected();
	if (item != NULL) return item->getAttackDamage(entity);
	return 1;
}

bool Inventory::canDestroy( Tile* tile )
{
	if (tile->material->isAlwaysDestroyable()) return true;

	ItemInstance* item = getSelected();
	if (item != NULL) return item->canDestroySpecial(tile);
	return false;
}

float Inventory::getDestroySpeed( Tile* tile )
{
	ItemInstance* item = getSelected();
	if (item && item->id >= 256) {
		return Item::items[item->id]->getDestroySpeed(NULL, tile);
	}
	return 1.0f;
}

bool Inventory::moveToSelectionSlot( int selectionSlot, int inventorySlot, bool propagate ) {
	return linkSlot(selectionSlot, inventorySlot, propagate);
}

bool Inventory::moveToEmptySelectionSlot( int inventorySlot ) {
	return linkEmptySlot(inventorySlot);
}

void Inventory::doDrop( ItemInstance* item, bool randomly )
{
	player->drop(item, randomly);
}

bool Inventory::stillValid(Player* player) {
	if (this->player->removed) return false;
	if (player->distanceToSqr(this->player) > 8 * 8) return false;
	return true;
}

bool Inventory::add( ItemInstance* item ){
	if (_isCreative || player->hasFakeInventory)
		return true;

	return super::add(item);
}

bool Inventory::removeItem( const ItemInstance* samePtr ) {
	for (int i = MAX_SELECTION_SIZE; i < (int)items.size(); ++i) {
		if (items[i] == samePtr) {
			clearSlot(i);
			return true;
		}
	}
	return false;
}
