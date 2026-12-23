#ifndef _MINECRAFT_INGAMEBLOCKSELECTIONSCREEN_H_
#define _MINECRAFT_INGAMEBLOCKSELECTIONSCREEN_H_

#include "../Screen.h"
#include "../../player/input/touchscreen/TouchAreaModel.h"
#include "../components/Button.h"
#include <vector>

class IngameBlockSelectionScreen : public Screen
{
	typedef Screen super;
public:
	IngameBlockSelectionScreen();
	virtual ~IngameBlockSelectionScreen();

	virtual void init();
	virtual void removed();

	void render(int xm, int ym, float a);

protected:
	virtual void mouseClicked(int x, int y, int buttonNum);
	virtual void mouseReleased(int x, int y, int buttonNum);

	virtual void buttonClicked(Button* button);

	virtual void keyPressed(int eventKey);
	virtual void mouseWheel(int dy);
private:
	int slotOf(int index);			// inventory slot behind the n-th visible cell (-1: none)
	void selectTab(int tab);
	int getGridTop();				// room taken by the creative tab bar above the grid

	void renderSlots();
	void renderSlot(int slot, int x, int y, float a);
	void renderDemoOverlay();

	int getSelectedSlot(int x, int y);
	void selectSlotAndClose();

	//int getLinearSlotId(int x, int y);
	int getSlotPosX(int slotX);
	int getSlotPosY(int slotY);

	int getSlotHeight();

	bool isAllowed(int slot);

private:
	int InventoryCols;
	int InventoryRows;
	int InventorySize;

	int selectedItem;
	bool _pendingQuit;

	Button bArmor;
	Button bCraft;

	bool _useTabs;
	int _tab;
	std::vector<int> _tabSlots;
	std::vector<Button*> _tabButtons;

	RectangleArea _area;
};

#endif
