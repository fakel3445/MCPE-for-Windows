#include "OptionsScreen.h"
#include "../../../locale/I18n.h"

#include "StartMenuScreen.h"
#include "DialogDefinitions.h"
#include "../../Minecraft.h"
#include "../../Achievements.h"
#include <stdio.h>
#include "../../../AppPlatform.h"
#include "../../../platform/log.h"
#include "../../../platform/input/Mouse.h"

#include "../Font.h"
#include "../components/OptionsPane.h"
#include "../components/OptionsGroup.h"
#include "../components/OptionsItem.h"
#include "../components/KeysPane.h"
#include "../components/AboutPane.h"

namespace {

// Button inside an options row that opens a sub page (key bindings, about)
class ActionButton: public GuiElement
{
public:
	static int clicked;
	ActionButton(int w, int h, const std::string& caption, int code)
	:	GuiElement(true, true, 0, 0, w, h), caption(caption), code(code) {}

	virtual void render(Minecraft* minecraft, int xm, int ym) {
		Ui072& ui = Ui072::g();
		ui.button(x, y, width, height, false, true, pointInside(xm, ym));
		ui.textCentered(minecraft, Ui072::fit(minecraft, caption, width - 4, 1.0f), x + width / 2, y + (height - 2) / 2, Ui072::TEXT, 1.0f);
	}
	virtual void mouseClicked(Minecraft* minecraft, int mx, int my, int buttonNum) {
		if (buttonNum != MouseAction::ACTION_LEFT || !pointInside(mx, my)) return;
		TextField::clearFocus();
		clicked = code;
	}
private:
	std::string caption;
	int code;
};
int ActionButton::clicked = -1;

const int PANE_KEYS = 4;
const int PANE_ABOUT = 5;
const int PANE_ACH = 6;    // the achievements map (tab 4); it is not one of optionPanes
const int TAB_COUNT = 5;
const int TAB_ACH = 4;

bool isSubPage(int pane) { return pane == PANE_KEYS || pane == PANE_ABOUT; }
int paneOfTab(int tab) { return tab == TAB_ACH ? PANE_ACH : tab; }

int g_lastTab = 0; // kept when the screen is rebuilt (language change)

} // namespace

OptionsScreen::OptionsScreen(bool fromGame)
:	bBack(1, "Back"),
	bQuit(20, ""),
	currentOptionPane(NULL),
	currentPaneIndex(0),
	selectedCategory(0),
	fromGame(fromGame),
	scrollY(0),
	headerH(22), stripW(34), contentX(40), contentW(100)
{
}

OptionsScreen::~OptionsScreen() {
	for (size_t i = 0; i < tabs.size(); ++i) delete tabs[i];
	for (size_t i = 0; i < optionPanes.size(); ++i) delete optionPanes[i];
}

void OptionsScreen::init() {
	ActionButton::clicked = -1;
	const int icons[TAB_COUNT] = { Ui072::ICON_GAME, Ui072::ICON_CONTROLS, Ui072::ICON_GRAPHICS, Ui072::ICON_AUDIO, Ui072::ICON_TROPHY };
	buttons.push_back(&bBack);
	tabButtons.push_back(&bBack);
	if (fromGame) {
		bQuit.msg = I18n::get("pause.quitToTitle");
		buttons.push_back(&bQuit);
		tabButtons.push_back(&bQuit);
	}
	for (int i = 0; i < TAB_COUNT; ++i) {
		Btn072* t = new Btn072(2 + i, "");
		t->icon = icons[i];
		tabs.push_back(t);
		buttons.push_back(t);
		tabButtons.push_back(t);
	}
	generateOptionScreens();
	selectedCategory = g_lastTab < 0 || g_lastTab >= TAB_COUNT ? 0 : g_lastTab;
}

void OptionsScreen::setupPositions() {
	const float k = Ui072::k(width);
	headerH = (int)(22 * k);
	stripW = (int)(34 * k);
	bBack.x = 3; bBack.y = 3; bBack.width = (int)(33 * k); bBack.height = headerH - 6;
	bQuit.width = (int)(92 * k); bQuit.height = headerH - 6;
	bQuit.x = width - bQuit.width - 3; bQuit.y = 3;

	int th = (int)(23 * k);
	int stride = th + 3;
	const int avail = height - headerH - 8;
	if (stride * TAB_COUNT > avail) { stride = avail / TAB_COUNT; th = stride - 3; }
	for (size_t i = 0; i < tabs.size(); ++i) {
		tabs[i]->width = (int)(24 * k);
		tabs[i]->height = th;
		tabs[i]->x = (stripW - tabs[i]->width) / 2;
		tabs[i]->y = headerH + 6 + (int)i * stride;
		tabs[i]->iconScale = k > 1.1f ? 1.25f : 1.0f;
	}
	contentX = stripW + 8;
	contentW = width - contentX - 4;
	const bool shown = currentOptionPane != NULL || currentPaneIndex == PANE_ACH;
	showPane(shown ? currentPaneIndex : paneOfTab(selectedCategory));
}

