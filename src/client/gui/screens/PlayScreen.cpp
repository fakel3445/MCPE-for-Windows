#include "PlayScreen.h"
#include "StartMenuScreen.h"
#include "AddServerScreen.h"
#include "ProgressScreen.h"
#include "SelectWorldScreen.h"
#include "SimpleChooseLevelScreen.h"
#include "../Font.h"
#include "../../Minecraft.h"
#include "../../ExternalServers.h"
#include "../../../locale/I18n.h"
#include "../../../platform/time.h"
#include "../../../platform/input/Mouse.h"
#include "../../../world/level/LevelSettings.h"
#include "../../../world/level/storage/ExternalFileLevelStorage.h"
#include "../../../world/level/storage/LevelData.h"
#include <algorithm>
#include <set>
#include <cstdio>

namespace {

std::string num(int n) {
	char b[16];
	sprintf(b, "%d", n);
	return b;
}

std::string timeAgo(int t)
{
	if (t <= 0) return "";
	int d = getEpochTimeS() - t;
	if (d < 0) d = 0;
	if (d < 60) return "just now";
	if (d < 3600) { int m = d / 60;    return num(m) + (m == 1 ? " minute ago" : " minutes ago"); }
	if (d < 86400) { int h = d / 3600; return num(h) + (h == 1 ? " hour ago" : " hours ago"); }
	int dd = d / 86400;
	return num(dd) + (dd == 1 ? " day ago" : " days ago");
}

std::string newWorldName(Minecraft* mc)
{
	LevelSummaryList list;
	mc->getLevelSource()->getLevelList(list);
	std::set<std::string> used;
	for (size_t i = 0; i < list.size(); ++i) { used.insert(list[i].id); used.insert(list[i].name); }
	const std::string base = I18n::get("world.defaultName");
	std::string s = base;
	for (int i = 2; used.find(s) != used.end() && i < 1000; ++i)
		s = base + " " + num(i);
	return s;
}

const int COL_LAN        = 0xff7dff7d;
const int COL_LAN_SUB    = 0xffa6d8a6;
const int COL_SERVER     = 0xff7dd3ff;
const int COL_SERVER_SUB = 0xffa6cde0;
const int COL_SUB        = 0xffd9cdc7;

} // namespace

PlayScreen::PlayScreen()
:	bBack(1, "Back"),
	bNew(2, "New"),
	bEdit(3, "Edit"),
	bCancel(4, "Cancel"),
	bAdd(5, "Add server"),
	editMode(false),
	scroll(0), pressed(-1), pressY(0), scrollAtPress(0), dragging(false),
	headerH(22), panelX(7), panelY(28), panelW(100), panelH(100), itemH(31), stride(32)
{
}

PlayScreen::~PlayScreen()
{
}

void PlayScreen::init()
{
	buttons.push_back(&bBack);
	buttons.push_back(&bNew);
	buttons.push_back(&bEdit);
	buttons.push_back(&bCancel);
	buttons.push_back(&bAdd);
	tabButtons.push_back(&bBack);
	tabButtons.push_back(&bNew);
	tabButtons.push_back(&bEdit);
	bCancel.visible = bCancel.active = false;
	bAdd.visible = bAdd.active = false;

	// look for games on the local network
	minecraft->cancelLocateMultiplayer();
	minecraft->raknetInstance->clearServerList();
	minecraft->locateMultiplayer();

	loadWorlds();
	buildEntries();
}

void PlayScreen::loadWorlds()
{
	worlds.clear();
	minecraft->getLevelSource()->getLevelList(worlds);
	std::sort(worlds.begin(), worlds.end());
}

std::string PlayScreen::lanSignature()
{
	std::string sig;
	const ServerList& l = minecraft->raknetInstance->getServerList();
	for (unsigned int i = 0; i < l.size(); ++i) {
		if (l[i].name.GetLength() == 0) continue;
		sig += l[i].name.C_String();
		sig += "@";
		sig += l[i].address.ToString(true);
		sig += ";";
	}
	return sig;
}

