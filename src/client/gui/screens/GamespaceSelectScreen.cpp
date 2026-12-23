#include "GamespaceSelectScreen.h"
#include "OptionsScreen.h"
#include "GamespaceScreen.h"
#include "../Font.h"
#include "../../Minecraft.h"
#include "../../../locale/I18n.h"
#include "../../../platform/input/Keyboard.h"
#include "../../../platform/input/Mouse.h"
#include <ctime>
#include <cstdio>

GamespaceSelectScreen::GamespaceSelectScreen()
:	bBack(1, "Back"),
	bAll(2, I18n::get("gs.pick.all")),
	bUp(3, I18n::get("gs.pick.up")),
	bDown(4, I18n::get("gs.pick.down")),
	bRefresh(5, I18n::get("gs.pick.refresh")),
	bPrev(6, "<"),
	bNext(7, ">"),
	headerH(22), panelX(7), panelY(28), panelW(100), panelH(100),
	listTop(30), listBottom(100), rowH(14), statusY(100),
	loaded(false),
	pendingRefresh(false),
	page(0)
{
}

void GamespaceSelectScreen::init()
{
	buttons.push_back(&bBack);
	buttons.push_back(&bAll);
	buttons.push_back(&bUp);
	buttons.push_back(&bDown);
	buttons.push_back(&bRefresh);
	buttons.push_back(&bPrev);
	buttons.push_back(&bNext);
	Gamespace::get().refreshItems(minecraft);
}

float GamespaceSelectScreen::rowScale()
{
	return Ui072::textScale(minecraft);
}

void GamespaceSelectScreen::setupPositions()
{
	const float k = Ui072::k(width);
	headerH = (int)(22 * k);
	const int hb = headerH - 6;
	bBack.x = 3; bBack.y = 3; bBack.width = (int)(33 * k); bBack.height = hb;
	bAll.width = (int)(40 * k); bAll.height = hb; bAll.y = 3; bAll.x = width - 3 - bAll.width;

	panelX = (int)(7 * k);
	panelY = headerH + (int)(5 * k);
	panelW = width - panelX * 2;
	panelH = height - panelY - (int)(4 * k);

	// buttons along the bottom edge of the panel: < upload download refresh >
	const int bh = (int)(20 * k);
	const int by = panelY + panelH - 6 - bh;
	const int gap = 4;
	const int arrowW = bh;
	const int inner = panelW - 12;
	const int mid = inner - 2 * arrowW - 4 * gap;
	const int w = mid / 3;
	int x = panelX + 6;
	bPrev.x = x; bPrev.width = arrowW; x += arrowW + gap;
	bUp.x = x; bUp.width = w; x += w + gap;
	bDown.x = x; bDown.width = w; x += w + gap;
	bRefresh.x = x; bRefresh.width = mid - 2 * w; x += bRefresh.width + gap;
	bNext.x = x; bNext.width = arrowW;
	bPrev.y = bUp.y = bDown.y = bRefresh.y = bNext.y = by;
	bPrev.height = bUp.height = bDown.height = bRefresh.height = bNext.height = bh;

	const float sc = rowScale();
	const int statusH = (int)(8 * sc) + 4;
	statusY = by - 3 - statusH / 2;
	listBottom = by - 3 - statusH;
	listTop = panelY + 4;
	rowH = (int)(8 * sc) + 7;
}

int GamespaceSelectScreen::rowsPerPage()
{
	int n = (listBottom - listTop) / rowH;
	return n < 1 ? 1 : n;
}

int GamespaceSelectScreen::pageCount()
{
	const int per = rowsPerPage();
	return items.empty() ? 1 : ((int)items.size() + per - 1) / per;
}

void GamespaceSelectScreen::tick()
{
	if (!loaded && Gamespace::get().itemsReady()) {
		items = Gamespace::get().items();
		checked.assign(items.size(), 0);
		loaded = true;
		page = 0;
	}
	const bool idle = !Gamespace::get().busy();
	if (pendingRefresh && idle) { // a transfer finished: reload the list so the PC/Web marks are current
		pendingRefresh = false;
		Gamespace::get().refreshItems(minecraft, true);
	}
	bUp.active = bDown.active = bRefresh.active = idle;
	super::tick();
}