void OptionsScreen::layoutPane() {
	if (!currentOptionPane) return;
	currentOptionPane->x = contentX;
	currentOptionPane->y = headerH + 6 - scrollY;
	currentOptionPane->width = contentW;
	currentOptionPane->setupPositions();
}

int OptionsScreen::contentHeight() {
	if (!currentOptionPane) return 0;
	return currentOptionPane->height - currentOptionPane->y;
}

void OptionsScreen::showPane(int paneIndex) {
	TextField::clearFocus();
	if (paneIndex == PANE_ACH) {
		// the map draws and scrolls itself
		currentPaneIndex = PANE_ACH;
		currentOptionPane = NULL;
		scrollY = 0;
		for (size_t i = 0; i < tabs.size(); ++i)
			tabs[i]->toggled = ((int)i == selectedCategory);
		return;
	}
	if (paneIndex < 0 || paneIndex >= (int)optionPanes.size()) return;
	currentPaneIndex = paneIndex;
	currentOptionPane = optionPanes[paneIndex];
	scrollY = 0;
	layoutPane();
	for (size_t i = 0; i < tabs.size(); ++i)
		tabs[i]->toggled = ((int)i == selectedCategory);
}

void OptionsScreen::selectCategory( int index ) {
	selectedCategory = index;
	g_lastTab = index;
	showPane(paneOfTab(index));
}

void OptionsScreen::render( int xm, int ym, float a ) {
	Ui072& ui = Ui072::g();
	renderDirtBackground(0);

	// strip with the tabs
	fill(0, headerH, stripW, height, Ui072::FACE);
	fill(stripW - 2, headerH, stripW, height, 0xff5f5451);
	fill(0, headerH, 2, height, Ui072::LIGHT);

	int xmm, ymm;
	ui072Mouse(xm, ym, xmm, ymm);
	if (currentOptionPane != NULL) {
		ui.clip(minecraft, contentX - 2, headerH + 2, width - contentX + 2, height - headerH - 2);
		currentOptionPane->render(minecraft, xmm, ymm);
		ui.clipOff();
	} else if (currentPaneIndex == PANE_ACH) {
		achMap.render(minecraft, stripW, headerH, width - stripW, height - headerH, xmm, ymm);
	}

	ui.header(width, headerH);
	std::string title = I18n::get("options.title");
	if (currentPaneIndex == PANE_KEYS) title = "Key bindings";
	if (currentPaneIndex == PANE_ABOUT) title = "About";
	if (currentPaneIndex == PANE_ACH) {
		char head[96];
		sprintf(head, "%s  %d/%d", I18n::get("ach.title").c_str(), Achievements::count(), (int)Achievements::COUNT);
		title = head;
	}
	ui.textCentered(minecraft, title, width / 2, headerH / 2, Ui072::TEXT);

	super::render(xm, ym, a);
}

void OptionsScreen::removed()
{
	KeyBindButton::waiting = NULL;
	commitNickname();
}

// Finish nickname editing and make sure it gets stored
void OptionsScreen::commitNickname()
{
	TextField::clearFocus();
	if (minecraft == NULL) return;
	std::string& name = minecraft->options.username;
	if (name.empty())
		name = "Steve";
	minecraft->options.save();
}

void OptionsScreen::close()
{
	commitNickname();
	minecraft->reloadOptions();
	if (fromGame && minecraft->level)
		minecraft->screenChooser.setScreen(SCREEN_PAUSE);
	else
		minecraft->screenChooser.setScreen(SCREEN_STARTMENU);
}

void OptionsScreen::keyPressed( int eventKey )
{
	// While typing in a text field, keys must not trigger anything else
	// (e.g. ESC only leaves the field instead of closing the screen)
	if (KeyBindButton::handleKey(minecraft, eventKey)) return; // a control waits for its new key
	if (TextField::getFocused() != NULL) {
		TextField::getFocused()->keyPressed(eventKey);
		return;
	}
	super::keyPressed(eventKey);
}

void OptionsScreen::keyboardNewChar( char inputChar )
{
	if (TextField::getFocused() != NULL)
		TextField::getFocused()->charTyped(inputChar);
}

bool OptionsScreen::handleBackEvent( bool isDown )
{
	if (isDown) return true;
	if (isSubPage(currentPaneIndex)) { showPane(paneOfTab(selectedCategory)); return true; }
	close();
	return true;
}

void OptionsScreen::buttonClicked( Button* button ) {
	if (button == &bQuit) {
		// from the settings straight to the main menu (the world is saved by leaveGame)
		commitNickname();
		minecraft->reloadOptions();
		minecraft->leaveGame();
		return;
	}
	if (button == &bBack) {
		if (isSubPage(currentPaneIndex)) showPane(paneOfTab(selectedCategory));
		else close();
		return;
	}
	for (size_t i = 0; i < tabs.size(); ++i)
		if (button == tabs[i]) { selectCategory((int)i); return; }
}

