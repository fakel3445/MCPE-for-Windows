#include "IngameBlockSelectionScreen.h"
#include "../../renderer/TileRenderer.h"
#include "../../player/LocalPlayer.h"
#include "../../Achievements.h"
#include "../../renderer/gles.h"
#include "../../Minecraft.h"
#include "../../sound/SoundEngine.h"
#include "../../../world/entity/player/Inventory.h"
#include "../../../platform/input/Mouse.h"

#include "../Gui.h"
#include "../../renderer/Textures.h"
#include "../../gamemode/GameMode.h"
#include "ArmorScreen.h"
#include "crafting/WorkbenchScreen.h"
#include "../../../world/item/crafting/Recipe.h"
#include "../components/Button.h"
#include "../../../locale/I18n.h"
#include "../../renderer/entity/ItemRenderer.h"

#if (defined(__APPLE__) && !defined(MCPE_MAC))
    static const std::string demoVersionString("Not available in the Lite version");
#else
    static const std::string demoVersionString("Not available in the demo version");
#endif

IngameBlockSelectionScreen::IngameBlockSelectionScreen() 
:	selectedItem(0),
	_area(0,0,0,0),
	_pendingQuit(false),
	InventoryRows(1),
	InventoryCols(1),
	InventorySize(1),
	bArmor(1, "Armor"),
	bCraft(2, "Craft"),
	_useTabs(false),
	_tab(0)
{
}

// the tab that was open the last time (kept while the game runs)
static int s_lastCreativeTab = 0;
static const int TabBarHeight = 24;

IngameBlockSelectionScreen::~IngameBlockSelectionScreen()
{
	for (unsigned int i = 0; i < _tabButtons.size(); ++i) delete _tabButtons[i];
}

int IngameBlockSelectionScreen::slotOf(int index)
{
	if (_useTabs) {
		if (index < 0 || index >= (int)_tabSlots.size()) return -1;
		return _tabSlots[index];
	}
	return index + Inventory::MAX_SELECTION_SIZE;
}

int IngameBlockSelectionScreen::getGridTop()
{
	return _useTabs ? TabBarHeight + 6 : 0;
}

void IngameBlockSelectionScreen::selectTab(int tab)
{
	if (!_useTabs || tab < 0 || tab >= Inventory::TAB_COUNT || tab == _tab) return;
	_tab = s_lastCreativeTab = tab;
	minecraft->player->inventory->getCreativeTabSlots(_tab, _tabSlots);
	InventorySize = (int)_tabSlots.size();
	InventoryRows = 1 + (InventorySize - 1) / InventoryCols;
	selectedItem = 0;
	_area = RectangleArea(	(float)getSlotPosX(0) - 4,
							(float)getSlotPosY(0) - 4 - getGridTop(),
							(float)getSlotPosX(InventoryCols) + 4,
							(float)getSlotPosY(InventoryRows) + 4 + 12);
	for (unsigned int i = 0; i < _tabButtons.size(); ++i) _tabButtons[i]->selected = ((int)i == _tab);
	minecraft->soundEngine->playUI("random.click", 1, 1);
}

void IngameBlockSelectionScreen::mouseWheel(int dy)
{
	if (!_useTabs || dy == 0) return;
	int t = _tab + (dy > 0 ? -1 : 1);
	if (t < 0) t = Inventory::TAB_COUNT - 1;
	if (t >= Inventory::TAB_COUNT) t = 0;
	selectTab(t);
}

