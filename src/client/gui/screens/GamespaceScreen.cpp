#include "GamespaceScreen.h"
#include <vector>
#include "StartMenuScreen.h"
#include "GamespaceSelectScreen.h"
#include "StatsScreen.h"
#include "../Font.h"
#include "../components/OptionsItem.h"
#include "../../Minecraft.h"
#include "../../gamespace/Gamespace.h"
#include "../../../locale/I18n.h"
#include "../../../platform/time.h"

GamespaceScreen::GamespaceScreen()
:	bBack(1, "Back"),
	bTop(2, ""),
	bSignIn(3, I18n::get("gs.signin")),
	bRegister(4, I18n::get("gs.register")),
	bSync(5, I18n::get("gs.sync")),
	bPick(6, I18n::get("gs.pick")),
	bNick(7, I18n::get("gs.usename")),
	bAuto(8, ""),
	bShots(9, ""),
	bStats(10, I18n::get("stats.title")),
	tfName(NULL), tfPass(NULL),
	lastSignedIn(false),
	showForm(false),
	headerH(22), panelX(7), panelY(30), panelW(100), panelH(100), statusY(0), labelX(0)
{
}

GamespaceScreen::~GamespaceScreen()
{
	delete tfName;
	delete tfPass;
}

void GamespaceScreen::init()
{
	TextField::clearFocus();
	tfName = new TextField(&name, 16, 100, 16);
	tfPass = new TextField(&password, 64, 100, 16);
	tfPass->setFreeText(true);
	tfPass->setMasked(true);

	Btn072* all[] = { &bBack, &bTop, &bSignIn, &bRegister, &bSync, &bPick, &bNick, &bAuto, &bShots, &bStats };
	for (int i = 0; i < (int)(sizeof(all) / sizeof(all[0])); ++i) {
		buttons.push_back(all[i]);
		tabButtons.push_back(all[i]);
	}
	lastSignedIn = Gamespace::get().loggedIn();
	applyState();
}

// Splits the text into lines no wider than maxW (GUI units) at the given text scale
std::vector<std::string> GamespaceScreen::wrap(const std::string& text, int maxW, float scale)
{
	std::vector<std::string> lines;
	std::string line, word;
	for (size_t i = 0; i <= text.size(); ++i) {
		if (i == text.size() || text[i] == ' ') {
			if (!word.empty()) {
				const std::string trial = line.empty() ? word : line + " " + word;
				if (!line.empty() && Ui072::textWidth(minecraft, trial, scale) > maxW) {
					lines.push_back(line);
					line = word;
				} else {
					line = trial;
				}
				word.clear();
			}
		} else {
			word += text[i];
		}
	}
	if (!line.empty()) lines.push_back(line);
	return lines;
}

void GamespaceScreen::applyState()
{
	const bool in = Gamespace::get().loggedIn();
	if (in) showForm = false;
	bTop.msg = in ? I18n::get("gs.signout") : (showForm ? "Cancel" : "Register / Sign Up");
	bSignIn.visible = bSignIn.active = bRegister.visible = bRegister.active = (!in && showForm);
	bSync.visible = bPick.visible = bNick.visible = bAuto.visible = bShots.visible = in;
	bSync.active = bPick.active = bNick.active = bAuto.active = bShots.active = in;
	bStats.visible = bStats.active = in;
#ifdef MCPE_WEB
	// the browser demo keeps no worlds or photos: nothing to synchronise
	bSync.visible = bSync.active = bPick.visible = bPick.active = false;
	bAuto.visible = bAuto.active = bShots.visible = bShots.active = false;
#endif
	if (in) password.clear();
	bAuto.msg = I18n::get("gs.autosync") + ": " + I18n::get(Gamespace::get().autoSync() ? "options.on" : "options.off");
	bShots.msg = I18n::get("gs.shots") + ": " + I18n::get(Gamespace::get().includeShots() ? "options.on" : "options.off");
	if (width > 0) setupPositions();
}