void PlayScreen::buildEntries()
{
	entries.clear();

	// games on the local network: "Owner|World name"
	const ServerList& lan = minecraft->raknetInstance->getServerList();
	for (unsigned int i = 0; i < lan.size(); ++i) {
		if (lan[i].name.GetLength() == 0) continue;
		std::string full = lan[i].name.C_String();
		std::string owner = full, world;
		std::string::size_type bar = full.find('|');
		if (bar != std::string::npos) { owner = full.substr(0, bar); world = full.substr(bar + 1); }
		Entry e;
		e.kind = K_LAN;
		e.lan = lan[i];
		e.title = world.empty() ? (owner + "'s game") : world;
		e.sub = owner + " - " + lan[i].address.ToString(true);
		entries.push_back(e);
	}

	// servers added by the player
	std::vector<ExternalServer> servers = ExternalServers::load(minecraft);
	for (unsigned int i = 0; i < servers.size(); ++i) {
		Entry e;
		e.kind = K_SERVER;
		e.serverIndex = (int)i;
		e.address = servers[i].address();
		e.title = servers[i].name.empty() ? servers[i].host : servers[i].name;
		e.sub = servers[i].address();
		entries.push_back(e);
	}

	// saved worlds
	for (unsigned int i = 0; i < worlds.size(); ++i) {
		Entry e;
		e.kind = K_WORLD;
		e.worldIndex = (int)i;
		e.title = worlds[i].name;
		e.sub = std::string(worlds[i].gameType == GameType::Creative ? "Creative" : "Survival");
		std::string ago = timeAgo(worlds[i].lastPlayed);
		if (!ago.empty()) e.sub += "  " + ago;
		if (editMode) {
			LevelData ld;
			std::string root = minecraft->externalStoragePath.empty() ? "." : minecraft->externalStoragePath;
			std::string dir = root + "/games/com.mojang/minecraftWorlds/" + worlds[i].id;
#ifndef DEMO_MODE // the demo has no world storage
			if (ExternalFileLevelStorage::readLevelData(dir, ld))
				e.seed = num((int)ld.getSeed());
#endif
		}
		entries.push_back(e);
	}
	lanSig = lanSignature();
	clampScroll();
}

void PlayScreen::setEditMode(bool on)
{
	editMode = on;
	bNew.visible = bNew.active = bEdit.visible = bEdit.active = !on;
	bCancel.visible = bCancel.active = on;
	bAdd.visible = bAdd.active = on;
	buildEntries();
}

void PlayScreen::setupPositions()
{
	const float k = Ui072::k(width);
	headerH = (int)(22 * k);
	const int hb = headerH - 6;
	const int bw = (int)(33 * k);
	bBack.x = 3; bBack.y = 3; bBack.width = bw; bBack.height = hb;
	bEdit.width = bw; bEdit.height = hb; bEdit.y = 3; bEdit.x = width - 3 - bw;
	bNew.width = bw; bNew.height = hb; bNew.y = 3; bNew.x = bEdit.x - 3 - bw;
	bCancel.width = (int)(40 * k); bCancel.height = hb; bCancel.y = 3; bCancel.x = width - 3 - bCancel.width;
	bAdd.width = (int)(70 * k); bAdd.height = hb; bAdd.y = 3; bAdd.x = bCancel.x - 3 - bAdd.width;

	panelX = (int)(7 * k);
	panelY = headerH + (int)(5 * k);
	panelW = width - panelX * 2;
	panelH = height - panelY - (int)(4 * k);
	itemH = (int)(31 * k);
	stride = itemH + 1;
	clampScroll();
}

int PlayScreen::maxScroll()
{
	int content = (int)entries.size() * stride + 3;
	int view = panelH - 4;
	return content > view ? content - view : 0;
}

void PlayScreen::clampScroll()
{
	if (scroll > maxScroll()) scroll = maxScroll();
	if (scroll < 0) scroll = 0;
}