void IngameBlockSelectionScreen::init()
{
	Achievements::unlock("inventory");
	Inventory* inventory = minecraft->player->inventory;
	InventoryCols = minecraft->isCreativeMode()? 13 : 9;
	_useTabs = inventory->hasCreativeTabs();
	if (_useTabs) {
		_tab = s_lastCreativeTab;
		if (_tab < 0 || _tab >= Inventory::TAB_COUNT) _tab = 0;
		inventory->getCreativeTabSlots(_tab, _tabSlots);
		InventorySize = (int)_tabSlots.size();
	} else
		InventorySize = inventory->getContainerSize() - Inventory::MAX_SELECTION_SIZE;
	InventoryRows = 1 + (InventorySize - 1) / InventoryCols;

	_area = RectangleArea(	(float)getSlotPosX(0) - 4,
							(float)getSlotPosY(0) - 4 - getGridTop(),
							(float)getSlotPosX(InventoryCols) + 4, 
							(float)getSlotPosY(InventoryRows) + 4 + (_useTabs ? 12 : 0));

	if (_useTabs) {
		const int left = getSlotPosX(0) - 4;
		const int total = getSlotPosX(InventoryCols) + 4 - left;
		for (int i = 0; i < Inventory::TAB_COUNT; ++i) {
			Button* b = new Button(10 + i, "");
			b->x = left + i * total / Inventory::TAB_COUNT;
			b->width = left + (i + 1) * total / Inventory::TAB_COUNT - b->x;
			b->y = 3;
			b->height = TabBarHeight;
			b->selected = (i == _tab);
			_tabButtons.push_back(b);
			buttons.push_back(b);
		}
	}

	if (!minecraft->isCreativeMode()) {
		bArmor.width = 42;
		bArmor.x = 0;
		bArmor.y = height - bArmor.height;
		buttons.push_back(&bArmor);

		// Craft button in the bottom right corner (2x2 crafting, like the touch UI)
		bCraft.width = 42;
		bCraft.x = width - bCraft.width;
		bCraft.y = height - bCraft.height;
		buttons.push_back(&bCraft);
	}

	ItemInstance* selected = inventory->getSelected();
	if (!selected || selected->isNull()) {
		selectedItem = 0;
		return;
	}

	for (int i = 0; i < InventorySize; i++) {
		if (selected == minecraft->player->inventory->getItem(slotOf(i)))
		{
			selectedItem = i;
			break;
		}
	}
	if (!isAllowed(selectedItem))
		selectedItem = 0;

}

void IngameBlockSelectionScreen::removed()
{
	minecraft->gui.inventoryUpdated();
}

void IngameBlockSelectionScreen::renderSlots()
{
	//static Stopwatch w;
	//w.start();

	glColor4f2(1, 1, 1, 1);

	blitOffset = -90;

	//glEnable2(GL_RESCALE_NORMAL);
	//glPushMatrix2();
	//glRotatef2(180, 1, 0, 0);
	//Lighting::turnOn();
	//glPopMatrix2();

	minecraft->textures->loadAndBindTexture("gui/gui.png");
	for (int r = 0; r < InventoryRows; r++)
	{
		int x = getSlotPosX(0) - 3;
		int y = getSlotPosY(r) - 3;

		if (InventoryCols == 9) {
			blit(x, y, 0, 0, 182, 22);
		} else {
			// first 8 slots
			blit(x, y, 0, 0, 182-20, 22);
			// last k slots
			const int k = 5;
			const int w = k * 20;
			blit(x + 162, y, 182-w, 0, w, 22);
		}
	}
	if (selectedItem >= 0)
	{
		int x = getSlotPosX(selectedItem % InventoryCols) - 4;// width / 2 - 182 / 2 - 1 + () * 20;
		int y = getSlotPosY(selectedItem / InventoryCols) - 4;// height - 22 * 3 - 1 - (selectedItem / InventoryCols) * 22;
		blit(x, y, 0, 22, 24, 22);
	}

	for (int r = 0; r < InventoryRows; r++)
	{
		int y = getSlotPosY(r);
		for (int i = 0; i < InventoryCols; i++) {
			int x = getSlotPosX(i);
			renderSlot(slotOf(r * InventoryCols + i), x, y, 0);
		}
	}

	//w.stop();
	//w.printEvery(1000, "render-blocksel");

	//glDisable2(GL_RESCALE_NORMAL);
	//Lighting::turnOn();
}

int IngameBlockSelectionScreen::getSlotPosX(int slotX) {
	return width / 2 - InventoryCols * 10 + slotX * 20 + 2;
}

