#include "AchievementsScreen.h"
#include "GamespaceScreen.h"
#include "../Gui.h"
#include "../Font.h"
#include "../../Minecraft.h"
#include "../../Achievements.h"
#include "../../../locale/I18n.h"
#include "../../../platform/input/Mouse.h"
#include "../../renderer/entity/ItemRenderer.h"
#include "../../renderer/gles.h"
#include "../../../world/item/Item.h"
#include "../../../world/item/ItemInstance.h"
#include "../../../world/level/tile/Tile.h"
#include <string.h>
#include <stdio.h>
#include <time.h>
#include <algorithm>

namespace {

// A place on the map: column / row of the grid and the achievement it must follow
struct Node { const char* id; int col, row; const char* parent; };

const int COLS = 9, ROWS = 9;

const Node NODES[] = {
	// crafting and mining, the main road in the middle
	{ "inventory",   0, 4, 0 },
	{ "wood",        1, 4, "inventory" },
	{ "workbench",   2, 4, "wood" },
	{ "pickaxe",     3, 4, "workbench" },
	{ "furnace",     4, 4, "pickaxe" },
	{ "iron",        5, 4, "furnace" },
	{ "diamond",     6, 4, "iron" },
	{ "gift",        7, 4, "diamond" },
	{ "pickaxe2",    4, 3, "pickaxe" },
	{ "reactor_on",  7, 3, "diamond" },
	{ "reactor_off", 8, 3, "reactor_on" },
	// farming
	{ "hoe",         3, 5, "workbench" },
	{ "bread",       4, 5, "hoe" },
	{ "butcher",     5, 5, "bread" },
	// fighting
	{ "sword",       3, 6, "workbench" },
	{ "hunter",      4, 6, "sword" },
	{ "hunter2",     5, 6, "hunter" },
	{ "goodbye",     6, 6, "hunter2" },
	{ "not_friends", 7, 6, "goodbye" },
	{ "monster",     4, 7, "sword" },
	{ "nowait",      5, 7, "monster" },
	{ "sniper",      6, 7, "nowait" },
	// breaking, building, walking (above the main road)
	{ "first_break", 1, 2, "inventory" },
	{ "miner",       2, 2, "first_break" },
	{ "miner2",      3, 2, "miner" },
	{ "builder",     1, 1, "inventory" },
	{ "builder2",    2, 1, "builder" },
	{ "builder3",    3, 1, "builder2" },
	{ "walker",      1, 0, "inventory" },
	{ "walker2",     2, 0, "walker" },
	// life, storage and time (below the main road)
	{ "death",       1, 5, "inventory" },
	{ "chest",       1, 6, "inventory" },
	{ "bigchest",    1, 7, "chest" },
	{ "time1",       1, 8, "inventory" },
	{ "time2",       2, 8, "time1" },
	{ "time3",       3, 8, "time2" }
};
const int N = (int)(sizeof(NODES) / sizeof(NODES[0]));

int  g_ach[N];    // index in Achievements
int  g_parent[N]; // node of the parent, -1 for the root
int  g_icon[N];   // item or tile id drawn in the frame
bool g_double[N]; // two icons on top of each other
bool g_ready = false;

#define IS(x) (!strcmp(id, x))
int iconFor(const char* id)
{
	if (IS("inventory"))   return Item::book->id;
	if (IS("wood"))        return Tile::treeTrunk->id;
	if (IS("workbench"))   return Tile::workBench->id;
	if (IS("pickaxe"))     return Item::pickAxe_wood->id;
	if (IS("furnace"))     return Tile::furnace->id;
	if (IS("iron"))        return Item::ironIngot->id;
	if (IS("diamond"))     return Item::emerald->id;   // "emerald" is the diamond in this code base
	if (IS("gift"))        return Item::emerald->id;
	if (IS("pickaxe2"))    return Item::pickAxe_iron->id;
	if (IS("reactor_on"))  return Tile::netherReactor->id;
	if (IS("reactor_off")) return Tile::obsidian->id;
	if (IS("hoe"))         return Item::hoe_wood->id;
	if (IS("bread"))       return Item::bread->id;
	if (IS("butcher"))     return Item::beef_cooked->id;
	if (IS("sword"))       return Item::sword_wood->id;
	if (IS("hunter"))      return Item::arrow->id;
	if (IS("hunter2"))     return Item::sword_emerald->id;
	if (IS("goodbye"))     return Item::feather->id;
	if (IS("not_friends")) return Item::sword_gold->id;
	if (IS("monster"))     return Item::bone->id;
	if (IS("nowait"))      return Item::sword_stone->id;
	if (IS("sniper"))      return Item::bow->id;
	if (IS("first_break")) return Tile::dirt->id;
	if (IS("miner"))       return Item::pickAxe_stone->id;
	if (IS("miner2"))      return Item::pickAxe_emerald->id;
	if (IS("builder"))     return Tile::wood->id;
	if (IS("builder2"))    return Tile::stoneBrick->id;
	if (IS("builder3"))    return Tile::redBrick->id;
	if (IS("walker"))      return Item::boots_cloth->id;
	if (IS("walker2"))     return Item::boots_iron->id;
	if (IS("death"))       return Item::bed->id;
	if (IS("chest"))       return Tile::chest->id;
	if (IS("bigchest"))    return Tile::chest->id;
	if (IS("time1"))       return Item::clock->id;
	if (IS("time2"))       return Item::compass->id;
	if (IS("time3"))       return Item::apple_gold->id;
	return Tile::dirt->id;
}
#undef IS

void prepare()
{
	if (g_ready) return;
	g_ready = true;
	for (int i = 0; i < N; ++i) {
		g_ach[i] = -1;
		for (int j = 0; j < Achievements::COUNT; ++j)
			if (!strcmp(Achievements::id(j), NODES[i].id)) g_ach[i] = j;
		g_parent[i] = -1;
		if (NODES[i].parent)
			for (int k = 0; k < N; ++k)
				if (!strcmp(NODES[k].id, NODES[i].parent)) g_parent[i] = k;
		g_icon[i] = iconFor(NODES[i].id);
		g_double[i] = !strcmp(NODES[i].id, "bigchest");
	}
}

bool unlocked(int node) { return g_ach[node] >= 0 && Achievements::has(g_ach[node]); }

// 2 = got it, 1 = the one before it is done (can be earned now), 0 = still far away
int stateOf(int node)
{
	if (unlocked(node)) return 2;
	const int p = g_parent[node];
	if (p < 0 || unlocked(p)) return 1;
	return 0;
}

} // namespace