void GamespaceScreen::setupPositions()
{
	const float k = Ui072::k(width);
	headerH = (int)(22 * k);
	const int hb = headerH - 6;
	bBack.x = 3; bBack.y = 3; bBack.width = (int)(33 * k); bBack.height = hb;
	// the button on the right is as wide as its caption, but stays clear of the title in the middle
	{
		const int titleHalf = Ui072::textWidth(minecraft, "Gamespace") / 2;
		int maxW = width / 2 - titleHalf - 8;
		const int minW = (int)(40 * k);
		if (maxW < minW) maxW = minW;
		int topW = Ui072::textWidth(minecraft, bTop.msg) + (int)(16 * k);
		if (topW < minW) topW = minW;
		if (topW > maxW) topW = maxW;
		bTop.width = topW; bTop.height = hb;
		bTop.x = width - 3 - topW; bTop.y = 3;
	}

	panelX = (int)(7 * k);
	panelY = headerH + (int)(8 * k);
	panelW = width - panelX * 2;
	panelH = height - panelY - (int)(7 * k);
	labelX = panelX + 8;
	statusY = panelY + 10;

	const int pad = 8;
	const int rowH = (int)(18 * k);
	const int rowGap = 4;
	const int y0 = statusY + 14;
	if (!Gamespace::get().loggedIn()) {
		// the fields start right after the (scaled) captions, so the text never runs into them
		const std::string lbl[2] = { I18n::get("gs.account"), I18n::get("gs.password") };
		int lw = 0;
		Ui072::columnScale(minecraft, lbl, 2, (panelW - pad * 2) * 40 / 100, &lw);
		const int fieldW = panelW - pad * 2 - lw - 8;
		tfName->x = panelX + panelW - pad - fieldW; tfName->y = y0; tfName->width = fieldW; tfName->height = rowH;
		tfPass->x = tfName->x; tfPass->y = y0 + rowH + rowGap; tfPass->width = fieldW; tfPass->height = rowH;
		const int bw = (panelW - pad * 3) / 2;
		bSignIn.x = panelX + pad; bSignIn.width = bw;
		bRegister.x = panelX + pad * 2 + bw; bRegister.width = bw;
		bSignIn.y = bRegister.y = y0 + (rowH + rowGap) * 2 + 4;
		bSignIn.height = bRegister.height = rowH + 2;
	} else {
		const int bw = (panelW - pad * 3) / 2;
#ifdef MCPE_WEB
		Btn072* grid[] = { &bNick, &bStats };
		const int gridCount = 2;
#else
		Btn072* grid[] = { &bSync, &bPick, &bNick, &bAuto, &bShots, &bStats };
		const int gridCount = 6;
#endif
		for (int i = 0; i < gridCount; ++i) {
			const int col = i % 2, row = i / 2;
			Btn072* b = grid[i];
			b->width = bw;
			b->height = rowH;
			b->x = panelX + pad + col * (bw + pad);
			b->y = y0 + row * (rowH + rowGap);
		}
	}
}

void GamespaceScreen::tick()
{
	const bool in = Gamespace::get().loggedIn();
	if (in != lastSignedIn) {
		lastSignedIn = in;
		TextField::clearFocus();
		applyState();
	}
}