int IngameBlockSelectionScreen::getSlotPosY(int slotY) {
	//return height - 63 - 22 * (3 - slotY);
	int yy = InventoryCols==9? 8 : 3;
	return yy + getGridTop() + slotY * getSlotHeight();
}

//int IngameBlockSelectionScreen::getLinearSlotId(int x, int y) {
//	return 
//}


#include "../../../world/item/ItemInstance.h"
#include "../../renderer/entity/ItemRenderer.h"

void IngameBlockSelectionScreen::renderSlot(int slot, int x, int y, float a)
{
	if (slot < 0) return;
	ItemInstance* item = minecraft->player->inventory->getItem(slot);
	if (!item) return;

	ItemRenderer::renderGuiItem(minecraft->font, minecraft->textures, item, (float)x, (float)y, true);

	if (minecraft->gameMode->isCreativeType()) return;
	if (!isAllowed(slot - Inventory::MAX_SELECTION_SIZE)) return;

	glPushMatrix2();
	glScalef2(Gui::InvGuiScale + Gui::InvGuiScale, Gui::InvGuiScale + Gui::InvGuiScale, 1);
	const float k = 0.5f * Gui::GuiScale;
	minecraft->gui.renderSlotText(item, k*x, k*y, true, true);
	glPopMatrix2();
}

void IngameBlockSelectionScreen::keyPressed(int eventKey)
{
	int selX = selectedItem % InventoryCols;
	int selY = selectedItem / InventoryCols;

	int tmpSelectedSlot = selectedItem;

	Options& o = minecraft->options;
	if (eventKey == o.keyLeft.key && selX > 0)
	{
		tmpSelectedSlot -= 1;
	}
	else if (eventKey == o.keyRight.key && selX < (InventoryCols - 1))
	{
		tmpSelectedSlot += 1;
	}
	else if (eventKey == o.keyDown.key && selY < (InventoryRows - 1))
	{
		tmpSelectedSlot += InventoryCols;
	}
	else if (eventKey == o.keyUp.key && selY > 0)
	{
		tmpSelectedSlot -= InventoryCols;
	}

	if (isAllowed(tmpSelectedSlot))
		selectedItem = tmpSelectedSlot;

	if (eventKey == o.keyMenuOk.key)
		selectSlotAndClose();

	// 1..5 switch the creative tab
	if (_useTabs && eventKey >= '1' && eventKey < '1' + Inventory::TAB_COUNT)
		selectTab(eventKey - '1');

#ifdef RPI
	if (eventKey == o.keyMenuCancel.key
		||	eventKey == Keyboard::KEY_ESCAPE)
		minecraft->setScreen(NULL);
#else
	if (eventKey == o.keyMenuCancel.key)
		minecraft->setScreen(NULL);
#endif
#ifdef WIN32
	if (eventKey == minecraft->options.keyBuild.key || eventKey == Keyboard::KEY_ESCAPE)
		minecraft->setScreen(NULL);
#endif
}

// (the same code as before; the grid just starts lower when there is a tab bar)
int IngameBlockSelectionScreen::getSelectedSlot(int x, int y)
{
	int left = width / 2 - InventoryCols * 10;
	int top = -4 + getSlotPosY(0);

	if (x >= left && y >= top)
	{
		int xSlot = (x - left) / 20;
		if (xSlot < InventoryCols) {
			int row = ((y-top) / getSlotHeight());
			return row * InventoryCols + xSlot;
		}
	}
	return -1;
}

void IngameBlockSelectionScreen::mouseClicked(int x, int y, int buttonNum)
{
	if (buttonNum == MouseAction::ACTION_LEFT) {

		int slot = getSelectedSlot(x, y);
		if (isAllowed(slot))
		{
			selectedItem = slot;
			//minecraft->soundEngine->playUI("random.click", 1, 1);
		} else {
			_pendingQuit = !_area.isInside((float)x, (float)y)
			            && !bArmor.isInside(x, y)
			            && !bCraft.isInside(x, y);
		}
	}
	if (!_pendingQuit)
		super::mouseClicked(x, y, buttonNum);
}