//
// AchievementsMap
//
AchievementsMap::AchievementsMap()
:	rx(0), ry(0), rw(100), rh(100), pitch(26), frame(20),
	panU(0), panV(0), centered(false), dragging(false), pressX(0), pressY(0),
	panAtPressU(0), panAtPressV(0)
{
}

void AchievementsMap::layout(Minecraft* mc)
{
	const float k = Ui072::k((int)(mc->width * Gui::InvGuiScale));
	pitch = (int)(26 * k);
	if (pitch < 20) pitch = 20;
	frame = pitch * 78 / 100;
}

void AchievementsMap::clampPan()
{
	float px = panU * pitch, py = panV * pitch;
	const float minX = (float)(rw - (COLS - 1) * pitch - pitch), maxX = (float)pitch;
	const float minY = (float)(rh - (ROWS - 1) * pitch - pitch), maxY = (float)pitch;
	if (minX > maxX) px = (minX + maxX) / 2; else px = std::max(minX, std::min(maxX, px));
	if (minY > maxY) py = (minY + maxY) / 2; else py = std::max(minY, std::min(maxY, py));
	panU = px / pitch;
	panV = py / pitch;
}

void AchievementsMap::nodeCenter(int node, int& cx, int& cy)
{
	cx = rx + (int)(panU * pitch) + NODES[node].col * pitch;
	cy = ry + (int)(panV * pitch) + NODES[node].row * pitch;
}

int AchievementsMap::nodeAt(int mx, int my)
{
	if (mx < rx || mx >= rx + rw || my < ry || my >= ry + rh) return -1;
	for (int i = 0; i < N; ++i) {
		int cx, cy;
		nodeCenter(i, cx, cy);
		if (mx >= cx - frame / 2 && mx < cx + (frame + 1) / 2 && my >= cy - frame / 2 && my < cy + (frame + 1) / 2)
			return i;
	}
	return -1;
}

void AchievementsMap::mouseClicked(int mx, int my)
{
	if (mx < rx || mx >= rx + rw || my < ry || my >= ry + rh) return;
	dragging = true;
	pressX = mx; pressY = my;
	panAtPressU = panU; panAtPressV = panV;
}

void AchievementsMap::mouseReleased()
{
	dragging = false;
}

void AchievementsMap::mouseWheel(int dy)
{
	panV += dy * 0.5f;
	clampPan();
}