int PlayScreen::rowTop(int index)
{
	return panelY + 3 + index * stride - scroll;
}

int PlayScreen::indexAt(int x, int y)
{
	if (x < panelX + 2 || x >= panelX + panelW - 2 || y < panelY + 2 || y >= panelY + panelH - 2) return -1;
	int rel = y - (panelY + 3) + scroll;
	if (rel < 0) return -1;
	int i = rel / stride;
	if (i >= (int)entries.size()) return -1;
	if (rel - i * stride >= itemH) return -1;
	return i;
}

bool PlayScreen::hitDelete(int index, int x, int y)
{
	if (!editMode || index < 0) return false;
	const Entry& e = entries[index];
	if (e.kind != K_WORLD && e.kind != K_SERVER) return false;
	const int sz = itemH - 8;
	const int bx = panelX + panelW - 4 - 4 - sz;
	const int by = rowTop(index) + 4;
	return x >= bx && x < bx + sz && y >= by && y < by + sz;
}

void PlayScreen::tick()
{
	if (lanSignature() != lanSig) buildEntries();
}

void PlayScreen::render(int xm, int ym, float a)
{
	Ui072& ui = Ui072::g();
	ui.background(minecraft, width, height);

	int gx, gy;
	ui072Mouse(xm, ym, gx, gy);

	// drag scrolling
	if (pressed >= 0 && Mouse::isButtonDown(MouseAction::ACTION_LEFT)) {
		if (!dragging && (gy - pressY > 4 || pressY - gy > 4)) dragging = true;
		if (dragging) { scroll = scrollAtPress - (gy - pressY); clampScroll(); }
	}

	ui.panel(panelX, panelY, panelW, panelH);
	ui.clip(minecraft, panelX + 2, panelY + 2, panelW - 4, panelH - 4);

	const int ix = panelX + 4;
	const int iw = panelW - 8 - (maxScroll() > 0 ? 4 : 0);
	for (int i = 0; i < (int)entries.size(); ++i) {
		const int iy = rowTop(i);
		if (iy + itemH < panelY || iy > panelY + panelH) continue;
		const Entry& e = entries[i];
		const bool inList = gy >= panelY + 2 && gy < panelY + panelH - 2;
		const bool hover = inList && gx >= ix && gx < ix + iw && gy >= iy && gy < iy + itemH;
		const bool down = hover && pressed == i && !dragging;
		ui.button(ix, iy, iw, itemH, down, true, hover && !down);

		int c1 = Ui072::TEXT, c2 = COL_SUB;
		if (e.kind == K_LAN)    { c1 = COL_LAN;    c2 = COL_LAN_SUB; }
		if (e.kind == K_SERVER) { c1 = COL_SERVER; c2 = COL_SERVER_SUB; }

		int right = ix + iw - 6;
		if (editMode && (e.kind == K_WORLD || e.kind == K_SERVER)) {
			const int sz = itemH - 8;
			const int bx = right - sz + 2, by = iy + 4;
			ui.button(bx, by, sz, sz, false, true, false);
			ui.icon(minecraft, Ui072::ICON_REDX, bx + sz / 2, by + sz / 2 - 1);
			right = bx - 6;
			if (e.kind == K_WORLD && !e.seed.empty()) {
				std::string s = "Seed: " + e.seed;
				const int sw = Ui072::textWidth(minecraft, s);
				ui.text(minecraft, s, right - sw, iy + itemH / 2, COL_SUB);
				right -= sw + 6;
			}
		}
		const int textW = right - (ix + 6);
		ui.text(minecraft, Ui072::fit(minecraft, e.title, textW), ix + 6, iy + itemH * 27 / 100, c1);
		ui.text(minecraft, Ui072::fit(minecraft, e.sub, textW), ix + 6, iy + itemH * 72 / 100, c2);
	}

	// scroll bar
	if (maxScroll() > 0) {
		const int trackH = panelH - 8;
		const int content = (int)entries.size() * stride + 3;
		int thumbH = trackH * (panelH - 4) / content;
		if (thumbH < 12) thumbH = 12;
		const int thumbY = panelY + 4 + (trackH - thumbH) * scroll / maxScroll();
		fill(panelX + panelW - 7, panelY + 4, panelX + panelW - 4, panelY + 4 + trackH, 0xff6f625e);
		fill(panelX + panelW - 7, thumbY, panelX + panelW - 4, thumbY + thumbH, Ui072::LIGHT);
	}
	ui.clipOff();

	ui.header(width, headerH);
	ui.textCentered(minecraft, I18n::get("menu.play"), width / 2, headerH / 2, Ui072::TEXT);

	super::render(xm, ym, a);
}

