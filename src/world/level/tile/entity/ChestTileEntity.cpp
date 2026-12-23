#include "ChestTileEntity.h"
#include "../ChestTile.h"
#include "../../Level.h"
#include "../../../entity/player/Player.h"
#include "../../../../nbt/NbtIo.h"

ChestTileEntity::ChestTileEntity()
:	super(TileEntityType::Chest),
	FillingContainer(ItemsSize, 0, ContainerType::CONTAINER, false),
	tickInterval(0),
	openCount(0),
	openness(0), oOpenness(0),
	clientPartner(NULL),
	hasCheckedNeighbors(false),
	n(NULL), s(NULL), w(NULL), e(NULL)
{
	rendererId = TR_CHEST_RENDERER;
}

int ChestTileEntity::getContainerSize() const
{
	return ItemsSize;
}

ItemInstance* ChestTileEntity::getItem( int slot )
{
	return items[slot];
}

/*
ItemInstance ChestTileEntity::removeItem( int slot, int count )
{
	if (!items[slot].isNull()) {
		if (items[slot].count <= count) {
			ItemInstance item = items[slot];
			items[slot].setNull();
			this->setChanged();
			return item;
		} else {
			ItemInstance i = items[slot].remove(count);
			if (items[slot].count == 0) items[slot].setNull();
			this->setChanged();
			return i;
		}
	}
	return ItemInstance();
}

ItemInstance ChestTileEntity::removeItemNoUpdate( int slot )
{
	if (!items[slot].isNull()) {
		ItemInstance item = items[slot];
		items[slot].setNull();
		return item;
	}
	return ItemInstance();
}

void ChestTileEntity::setItem( int slot, ItemInstance* item )
{
	items[slot] = item? *item : ItemInstance();
	if (item != NULL && item->count > getMaxStackSize()) item->count = getMaxStackSize();
	this->setChanged();
}
*/

std::string ChestTileEntity::getName() const
{
	return "container.chest";
}

bool ChestTileEntity::shouldSave() {
	for (int i = 0; i < ItemsSize; ++i)
		if (items[i] && !items[i]->isNull()) return true;
	return false;
}

void ChestTileEntity::load( CompoundTag* base )
{
	super::load(base);

	if (!base->contains("Items"))//, Tag::TAG_List)
		return;

	ListTag* inventoryList = base->getList("Items");
	for (int i = 0; i < inventoryList->size(); i++) {
		Tag* ttag = inventoryList->get(i);
		if (ttag->getId() != Tag::TAG_Compound)
			continue;

		CompoundTag* tag = (CompoundTag*) ttag;
		int slot = tag->getByte("Slot") & 0xff;
		if (slot >= 0 && slot < ItemsSize) {
			if (!items[slot]) items[slot] = new ItemInstance(); //@chestodo
			items[slot]->load(tag);
		}
	}
}

bool ChestTileEntity::save( CompoundTag* base )
{
	if (!super::save(base))
		return false;

	ListTag* listTag = new ListTag();

	for (int i = 0; i < ItemsSize; i++) {
		if (items[i] && !items[i]->isNull()) {
			CompoundTag* tag = new CompoundTag();
			tag->putByte("Slot", (char) i);
			items[i]->save(tag);
			listTag->add(tag);
		}
	}
	base->put("Items", listTag);
	return true;
}

int ChestTileEntity::getMaxStackSize() const
{
	return Container::LARGE_MAX_STACK_SIZE;
}

bool ChestTileEntity::stillValid( Player* player )
{
	if (level->getTileEntity(x, y, z) != this) return false;
	if (player->distanceToSqr(x + 0.5f, y + 0.5f, z + 0.5f) > 8 * 8) return false;
	return true;
}

void ChestTileEntity::clearCache()
{
	super::clearCache();
	hasCheckedNeighbors = false;
}

