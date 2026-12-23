#include "PauseScreen.h"
#include "../../../locale/I18n.h"
#include "StartMenuScreen.h"
#include "OptionsScreen.h"
#include "../Font.h"
#include "../../Minecraft.h"
#include "../../../util/Mth.h"
#include "../../../network/RakNetInstance.h"
#include "../../../network/ServerSideNetworkHandler.h"
#include "../../../world/level/Level.h"
#include "../../../world/entity/player/Player.h"

PauseScreen::PauseScreen(bool wasBackPaused)
:	visibleTime(0),
	wasBackPaused(wasBackPaused),
	bContinue(1, I18n::get("pause.backToGame")),
	bOptions(2, I18n::get("options.title")),
	bQuit(3, I18n::get("pause.quitToTitle")),
	bExtra(4, ""),
	extra(EXTRA_NONE),
	colX(16), colW(125), btnH(22), stride(28), titleY(30), listX(179), listY(16), listW(125), listH(100)
{
}

PauseScreen::~PauseScreen() {
}

void PauseScreen::init() {
	buttons.push_back(&bContinue);
	buttons.push_back(&bOptions);
	buttons.push_back(&bQuit);
	tabButtons.push_back(&bContinue);
	tabButtons.push_back(&bOptions);
	tabButtons.push_back(&bQuit);

	// additional item: server visibility (host) or copying the map (guest)
	extra = EXTRA_NONE;
	#if !defined(APPLE_DEMO_PROMOTION) && !defined(RPI)
	if (minecraft->raknetInstance) {
		if (minecraft->raknetInstance->isServer()) {
			extra = EXTRA_VISIBILITY;
			updateServerVisibilityText();
		} else {
			#if !defined(DEMO_MODE)
			extra = EXTRA_COPY;
			bExtra.msg = I18n::get("pause.quitAndCopy");
			#endif
		}
	}
	#endif
	if (extra != EXTRA_NONE) {
		buttons.push_back(&bExtra);
		tabButtons.push_back(&bExtra);
	}
}

void PauseScreen::setupPositions() {
	const float k = Ui072::k(width);
	colW = (int)(125 * k);
	btnH = (int)(22 * k);
	stride = (int)(28 * k);
	colX = (int)(16 * k);
	titleY = (int)(height * 30 / 157);
	int top = (int)(height * 42 / 157);
	if (top < titleY + 8) top = titleY + 8;
	const int rows = extra == EXTRA_NONE ? 3 : 4;
	if (top + stride * (rows - 1) + btnH > height - 18) {
		top = height - 18 - stride * (rows - 1) - btnH;
		if (top < titleY + 8) top = titleY + 8;
	}

	Btn072* col[4] = { &bContinue, &bOptions, &bQuit, &bExtra };
	for (int i = 0; i < 4; ++i) {
		col[i]->x = colX;
		col[i]->y = top + i * stride;
		col[i]->width = colW;
		col[i]->height = btnH;
	}

	listW = colW;
	listX = width - colX - listW;
	listY = (int)(16 * k);
	listH = height - listY - (int)(19 * k);
}

void PauseScreen::tick() {
	super::tick();
	visibleTime++;
}

void PauseScreen::render(int xm, int ym, float a) {
	renderBackground();

	Ui072& ui = Ui072::g();
	ui.textCentered(minecraft, "Game menu", colX + colW / 2, titleY, Ui072::TEXT);

	// list of players
	fill(listX, listY, listX + listW, listY + listH, 0x60000000);
	fill(listX, listY, listX + listW, listY + 1, 0x80101010);
	fill(listX, listY + listH - 1, listX + listW, listY + listH, 0x80101010);
	fill(listX, listY, listX + 1, listY + listH, 0x80101010);
	fill(listX + listW - 1, listY, listX + listW, listY + listH, 0x80101010);
	const int rowH = (int)(14 * Ui072::k(width));
	int row = 0;
	if (minecraft->level) {
		const PlayerList& players = minecraft->level->players;
		for (size_t i = 0; i < players.size(); ++i) {
			Player* p = players[i];
			if (!p || p->name.empty()) continue;
			const int ry = listY + 1 + row * rowH;
			if (ry + rowH > listY + listH) break;
			ui.text(minecraft, Ui072::fit(minecraft, p->name, listW - 8), listX + 4, ry + rowH / 2, 0xffa0a0a0);
			fill(listX + 1, ry + rowH - 1, listX + listW - 1, ry + rowH, 0x60101010);
			++row;
		}
	}

	super::render(xm, ym, a);
}

void PauseScreen::buttonClicked(Button* button) {
	if (button == &bContinue) {
		minecraft->setScreen(NULL);
	} else if (button == &bOptions) {
		minecraft->setScreen(new OptionsScreen(true));
	} else if (button == &bQuit) {
		minecraft->leaveGame();
	} else if (button == &bExtra) {
		if (extra == EXTRA_COPY) {
			minecraft->leaveGame(true);
		} else if (extra == EXTRA_VISIBILITY) {
			if (minecraft->raknetInstance && minecraft->netCallback && minecraft->raknetInstance->isServer()) {
				ServerSideNetworkHandler* ss = (ServerSideNetworkHandler*) minecraft->netCallback;
				bool allows = !ss->allowsIncomingConnections();
				ss->allowIncomingConnections(allows);
				updateServerVisibilityText();
			}
		}
	}
}

void PauseScreen::updateServerVisibilityText()
{
	if (!minecraft->raknetInstance || !minecraft->raknetInstance->isServer() || !minecraft->netCallback)
		return;

	ServerSideNetworkHandler* ss = (ServerSideNetworkHandler*) minecraft->netCallback;
	bExtra.msg = ss->allowsIncomingConnections()?
		"Server is visible"
	:   "Server is invisible";
}
