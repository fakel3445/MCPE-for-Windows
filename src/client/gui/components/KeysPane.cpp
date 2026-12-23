#include "KeysPane.h"
#include "OptionsGroup.h"
#include "OptionsItem.h"
#include "KeyNames.h"
#include "../Font.h"
#include "../Ui072.h"
#include "../../Minecraft.h"
#include "../../Options.h"
#include "../../../locale/I18n.h"
#include "../../../platform/input/Mouse.h"
#include "../../renderer/Textures.h"
#include "../../renderer/gles.h"

KeyBindButton* KeyBindButton::waiting = NULL;

KeyBindButton::KeyBindButton(int index, int w, int h)
:	GuiElement(true, true, 0, 0, w, h), index(index)
{
}

void KeyBindButton::render(Minecraft* minecraft, int xm, int ym)
{
	// the same beige button as the other buttons of the settings (language, "Open", ...);
	// it looks pressed while it waits for the new key
	Ui072& ui = Ui072::g();
	const bool isWaiting = (waiting == this);
	ui.button(x, y, width, height, isWaiting, true, pointInside(xm, ym));
	std::string text = isWaiting ? "> ? <" : keyName(minecraft->options.keyMappings[index]->key);
	ui.textCentered(minecraft, Ui072::fit(minecraft, text, width - 4, 1.0f), x + width / 2, y + (height - 2) / 2,
		isWaiting ? 0xffffd060 : (int)Ui072::TEXT, 1.0f);
}

void KeyBindButton::mouseClicked(Minecraft* minecraft, int mx, int my, int buttonNum)
{
	if (buttonNum != MouseAction::ACTION_LEFT) return;
	if (pointInside(mx, my)) waiting = (waiting == this) ? NULL : this;
	else if (waiting == this) waiting = NULL;
}

bool KeyBindButton::handleKey(Minecraft* minecraft, int key)
{
	if (!waiting) return false;
	KeyBindButton* b = waiting;
	waiting = NULL;
	if (key == 27) return true; // Esc cancels
	Options& o = minecraft->options;
	KeyMapping* target = o.keyMappings[b->index];
	// the key is already used by another control: swap the two
	for (int i = 0; i < Options::NUM_REMAPPABLE_KEYS; ++i) {
		if (i != b->index && o.keyMappings[i]->key == key) {
			o.keyMappings[i]->key = target->key;
			break;
		}
	}
	target->key = key;
	o.save();
	return true;
}

namespace {
void actReset(Minecraft* mc) { mc->options.resetKeys(); mc->options.save(); }

class ResetButton: public GuiElement
{
public:
	ResetButton(int w, int h) : GuiElement(true, true, 0, 0, w, h) {}
	virtual void render(Minecraft* minecraft, int xm, int ym) {
		Ui072& ui = Ui072::g();
		ui.button(x, y, width, height, false, true, pointInside(xm, ym));
		ui.textCentered(minecraft, Ui072::fit(minecraft, I18n::get("keys.reset"), width - 4, 1.0f), x + width / 2, y + (height - 2) / 2, Ui072::TEXT, 1.0f);
	}
	virtual void mouseClicked(Minecraft* minecraft, int mx, int my, int buttonNum) {
		if (buttonNum == MouseAction::ACTION_LEFT && pointInside(mx, my)) { KeyBindButton::waiting = NULL; actReset(minecraft); }
	}
};
}

KeysPane::KeysPane(Minecraft* minecraft)
{
	OptionsGroup& group = createOptionsGroup("keys.title");
	// order = Options::keyMappings: forward, left, back, right, jump, sneak, drop, inventory, chat
	static const char* labels[Options::NUM_REMAPPABLE_KEYS] = {
		"keys.forward", "keys.left", "keys.back", "keys.right", "keys.jump", "keys.sneak", "keys.drop", "keys.inventory", "keys.chat"
	};
	// show them in a natural order
	static const int order[Options::NUM_REMAPPABLE_KEYS] = { 0, 2, 1, 3, 4, 5, 6, 7, 8 };
	for (int n = 0; n < Options::NUM_REMAPPABLE_KEYS; ++n) {
		int i = order[n];
		group.addChild(new OptionsItem(I18n::get(labels[i]), new KeyBindButton(i, 90, 16)));
	}
	group.addChild(new OptionsItem("", new ResetButton(90, 16)));
}