void IngameBlockSelectionScreen::mouseReleased(int x, int y, int buttonNum)
{
	if (buttonNum == MouseAction::ACTION_LEFT) {

		int slot = getSelectedSlot(x, y);
		if (isAllowed(slot) && slot == selectedItem)
		{
			selectSlotAndClose();
		} else {
			if (_pendingQuit && !_area.isInside((float)x, (float)y))
				minecraft->setScreen(NULL);
		}
	}
	if (!_pendingQuit)
		super::mouseReleased(x, y, buttonNum);
}

void IngameBlockSelectionScreen::selectSlotAndClose()
{
	Inventory* inventory = minecraft->player->inventory;
	// Flash the selected gui item
	//inventory->moveToSelectedSlot(selectedItem + Inventory::MAX_SELECTION_SIZE, true);
	inventory->moveToSelectionSlot(0, slotOf(selectedItem), true);
	inventory->selectSlot(0);
	minecraft->gui.flashSlot(inventory->selected);

	minecraft->soundEngine->playUI("random.click", 1, 1);
	minecraft->setScreen(NULL);
}

void IngameBlockSelectionScreen::render( int xm, int ym, float a )
{
	glDisable2(GL_DEPTH_TEST);
	fill(0, 0, width, height, (0x80) << 24);
	glEnable2(GL_BLEND);

	glDisable2(GL_ALPHA_TEST);
	glEnable2(GL_BLEND);
	glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	renderSlots();
	renderDemoOverlay();

	glEnable2(GL_ALPHA_TEST);
	glDisable2(GL_BLEND);

	glEnable2(GL_DEPTH_TEST);

	Screen::render(xm, ym, a);

	if (_useTabs) {
		// icons of the creative tabs (on top of the tab buttons) and the name of the open tab
		glDisable2(GL_DEPTH_TEST);
		glEnable2(GL_BLEND);
		glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		for (unsigned int i = 0; i < _tabButtons.size(); ++i) {
			Button* b = _tabButtons[i];
			ItemInstance icon = Inventory::getCreativeTabIcon((int)i);
			ItemRenderer::renderGuiItem(minecraft->font, minecraft->textures, &icon, (float)(b->x + (b->width - 16) / 2), (float)(b->y + (b->height - 16) / 2), true);
		}
		drawCenteredString(minecraft->font, I18n::get(Inventory::getCreativeTabKey(_tab)), width / 2, getSlotPosY(InventoryRows) + 3, 0xffffffff);
		glDisable2(GL_BLEND);
		glEnable2(GL_DEPTH_TEST);
	}
}

void IngameBlockSelectionScreen::renderDemoOverlay() {
#ifdef DEMO_MODE
	fill(	getSlotPosX(0) - 3,							getSlotPosY(3) - 3,
			getSlotPosX(InventoryCols) - 3, getSlotPosY(InventoryRows) - 3, 0xa0 << 24);

	const int centerX = (getSlotPosX(4) + getSlotPosX(5)) / 2;
	const int centerY = (getSlotPosY(3) + getSlotPosY(InventoryRows-1)) / 2 + 5;
	drawCenteredString(minecraft->font, demoVersionString, centerX, centerY, 0xffffffff);
#endif /*DEMO_MODE*/
}

bool IngameBlockSelectionScreen::isAllowed(int slot) {
	if (slot < 0 || slot >= InventorySize)
		return false;

	#ifdef DEMO_MODE
		return slot < (minecraft->isCreativeMode()? 28 : 27);
	#endif /*DEMO_MODE*/

	return true;
}

int IngameBlockSelectionScreen::getSlotHeight() {
	return InventoryCols==9? 22 : 20;
}

void IngameBlockSelectionScreen::buttonClicked( Button* button )
{
	if (button == &bCraft) {
		minecraft->setScreen(new WorkbenchScreen(Recipe::SIZE_2X2));
	}
	if (button == &bArmor) {
		minecraft->setScreen(new ArmorScreen());
	}
	if (button->id >= 10 && button->id < 10 + Inventory::TAB_COUNT && _useTabs) {
		selectTab(button->id - 10);
		return;
	}
	super::buttonClicked(button);
}