void PlayScreen::buttonClicked(Button* button)
{
	if (button == &bBack) {
		goBack();
	} else if (button == &bNew) {
		minecraft->cancelLocateMultiplayer();
		minecraft->setScreen(new SimpleChooseLevelScreen(newWorldName(minecraft)));
	} else if (button == &bEdit) {
		setEditMode(true);
	} else if (button == &bCancel) {
		setEditMode(false);
	} else if (button == &bAdd) {
		minecraft->cancelLocateMultiplayer();
		minecraft->setScreen(new AddServerScreen());
	}
}

void PlayScreen::mouseClicked(int x, int y, int buttonNum)
{
	super::mouseClicked(x, y, buttonNum);
	if (buttonNum != MouseAction::ACTION_LEFT) return;
	pressed = indexAt(x, y);
	pressY = y;
	scrollAtPress = scroll;
	dragging = false;
}

void PlayScreen::mouseReleased(int x, int y, int buttonNum)
{
	super::mouseReleased(x, y, buttonNum);
	if (buttonNum != MouseAction::ACTION_LEFT) return;
	const int idx = pressed;
	const bool wasDragging = dragging;
	pressed = -1;
	dragging = false;
	if (idx < 0 || wasDragging || idx >= (int)entries.size()) return;
	if (indexAt(x, y) != idx) return;
	if (editMode) {
		if (hitDelete(idx, x, y)) deleteEntry(idx);
	} else {
		activate(idx);
	}
}

void PlayScreen::mouseWheel(int dy)
{
	scroll -= dy * stride;
	clampScroll();
}

void PlayScreen::activate(int index)
{
	const Entry e = entries[index];
	switch (e.kind) {
	case K_LAN:
		if (minecraft->joinMultiplayer(e.lan))
			minecraft->setScreen(new ProgressScreen());
		break;
	case K_SERVER:
		if (minecraft->joinMultiplayerByAddress(e.address))
			minecraft->setScreen(new ProgressScreen());
		break;
	case K_WORLD:
		if (e.worldIndex >= 0 && e.worldIndex < (int)worlds.size()) {
			const LevelSummary& w = worlds[e.worldIndex];
			minecraft->cancelLocateMultiplayer();
			minecraft->selectLevel(w.id, w.name, LevelSettings::None());
			minecraft->hostMultiplayer();
			minecraft->setScreen(new ProgressScreen());
		}
		break;
	}
}

void PlayScreen::deleteEntry(int index)
{
	const Entry e = entries[index];
	if (e.kind == K_SERVER) {
		ExternalServers::remove(minecraft, e.serverIndex);
		buildEntries();
	} else if (e.kind == K_WORLD && e.worldIndex >= 0 && e.worldIndex < (int)worlds.size()) {
		minecraft->cancelLocateMultiplayer();
		minecraft->setScreen(new DeleteWorldScreen(worlds[e.worldIndex]));
	}
}

void PlayScreen::goBack()
{
	minecraft->cancelLocateMultiplayer();
	minecraft->screenChooser.setScreen(SCREEN_STARTMENU);
}

bool PlayScreen::handleBackEvent(bool isDown)
{
	if (!isDown) {
		if (editMode) setEditMode(false);
		else goBack();
	}
	return true;
}
