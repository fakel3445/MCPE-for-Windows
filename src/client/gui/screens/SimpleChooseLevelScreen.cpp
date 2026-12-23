#include "SimpleChooseLevelScreen.h"
#include "ProgressScreen.h"
#include "ScreenChooser.h"
#include "../Font.h"
#include "../../Minecraft.h"
#include "../../../world/level/LevelSettings.h"
#include "../../../platform/time.h"
#include "../../../util/Mth.h"
#include "../../../util/StringUtils.h"
#include "../components/OptionsItem.h"
#include "../../../locale/I18n.h"
#include <cstdio>

SimpleChooseLevelScreen::SimpleChooseLevelScreen(const std::string& levelName)
:	bBack(1, "Back"),
	bCreative(2, I18n::get("world.creative")),
	bSurvival(3, I18n::get("world.survival")),
	bGenerate(4, "Generate World"),
	creative(true),
	hasChosen(false),
	levelName(levelName),
	tfName(0),
	tfSeed(0),
	headerH(22), panelX(7), panelY(30), panelW(100), panelH(100), labelX(0)
{
}

SimpleChooseLevelScreen::~SimpleChooseLevelScreen()
{
	delete tfName;
	delete tfSeed;
}

void SimpleChooseLevelScreen::init()
{
	TextField::clearFocus();
	tfName = new TextField(&levelName, 24, 140, 16);
	tfName->setFreeText(true);
	tfSeed = new TextField(&seedText, 20, 140, 16);
	tfSeed->setFreeText(true);

	buttons.push_back(&bBack);
	buttons.push_back(&bCreative);
	buttons.push_back(&bSurvival);
	buttons.push_back(&bGenerate);
	tabButtons.push_back(&bBack);
	tabButtons.push_back(&bCreative);
	tabButtons.push_back(&bSurvival);
	tabButtons.push_back(&bGenerate);
	bCreative.toggled = creative;
	bSurvival.toggled = !creative;
}

void SimpleChooseLevelScreen::setupPositions()
{
	const float k = Ui072::k(width);
	headerH = (int)(22 * k);
	bBack.x = 3; bBack.y = 3; bBack.width = (int)(33 * k); bBack.height = headerH - 6;

	panelX = (int)(7 * k);
	panelY = headerH + (int)(5 * k);
	panelW = width - panelX * 2;
	panelH = height - panelY - (int)(4 * k);
	labelX = panelX + 8;

	const int fh = (int)(18 * k);
	const std::string lbl[2] = { "Name", "Seed" };
	int lw = 0;
	Ui072::columnScale(minecraft, lbl, 2, (panelW - 16) * 40 / 100, &lw);
	const int fieldW = panelW - 16 - lw - 8;
	int y = panelY + 8;
	tfName->width = tfSeed->width = fieldW;
	tfName->height = tfSeed->height = fh;
	tfName->x = tfSeed->x = panelX + panelW - 8 - fieldW;
	tfName->y = y;
	tfSeed->y = y + fh + 6;
	y = tfSeed->y + fh + 8;

	const int bw = (panelW - 24) / 2;
	const int bh = (int)(20 * k);
	bCreative.width = bSurvival.width = bw;
	bCreative.height = bSurvival.height = bh;
	bCreative.x = panelX + 8;
	bSurvival.x = panelX + 16 + bw;
	bCreative.y = bSurvival.y = y;

	bGenerate.height = (int)(22 * k);
	bGenerate.width = panelW - 16;
	bGenerate.x = panelX + 8;
	bGenerate.y = panelY + panelH - 8 - bGenerate.height;
}