std::vector<GsItem> GamespaceSelectScreen::selected(bool forUpload)
{
	std::vector<GsItem> out;
	for (size_t i = 0; i < items.size() && i < checked.size(); ++i)
		if (checked[i] && (forUpload ? items[i].local : items[i].remote))
			out.push_back(items[i]);
	return out;
}

void GamespaceSelectScreen::goBack()
{
	minecraft->setScreen(new GamespaceScreen());
}

bool GamespaceSelectScreen::handleBackEvent(bool isDown)
{
	if (!isDown) goBack();
	return true;
}

void GamespaceSelectScreen::keyPressed(int eventKey)
{
	if (eventKey == Keyboard::KEY_ESCAPE) { goBack(); return; }
	super::keyPressed(eventKey);
}

void GamespaceSelectScreen::mouseWheel(int dy)
{
	const int pages = pageCount();
	if (dy > 0 && page > 0) --page;
	else if (dy < 0 && page + 1 < pages) ++page;
}

void GamespaceSelectScreen::buttonClicked(Button* button)
{
	const int pages = pageCount();
	if (button == &bBack) goBack();
	else if (button == &bPrev) { if (page > 0) --page; }
	else if (button == &bNext) { if (page + 1 < pages) ++page; }
	else if (button == &bAll) {
		bool any = false;
		for (size_t i = 0; i < checked.size(); ++i) if (!checked[i]) any = true;
		for (size_t i = 0; i < checked.size(); ++i) checked[i] = any ? 1 : 0;
	} else if (button == &bRefresh) {
		loaded = false;
		Gamespace::get().refreshItems(minecraft);
	} else if (button == &bUp) {
		std::vector<GsItem> sel = selected(true);
		Gamespace::get().transfer(minecraft, sel, true);
		loaded = false; // list is reloaded afterwards (see tick)
		pendingRefresh = true;
	} else if (button == &bDown) {
		std::vector<GsItem> sel = selected(false);
		Gamespace::get().transfer(minecraft, sel, false);
		loaded = false;
		pendingRefresh = true;
	}
}

void GamespaceSelectScreen::mouseClicked(int x, int y, int buttonNum)
{
	if (buttonNum == MouseAction::ACTION_LEFT && loaded) {
		const int per = rowsPerPage();
		const int first = page * per;
		for (int r = 0; r < per && first + r < (int)items.size(); ++r) {
			const int ry = listTop + r * rowH;
			if (y >= ry && y < ry + rowH && x >= panelX + 4 && x < panelX + panelW - 4) {
				checked[first + r] = checked[first + r] ? 0 : 1;
				return;
			}
		}
	}
	super::mouseClicked(x, y, buttonNum);
}

static std::string dateText(unsigned int t)
{
	if (!t) return "";
	time_t tt = (time_t)t;
	struct tm* lt = localtime(&tt);
	if (!lt) return "";
	char buf[32];
	strftime(buf, sizeof(buf), "%d.%m.%y", lt);
	return buf;
}