void AchievementsMap::render(Minecraft* mc, int x, int y, int w, int h, int mx, int my)
{
	prepare();
	Ui072& ui = Ui072::g();
	rx = x; ry = y; rw = w; rh = h;
	layout(mc);

	if (!centered) {
		panU = ((float)w / 2) / pitch - (COLS - 1) / 2.0f;
		panV = ((float)h / 2) / pitch - (ROWS - 1) / 2.0f;
		centered = true;
	}
	if (dragging && Mouse::isButtonDown(MouseAction::ACTION_LEFT)) {
		panU = panAtPressU + (float)(mx - pressX) / pitch;
		panV = panAtPressV + (float)(my - pressY) / pitch;
	} else {
		dragging = false;
	}
	clampPan();

	glDisable2(GL_DEPTH_TEST);
	ui.clip(mc, x, y, w, h);

	// lines: the dark ones first so that the bright ones stay on top where they share a piece of the road
	const int T = pitch >= 36 ? 3 : 2;
	for (int pass = 0; pass < 3; ++pass) {
		for (int i = 0; i < N; ++i) {
			const int p = g_parent[i];
			if (p < 0) continue;
			int lineState = 0;
			if (unlocked(i) && unlocked(p)) lineState = 2;
			else if (unlocked(p)) lineState = 1;
			if (lineState != pass) continue;
			const int col = lineState == 2 ? 0xfff2e8c8 : (lineState == 1 ? 0xff8c8478 : 0xff3a3436);
			int px, py, cx, cy;
			nodeCenter(p, px, py);
			nodeCenter(i, cx, cy);
			// from the parent straight up / down to the row of the child, then sideways
			fill(px - T / 2, std::min(py, cy) - T / 2, px - T / 2 + T, std::max(py, cy) + T / 2 + 1, col);
			fill(std::min(px, cx) - T / 2, cy - T / 2, std::max(px, cx) + T / 2 + 1, cy - T / 2 + T, col);
		}
	}

	const int hover = dragging ? -1 : nodeAt(mx, my);
	const int iconSize = frame - 4;
	const float s = iconSize / 16.0f;
	for (int i = 0; i < N; ++i) {
		int cx, cy;
		nodeCenter(i, cx, cy);
		const int fx = cx - frame / 2, fy = cy - frame / 2;
		if (fx + frame < x || fx > x + w || fy + frame < y || fy > y + h) continue;
		const int st = stateOf(i);
		if (st == 2)      ui.button(fx, fy, frame, frame, false, true, hover == i);
		else if (st == 1) ui.button(fx, fy, frame, frame, false, false, false);
		else              ui.button(fx, fy, frame, frame, true, true, false);
		if (hover == i) {
			// thin outline so that the frame under the mouse is easy to see
			const int oc = 0xffffe070;
			fill(fx - 1, fy - 1, fx + frame + 1, fy, oc);
			fill(fx - 1, fy + frame, fx + frame + 1, fy + frame + 1, oc);
			fill(fx - 1, fy, fx, fy + frame, oc);
			fill(fx + frame, fy, fx + frame + 1, fy + frame, oc);
		}

		ItemInstance inst(g_icon[i], 1, 0);
		glPushMatrix();
		if (g_double[i]) {
			const float s2 = s * 0.75f;
			glTranslatef((float)(fx + 2), (float)(fy + 1), 0);
			glScalef(s2, s2, 1);
			ItemRenderer::renderGuiItem(mc->font, mc->textures, &inst, 0, 0, 16, 16, true);
			glTranslatef(iconSize * 0.25f / s2, iconSize * 0.25f / s2, 0);
			ItemRenderer::renderGuiItem(mc->font, mc->textures, &inst, 0, 0, 16, 16, true);
		} else {
			glTranslatef((float)(fx + 2), (float)(fy + 2), 0);
			glScalef(s, s, 1);
			ItemRenderer::renderGuiItem(mc->font, mc->textures, &inst, 0, 0, 16, 16, true);
		}
		glPopMatrix();
		glColor4f2(1, 1, 1, 1);
		// dim what is not earned yet
		if (st < 2)
			fill(fx + 2, fy + 2, fx + frame - 2, fy + frame - 2, st == 1 ? 0x80141214 : 0xc0141214);
	}
	ui.clipOff();

	if (hover >= 0) drawTooltip(mc, hover, mx, my);
}