void SimpleChooseLevelScreen::render( int xm, int ym, float a )
{
	Ui072& ui = Ui072::g();
	ui.background(minecraft, width, height);
	ui.panel(panelX, panelY, panelW, panelH);

	int gx, gy;
	ui072Mouse(xm, ym, gx, gy);
	const std::string lbl[2] = { "Name", "Seed" };
	int lw = 0;
	const float ls = Ui072::columnScale(minecraft, lbl, 2, (panelW - 16) * 40 / 100, &lw);
	ui.text(minecraft, lbl[0], labelX, tfName->y + tfName->height / 2, Ui072::TEXT, ls);
	ui.text(minecraft, lbl[1], labelX, tfSeed->y + tfSeed->height / 2, Ui072::TEXT, ls);
	tfName->render(minecraft, gx, gy);
	tfSeed->render(minecraft, gx, gy);

	// description of the selected mode
	const std::string desc = I18n::get(creative ? "world.creative.desc" : "world.survival.desc");
	const int dy = bCreative.y + bCreative.height + 7;
	if (dy + 8 < bGenerate.y)
		ui.textCentered(minecraft, Ui072::fit(minecraft, desc, panelW - 16), width / 2, dy + 4, Ui072::TEXT_DIM);

	ui.header(width, headerH);
	ui.textCentered(minecraft, "Create a Local Game", width / 2, headerH / 2, Ui072::TEXT);

	Screen::render(xm, ym, a);
}

void SimpleChooseLevelScreen::mouseClicked(int x, int y, int buttonNum)
{
	tfName->mouseClicked(minecraft, x, y, buttonNum);
	if (TextField::getFocused() == NULL || TextField::getFocused() != tfName)
		tfSeed->mouseClicked(minecraft, x, y, buttonNum);
	Screen::mouseClicked(x, y, buttonNum);
}

void SimpleChooseLevelScreen::keyPressed(int eventKey)
{
	if (TextField::getFocused() != NULL) {
		if (eventKey == 13 && TextField::getFocused() == tfSeed) { TextField::clearFocus(); generate(); return; }
		TextField::getFocused()->keyPressed(eventKey);
		return;
	}
	Screen::keyPressed(eventKey);
}

void SimpleChooseLevelScreen::keyboardNewChar(char c)
{
	if (TextField::getFocused() != NULL)
		TextField::getFocused()->charTyped(c);
}

void SimpleChooseLevelScreen::buttonClicked( Button* button )
{
	if (button == &bBack) {
		goBack();
	} else if (button == &bCreative) {
		creative = true;
		bCreative.toggled = true; bSurvival.toggled = false;
	} else if (button == &bSurvival) {
		creative = false;
		bCreative.toggled = false; bSurvival.toggled = true;
	} else if (button == &bGenerate) {
		generate();
	}
}

void SimpleChooseLevelScreen::generate()
{
	if (hasChosen)
		return;

	const int gameType = creative ? GameType::Creative : GameType::Survival;

	TextField::clearFocus();
	std::string name = Util::stringTrim(levelName);
	if (name.empty()) name = "World";
	std::string id = name;
	static const char bad[] = "/\\:*?\"<>|";
	for (size_t i = 0; i < sizeof(bad) - 1; ++i)
		id = Util::stringReplace(id, std::string(1, bad[i]), "");
	if (id.empty()) id = "no_name";
	std::string levelId = getUniqueLevelName(id);

	int seed = getEpochTimeS();
	std::string seedString = Util::stringTrim(seedText);
	if (!seedString.empty()) {
		int tmp;
		if (sscanf(seedString.c_str(), "%d", &tmp) > 0) seed = tmp;
		else seed = Util::hashCode(seedString);
	}
	LevelSettings settings(seed, gameType);
	minecraft->selectLevel(levelId, name, settings);
	minecraft->hostMultiplayer();
	minecraft->setScreen(new ProgressScreen());
	hasChosen = true;
}

void SimpleChooseLevelScreen::goBack()
{
	TextField::clearFocus();
	minecraft->screenChooser.setScreen(SCREEN_SELECTWORLD);
}

bool SimpleChooseLevelScreen::handleBackEvent(bool isDown) {
	if (!isDown)
		goBack();
	return true;
}