void GamespaceScreen::render(int xm, int ym, float a)
{
	Ui072& ui = Ui072::g();
	ui.background(minecraft, width, height);
	ui.panel(panelX, panelY, panelW, panelH);

	Gamespace& gs = Gamespace::get();
	int gx, gy;
	ui072Mouse(xm, ym, gx, gy);

	if (!gs.loggedIn() && !showForm) {
		// not signed in: what is Gamespace and how to get in
#ifdef MCPE_WEB
		static const char* para1 =
			"Gamespace is the online service of this game. Sign in to save your statistics, achievements "
			"and player name to your account. The browser demo keeps no worlds. If you are signed in on "
			"the website, you are signed in here automatically.";
		static const char* para2 = "To sign in or create an account here, press Register / Sign Up.";
#else
		static const char* para1 =
			"Gamespace is the online service of this game. Sign in to keep your worlds and photos on the "
			"server and continue playing on another computer. It also stores your statistics, achievements "
			"and player name.";
		static const char* para2 = "To sign in or create an account, press Register / Sign Up.";
#endif
		const int maxW = panelW - 16;
		float sc = Ui072::textScale(minecraft);
		std::vector<std::string> l1, l2;
		for (;;) {
			l1 = wrap(para1, maxW, sc);
			l2 = wrap(para2, maxW, sc);
			const int lines = (int)(l1.size() + l2.size());
			if ((lines * 11 + 6) * sc + 12 <= panelH || sc <= 0.8f) break;
			sc = sc > 1.0f ? 1.0f : 0.8f;
		}
		const int stepY = (int)(11 * sc);
		int ty = panelY + 10 + (int)(4 * sc);
		for (size_t i = 0; i < l1.size(); ++i, ty += stepY)
			ui.text(minecraft, l1[i], labelX, ty, Ui072::TEXT, sc);
		ty += (int)(6 * sc);
		for (size_t i = 0; i < l2.size(); ++i, ty += stepY)
			ui.text(minecraft, l2[i], labelX, ty, 0xffffe070, sc);
	} else {
		// status line
		std::string t = gs.statusText();
		if (gs.busy()) {
			static const char* dots[4] = { "", ".", "..", "..." };
			t += dots[(getTimeMs() / 400) % 4];
		}
		ui.text(minecraft, Ui072::fit(minecraft, t, panelW - 16), labelX, statusY, 0xffffe070);
		if (!gs.loggedIn()) {
			const std::string lbl[2] = { I18n::get("gs.account"), I18n::get("gs.password") };
			int lw = 0;
			const float ls = Ui072::columnScale(minecraft, lbl, 2, (panelW - 16) * 40 / 100, &lw);
			ui.text(minecraft, Ui072::fit(minecraft, lbl[0], lw, ls), labelX, tfName->y + tfName->height / 2, Ui072::TEXT, ls);
			ui.text(minecraft, Ui072::fit(minecraft, lbl[1], lw, ls), labelX, tfPass->y + tfPass->height / 2, Ui072::TEXT, ls);
			tfName->render(minecraft, gx, gy);
			tfPass->render(minecraft, gx, gy);
		}
	}

	ui.header(width, headerH);
	ui.textCentered(minecraft, "Gamespace", width / 2, headerH / 2, Ui072::TEXT);

	super::render(xm, ym, a);
}

void GamespaceScreen::buttonClicked(Button* button)
{
	Gamespace& gs = Gamespace::get();
	TextField::clearFocus();
	if (button == &bBack) {
		goBack();
	} else if (button == &bTop) {
		if (gs.loggedIn()) gs.logout();
		else { showForm = !showForm; applyState(); }
	} else if (button == &bSignIn) {
		gs.login(name, password);
	} else if (button == &bRegister) {
		gs.registerAccount(name, password);
	} else if (button == &bSync) {
		gs.syncNow(minecraft);
	} else if (button == &bPick) {
		minecraft->setScreen(new GamespaceSelectScreen());
	} else if (button == &bNick) {
		std::string u = gs.user();
		if (!u.empty()) { minecraft->options.username = u.substr(0, 16); minecraft->options.save(); }
	} else if (button == &bAuto) {
		gs.setAutoSync(!gs.autoSync());
		applyState();
	} else if (button == &bShots) {
		gs.setIncludeShots(!gs.includeShots());
		applyState();
	} else if (button == &bStats) {
		minecraft->setScreen(new StatsScreen());
	}
}

void GamespaceScreen::mouseClicked(int x, int y, int buttonNum)
{
	if (!Gamespace::get().loggedIn() && showForm) {
		tfName->mouseClicked(minecraft, x, y, buttonNum);
		if (TextField::getFocused() != tfName)
			tfPass->mouseClicked(minecraft, x, y, buttonNum);
		else
			tfPass->mouseClicked(minecraft, -1000, -1000, buttonNum);
	}
	super::mouseClicked(x, y, buttonNum);
}

void GamespaceScreen::keyPressed(int eventKey)
{
	if (TextField::getFocused() != NULL) {
		TextField::getFocused()->keyPressed(eventKey);
		return;
	}
	super::keyPressed(eventKey);
}

void GamespaceScreen::keyboardNewChar(char inputChar)
{
	if (TextField::getFocused() != NULL)
		TextField::getFocused()->charTyped(inputChar);
}

void GamespaceScreen::goBack()
{
	TextField::clearFocus();
	minecraft->screenChooser.setScreen(SCREEN_STARTMENU);
}

bool GamespaceScreen::handleBackEvent(bool isDown)
{
	if (!isDown) goBack();
	return true;
}