void AchievementsMap::drawTooltip(Minecraft* mc, int node, int mx, int my)
{
	Ui072& ui = Ui072::g();
	const int a = g_ach[node];
	if (a < 0) return;
	const std::string key = std::string("ach.") + Achievements::id(a);
	const std::string name = I18n::get(key + ".name");
	const std::string desc = I18n::get(key + ".desc");
	std::string when;
	if (Achievements::has(a) && Achievements::when(a) > 1) {
		time_t tt = (time_t)Achievements::when(a);
		struct tm* lt = localtime(&tt);
		if (lt) {
			char buf[32];
			strftime(buf, sizeof(buf), "%d.%m.%Y %H:%M", lt);
			when = buf;
		}
	}

	float sc = Ui072::textScale(mc);
	if (sc > 1.25f) sc = 1.25f;
	const float k = Ui072::k((int)(mc->width * Gui::InvGuiScale));
	int maxW = (int)(170 * k);
	if (maxW > rw - 12) maxW = rw - 12;
	if (maxW < 60) maxW = 60;
	const std::vector<std::string> lines = Ui072::wrap(mc, desc, maxW - 10, sc);

	int tipW = Ui072::textWidth(mc, name, sc);
	for (size_t i = 0; i < lines.size(); ++i) tipW = std::max(tipW, Ui072::textWidth(mc, lines[i], sc));
	if (!when.empty()) tipW = std::max(tipW, Ui072::textWidth(mc, when, sc));
	tipW += 10;
	if (tipW > maxW) tipW = maxW;

	const int lineH = (int)(10 * sc + 0.5f);
	const int rows = 1 + (int)lines.size() + (when.empty() ? 0 : 1);
	const int tipH = 8 + rows * lineH + 2;

	int tx = mx + 10, ty = my - 4;
	if (tx + tipW > rx + rw - 2) tx = mx - tipW - 6;
	if (tx < rx + 2) tx = rx + 2;
	if (ty + tipH > ry + rh - 2) ty = ry + rh - 2 - tipH;
	if (ty < ry + 2) ty = ry + 2;

	fill(tx - 1, ty - 1, tx + tipW + 1, ty + tipH + 1, 0xffbdb2ac);
	fill(tx, ty, tx + tipW, ty + tipH, 0xf0161315);
	int cy = ty + 4 + lineH / 2;
	ui.text(mc, Ui072::fit(mc, name, tipW - 8, sc), tx + 5, cy, Achievements::has(a) ? 0xffffd060 : 0xffffffff, sc);
	cy += lineH + 2;
	for (size_t i = 0; i < lines.size(); ++i, cy += lineH)
		ui.text(mc, lines[i], tx + 5, cy, 0xffc9bfba, sc);
	if (!when.empty())
		ui.text(mc, when, tx + 5, cy, 0xff8fd18f, sc);
}

//
// AchievementsScreen
//
AchievementsScreen::AchievementsScreen()
:	bBack(1, "Back"), headerH(22)
{
}

void AchievementsScreen::init()
{
	buttons.push_back(&bBack);
	tabButtons.push_back(&bBack);
}

void AchievementsScreen::setupPositions()
{
	const float k = Ui072::k(width);
	headerH = (int)(22 * k);
	bBack.x = 3; bBack.y = 3; bBack.width = (int)(33 * k); bBack.height = headerH - 6;
}

void AchievementsScreen::render(int xm, int ym, float a)
{
	Ui072& ui = Ui072::g();
	renderDirtBackground(0);
	map.render(minecraft, 0, headerH, width, height - headerH, xm, ym);

	ui.header(width, headerH);
	char head[96];
	sprintf(head, "%s  %d/%d", I18n::get("ach.title").c_str(), Achievements::count(), (int)Achievements::COUNT);
	ui.textCentered(minecraft, head, width / 2, headerH / 2, Ui072::TEXT);
	super::render(xm, ym, a);
}

void AchievementsScreen::buttonClicked(Button* button)
{
	if (button == &bBack) minecraft->setScreen(new GamespaceScreen());
}

void AchievementsScreen::mouseClicked(int x, int y, int buttonNum)
{
	if (buttonNum == MouseAction::ACTION_LEFT && y >= headerH) map.mouseClicked(x, y);
	super::mouseClicked(x, y, buttonNum);
}

void AchievementsScreen::mouseReleased(int x, int y, int buttonNum)
{
	map.mouseReleased();
	super::mouseReleased(x, y, buttonNum);
}

void AchievementsScreen::mouseWheel(int dy)
{
	map.mouseWheel(dy);
}

bool AchievementsScreen::handleBackEvent(bool isDown)
{
	if (!isDown) minecraft->setScreen(new GamespaceScreen());
	return true;
}