void OptionsScreen::generateOptionScreens() {
	for (int i = 0; i < 4; ++i) optionPanes.push_back(new OptionsPane());
	optionPanes.push_back(new KeysPane(minecraft));   // PANE_KEYS
	optionPanes.push_back(new AboutPane(minecraft));  // PANE_ABOUT

	// Game
	OptionsGroup& game = optionPanes[0]->createOptionsGroup("options.group.game");
	game.addTextField("options.username", &minecraft->options.username, 16)
		.addLanguageSelector("options.language.label")
		.addOptionItem(&Options::Option::DIFFICULTY, minecraft)
		.addOptionItem(&Options::Option::THIRD_PERSON, minecraft)
		.addOptionItem(&Options::Option::HIDE_GUI, minecraft)
		.addOptionItem(&Options::Option::WORLDEDIT, minecraft)
		.addOptionItem(&Options::Option::SERVER_VISIBLE, minecraft);
	game.addChild(new OptionsItem("About", new ActionButton(90, 16, "Open", PANE_ABOUT)));
	game.setupPositions();

	// Controls
	OptionsGroup& ctrl = optionPanes[1]->createOptionsGroup("options.group.controls");
	ctrl.addOptionItem(&Options::Option::SENSITIVITY, minecraft)
		.addOptionItem(&Options::Option::CROSSHAIR_MODE, minecraft)
		.addOptionItem(&Options::Option::HIDE_JOYSTICK, minecraft)
		.addOptionItem(&Options::Option::AUTO_JUMP, minecraft)
		.addOptionItem(&Options::Option::INVERT_MOUSE, minecraft)
		.addOptionItem(&Options::Option::LEFT_HANDED, minecraft)
		.addOptionItem(&Options::Option::USE_TOUCH_JOYPAD, minecraft)
		.addOptionItem(&Options::Option::DESTROY_VIBRATION, minecraft);
	ctrl.addChild(new OptionsItem("Key bindings", new ActionButton(90, 16, "Open", PANE_KEYS)));
	ctrl.setupPositions();

	// Graphics
	optionPanes[2]->createOptionsGroup("options.group.graphics")
		.addOptionItem(&Options::Option::RENDER_DISTANCE, minecraft)
#ifdef WIN32
		.addOptionItem(&Options::Option::GUI_SCALE, minecraft)
#endif
		.addOptionItem(&Options::Option::VIEW_BOBBING, minecraft)
		.addOptionItem(&Options::Option::AMBIENT_OCCLUSION, minecraft)
		.addOptionItem(&Options::Option::FANCY_GRAPHICS, minecraft)
		.addOptionItem(&Options::Option::BEAUTIFUL_SKIES, minecraft)
		.addOptionItem(&Options::Option::ANIMATED_WATER, minecraft)
		.addOptionItem(&Options::Option::PANORAMA, minecraft)
		.addOptionItem(&Options::Option::LIMIT_FRAMERATE, minecraft)
#ifdef WIN32
		.addOptionItem(&Options::Option::VSYNC, minecraft);
#else
		.addOptionItem(&Options::Option::PIXELS_PER_MILLIMETER, minecraft);
#endif

	// Audio
	optionPanes[3]->createOptionsGroup("options.group.audio")
		.addOptionItem(&Options::Option::MUSIC, minecraft)
		.addOptionItem(&Options::Option::SOUND, minecraft);
}

void OptionsScreen::mouseClicked( int x, int y, int buttonNum ) {
	if (currentOptionPane != NULL && y >= headerH && x >= stripW)
		currentOptionPane->mouseClicked(minecraft, x, y, buttonNum);
	else if (currentPaneIndex == PANE_ACH && buttonNum == MouseAction::ACTION_LEFT && y >= headerH && x >= stripW)
		achMap.mouseClicked(x, y);
	super::mouseClicked(x, y, buttonNum);
}

void OptionsScreen::mouseReleased( int x, int y, int buttonNum ) {
	if (currentOptionPane != NULL)
		currentOptionPane->mouseReleased(minecraft, x, y, buttonNum);
	achMap.mouseReleased();
	super::mouseReleased(x, y, buttonNum);
}

void OptionsScreen::mouseWheel( int dy ) {
	if (currentPaneIndex == PANE_ACH) { achMap.mouseWheel(dy); return; }
	const int visible = height - headerH - 8;
	int maxScroll = contentHeight() + scrollY - visible;
	if (maxScroll < 0) maxScroll = 0;
	scrollY -= dy * 12;
	if (scrollY > maxScroll) scrollY = maxScroll;
	if (scrollY < 0) scrollY = 0;
	layoutPane();
}

void OptionsScreen::tick() {
	if (LanguageButton::changed) {
		// Language changed: rebuild the screen so every label is translated
		LanguageButton::changed = false;
		commitNickname();
		minecraft->setScreen(new OptionsScreen(fromGame));
		return;
	}
	if (ActionButton::clicked >= 0) {
		const int code = ActionButton::clicked;
		ActionButton::clicked = -1;
		showPane(code);
	}
	if(currentOptionPane != NULL)
		currentOptionPane->tick(minecraft);
	super::tick();
}