void GamespaceSelectScreen::render(int xm, int ym, float a)
{
	Ui072& ui = Ui072::g();
	ui.background(minecraft, width, height);
	ui.panel(panelX, panelY, panelW, panelH);

	int gx, gy;
	ui072Mouse(xm, ym, gx, gy);
	const float sc = rowScale();
	const int per = rowsPerPage();
	const int pages = pageCount();
	if (page >= pages) page = pages - 1;
	if (page < 0) page = 0;
	bPrev.active = page > 0;
	bNext.active = page + 1 < pages;

	const int left = panelX + 8, right = panelX + panelW - 8;
	ui.clip(minecraft, panelX + 2, panelY + 2, panelW - 4, listBottom - panelY - 2);
	if (!loaded) {
		ui.text(minecraft, Ui072::fit(minecraft, Gamespace::get().statusText(), right - left, sc), left, listTop + rowH / 2, 0xffffe070, sc);
	} else if (items.empty()) {
		ui.text(minecraft, Ui072::fit(minecraft, I18n::get("gs.pick.empty"), right - left, sc), left, listTop + rowH / 2, Ui072::TEXT_DIM, sc);
	} else {
		const int first = page * per;
		const std::string tagW = I18n::get("gs.tag.world"), tagS = I18n::get("gs.tag.shot"), tagL = I18n::get("gs.tag.lib"), markL = I18n::get("gs.tag.libmark"), tagP = I18n::get("gs.tag.photo");
		const std::string pc = I18n::get("gs.tag.pc"), web = I18n::get("gs.tag.web");
		const int cb = rowH - 6;
		for (int r = 0; r < per && first + r < (int)items.size(); ++r) {
			const int i = first + r;
			const GsItem& it = items[i];
			const int ry = listTop + r * rowH;
			const int cy = ry + rowH / 2;
			const bool hover = gx >= panelX + 4 && gx < panelX + panelW - 4 && gy >= ry && gy < ry + rowH;
			if (hover) fill(panelX + 4, ry, panelX + panelW - 4, ry + rowH, 0x30ffffff);
			else if (r % 2 == 0) fill(panelX + 4, ry, panelX + panelW - 4, ry + rowH, 0x18ffffff);

			// checkbox: dark box, green square inside when ticked
			ui.field(left, ry + 3, cb, cb, hover);
			if (checked[i]) fill(left + 2, ry + 5, left + cb - 2, ry + 3 + cb - 2, 0xff4fbf4f);

			// right side: where the item exists (+ date)
			const std::string where = (it.local ? pc : std::string()) + ((it.local && it.remote) ? "+" : "") + (it.remote ? (it.kind == 2 ? markL : web) : std::string());
			const std::string date = dateText(it.local ? it.lmtime : it.rmtime);
			const int ww = Ui072::textWidth(minecraft, where, sc);
			const int dw = Ui072::textWidth(minecraft, date, sc);
			const bool showDate = panelW > 230 + 60 * (sc - 1.0f);
			ui.text(minecraft, where, right - ww, cy, 0xff90d0ff, sc);
			if (showDate) ui.text(minecraft, date, right - ww - 8 - dw, cy, 0xffc9bfba, sc);

			// name, cut to fit
			const std::string tag = it.kind == 0 ? tagW : (it.kind == 1 ? tagS : (it.kind == 3 ? tagP : tagL));
			const std::string name = it.kind == 2 ? tag + ": " + it.title + " (" + it.author + ")" : tag + ": " + it.id;
			const int nameX = left + cb + 6;
			const int maxW = right - ww - (showDate ? dw + 8 : 0) - 8 - nameX;
			ui.text(minecraft, Ui072::fit(minecraft, name, maxW, sc), nameX, cy,
				it.kind == 0 ? 0xffffffff : (it.kind == 1 ? 0xffffe080 : (it.kind == 3 ? 0xffffb0e0 : 0xff90ee90)), sc);
		}
	}
	ui.clipOff();

	// status on the left, page number on the right, just above the buttons
	std::string st = Gamespace::get().statusText();
	if (Gamespace::get().busy()) st += "...";
	char pg[32]; sprintf(pg, "%d/%d", page + 1, pages);
	const std::string pgs = pg;
	const int pgw = Ui072::textWidth(minecraft, pgs, sc);
	ui.text(minecraft, Ui072::fit(minecraft, st, right - left - pgw - 8, sc), left, statusY, 0xffffe070, sc);
	ui.text(minecraft, pgs, right - pgw, statusY, Ui072::TEXT_DIM, sc);

	ui.header(width, headerH);
	ui.textCentered(minecraft, I18n::get("gs.pick.title"), width / 2, headerH / 2, Ui072::TEXT);

	super::render(xm, ym, a);
}
