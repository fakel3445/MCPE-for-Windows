#include "StatsScreen.h"
#include "GamespaceScreen.h"
#include "../../../locale/I18n.h"
#include "../../Minecraft.h"
#include "../../Stats.h"
#include <stdio.h>

StatsScreen::StatsScreen()
:	bBack(1, "Back"), headerH(22), panelX(7), panelY(28), panelW(100), panelH(100)
{
}

void StatsScreen::init() {
	buttons.push_back(&bBack);
	tabButtons.push_back(&bBack);
}

void StatsScreen::setupPositions() {
	const float k = Ui072::k(width);
	headerH = (int)(22 * k);
	bBack.x = 3; bBack.y = 3; bBack.width = (int)(33 * k); bBack.height = headerH - 6;
	panelX = (int)(7 * k);
	panelY = headerH + (int)(5 * k);
	panelW = width - panelX * 2;
	panelH = height - panelY - (int)(4 * k);
}

static std::string num(unsigned int v) { char b[16]; sprintf(b, "%u", v); return b; }

void StatsScreen::render(int xm, int ym, float a) {
	Ui072& ui = Ui072::g();
	ui.background(minecraft, width, height);
	ui.panel(panelX, panelY, panelW, panelH);

	struct Row { const char* key; std::string val; };
	Row rows[] = {
		{ "stats.playtime", Stats::formatPlayTime() },
		{ "stats.broken",   num(Stats::blocksBroken) },
		{ "stats.placed",   num(Stats::blocksPlaced) },
		{ "stats.mobs",     num(Stats::mobsKilled) },
		{ "stats.deaths",   num(Stats::deaths) },
		{ "stats.distance", num(Stats::distanceBlocks) }
	};
	const int count = (int)(sizeof(rows) / sizeof(rows[0]));

	// the text grows with the window but never beyond what fits into the panel
	float sc = Ui072::textScale(minecraft);
	int rowH = (int)(8 * sc) + 9;
	while (count * rowH + 8 > panelH - 4 && sc > 0.7f) {
		sc -= 0.1f;
		rowH = (int)(8 * sc) + 9;
	}

	const int left = panelX + 10, right = panelX + panelW - 10;
	int y = panelY + 4;
	for (int i = 0; i < count; ++i, y += rowH) {
		if (i % 2 == 0) fill(panelX + 4, y, panelX + panelW - 4, y + rowH, 0x18ffffff);
		const int cy = y + rowH / 2;
		const int vw = Ui072::textWidth(minecraft, rows[i].val, sc);
		ui.text(minecraft, Ui072::fit(minecraft, I18n::get(rows[i].key), right - left - vw - 10, sc), left, cy, Ui072::TEXT_DIM, sc);
		ui.text(minecraft, rows[i].val, right - vw, cy, Ui072::TEXT, sc);
	}

	ui.header(width, headerH);
	ui.textCentered(minecraft, I18n::get("stats.title"), width / 2, headerH / 2, Ui072::TEXT);
	super::render(xm, ym, a);
}

void StatsScreen::buttonClicked(Button* button) {
	if (button == &bBack) minecraft->setScreen(new GamespaceScreen());
}

bool StatsScreen::handleBackEvent(bool isDown) {
	if (!isDown) minecraft->setScreen(new GamespaceScreen());
	return true;
}