void ChestTileEntity::checkNeighbors()
{
	if (hasCheckedNeighbors)
		return;

	hasCheckedNeighbors = true;
	n = NULL;
	e = NULL;
	w = NULL;
	s = NULL;
	if (!level) return;

	// the other half of a large chest: the next chest with the same direction, sideways to where it looks
	int dx = 0, dz = 0;
	if (ChestTile::getPartner(level, x, y, z, dx, dz)) {
		TileEntity* o = level->getTileEntity(x + dx, y, z + dz);
		if (TileEntity::isType(o, TileEntityType::Chest) && o != this && !o->isRemoved()) {
			ChestTileEntity* p = (ChestTileEntity*) o;
			if (dx < 0) w = p;
			else if (dx > 0) e = p;
			else if (dz < 0) n = p;
			else s = p;
		}
	}

	if (n != NULL) n->clearCache();
	if (s != NULL) s->clearCache();
	if (e != NULL) e->clearCache();
	if (w != NULL) w->clearCache();
}

void ChestTileEntity::tick()
{
	super::tick();
	checkNeighbors();

	if (++tickInterval >= 4 * SharedConstants::TicksPerSecond) {
		// now and then tell the guests how many players have the chest open (a guest may have missed the event)
		if (!level->isClientSide && openCount > 0)
			level->tileEvent(x, y, z, ChestTile::EVENT_SET_OPEN_COUNT, openCount);
		tickInterval = 0;
	}

	oOpenness = openness;

	float speed = 0.10f;
	if (openCount > 0 && openness == 0) {
		if (n == NULL && w == NULL) {
			float xc = x + 0.5f;
			float zc = z + 0.5f;
			if (s != NULL) zc += 0.5f;
			if (e != NULL) xc += 0.5f;

			level->playSound(xc, y + 0.5f, zc, "random.chestopen", 0.5f, level->random.nextFloat() * 0.1f + 0.9f);
		}
	}
	if ((openCount == 0 && openness > 0) || (openCount > 0 && openness < 1)) {
		float oldOpen = openness;
		if (openCount > 0) openness += speed;
		else openness -= speed;
		if (openness > 1) {
			openness = 1;
		}
		float lim = 0.5f;
		if (openness < lim && oldOpen >= lim) {
			if (n == NULL && w == NULL) {
				float xc = x + 0.5f;
				float zc = z + 0.5f;
				if (s != NULL) zc += 0.5f;
				if (e != NULL) xc += 0.5f;

				level->playSound(xc, y + 0.5f, zc, "random.chestclosed", 0.5f, level->random.nextFloat() * 0.1f + 0.9f);
			}
		}
		if (openness < 0) {
			openness = 0;
		}
	}
}

void ChestTileEntity::triggerEvent( int b0, int b1 )
{
	if (b0 == ChestTile::EVENT_SET_OPEN_COUNT) {
		openCount = b1;
	}
}

void ChestTileEntity::startOpen()
{
	openCount++;
	if (level && !clientSideOnly) level->tileEvent(x, y, z, ChestTile::EVENT_SET_OPEN_COUNT, openCount);
}

void ChestTileEntity::stopOpen()
{
	if (openCount > 0) openCount--;
	if (level && !clientSideOnly) level->tileEvent(x, y, z, ChestTile::EVENT_SET_OPEN_COUNT, openCount);
}

void ChestTileEntity::setRemoved()
{
	// the other half must look for its neighbour again (do not look at the level here: the block may be gone already)
	if (n != NULL) n->clearCache();
	if (s != NULL) s->clearCache();
	if (e != NULL) e->clearCache();
	if (w != NULL) w->clearCache();
	n = e = w = s = NULL;
	hasCheckedNeighbors = false;
	if (level) {
		// a neighbour that found us before we ever looked for it still points at us
		static const int d[4][2] = { {-1, 0}, {1, 0}, {0, -1}, {0, 1} };
		for (int i = 0; i < 4; ++i) {
			if (level->getTile(x + d[i][0], y, z + d[i][1]) != Tile::chest->id) continue;
			TileEntity* o = level->getTileEntity(x + d[i][0], y, z + d[i][1]);
			if (TileEntity::isType(o, TileEntityType::Chest) && o != this) ((ChestTileEntity*) o)->clearCache();
		}
	}
	super::setRemoved();
}
