#include "AddServerScreen.h"
#include "../Font.h"
#include "../components/OptionsItem.h"
#include "../../Minecraft.h"
#include "../../ExternalServers.h"
#include "../../../locale/I18n.h"
#include <cstdlib>

AddServerScreen::AddServerScreen()
:	bBack(1, "Back"),
	bSave(2, "Save"),
	tfName(NULL), tfHost(NULL), tfPort(NULL),
	port("19132"),
	headerH(22), panelX(7), panelY(30), panelW(100), panelH(100), labelX(0)
{
}

AddServerScreen::~AddServerScreen()
{
	delete tfName;
	delete tfHost;
	delete tfPort;
}

void AddServerScreen::init()
{
	TextField::clearFocus();
	tfName = new TextField(&name, 24, 100, 16);
	tfHost = new TextField(&host, 60, 100, 16);
	tfPort = new TextField(&port, 5, 100, 16);
	tfName->setFreeText(true);
	tfHost->setFreeText(true);
	buttons.push_back(&bBack);
	buttons.push_back(&bSave);
	tabButtons.push_back(&bBack);
	tabButtons.push_back(&bSave);
}

void AddServerScreen::setupPositions()
{
	const float k = Ui072::k(width);
	headerH = (int)(22 * k);
	bBack.x = 3; bBack.y = 3; bBack.width = (int)(33 * k); bBack.height = headerH - 6;
	bSave.width = (int)(33 * k); bSave.height = headerH - 6; bSave.x = width - 3 - bSave.width; bSave.y = 3;

	panelX = (int)(7 * k);
	panelY = headerH + (int)(8 * k);
	panelW = width - panelX * 2;
	panelH = (int)(86 * k);
	labelX = panelX + 8;
	const std::string lbl[3] = { "Server name", "Address", "Port" };
	int lw = 0;
	Ui072::columnScale(minecraft, lbl, 3, (panelW - 16) * 40 / 100, &lw);
	const int fieldW = panelW - 16 - lw - 8;
	const int fh = (int)(18 * k);
	int y = panelY + 10;
	TextField* tf[3] = { tfName, tfHost, tfPort };
	for (int i = 0; i < 3; ++i) {
		tf[i]->width = fieldW; tf[i]->height = fh;
		tf[i]->x = panelX + panelW - 8 - fieldW;
		tf[i]->y = y;
		y += fh + 8;
	}
}

void AddServerScreen::render(int xm, int ym, float a)
{
	Ui072& ui = Ui072::g();
	ui.background(minecraft, width, height);
	ui.panel(panelX, panelY, panelW, panelH);

	int gx, gy;
	ui072Mouse(xm, ym, gx, gy);
	const std::string labels[3] = { "Server name", "Address", "Port" };
	int lw = 0;
	const float ls = Ui072::columnScale(minecraft, labels, 3, (panelW - 16) * 40 / 100, &lw);
	TextField* tf[3] = { tfName, tfHost, tfPort };
	for (int i = 0; i < 3; ++i) {
		ui.text(minecraft, Ui072::fit(minecraft, labels[i], lw, ls), labelX, tf[i]->y + tf[i]->height / 2, Ui072::TEXT, ls);
		tf[i]->render(minecraft, gx, gy);
	}

	ui.header(width, headerH);
	ui.textCentered(minecraft, "Add Server", width / 2, headerH / 2, Ui072::TEXT);

	bSave.active = !host.empty();
	super::render(xm, ym, a);
}

void AddServerScreen::save()
{
	if (host.empty()) return;
	ExternalServer s;
	s.host = host;
	// allow "host:port" in the address field
	std::string::size_type c = s.host.rfind(':');
	int p = atoi(port.c_str());
	if (c != std::string::npos && s.host.find(':') == c) {
		int p2 = atoi(s.host.substr(c + 1).c_str());
		s.host = s.host.substr(0, c);
		if (p2 > 0) p = p2;
	}
	while (!s.host.empty() && s.host[0] == ' ') s.host.erase(0, 1);
	while (!s.host.empty() && s.host[s.host.size() - 1] == ' ') s.host.erase(s.host.size() - 1, 1);
	if (s.host.empty()) return;
	if (p <= 0 || p > 65535) p = 19132;
	s.port = p;
	s.name = name.empty() ? s.host : name;
	ExternalServers::add(minecraft, s);
	goBack();
}

void AddServerScreen::buttonClicked(Button* button)
{
	TextField::clearFocus();
	if (button == &bBack) goBack();
	else if (button == &bSave) save();
}

void AddServerScreen::mouseClicked(int x, int y, int buttonNum)
{
	TextField* tf[3] = { tfName, tfHost, tfPort };
	for (int i = 0; i < 3; ++i) tf[i]->mouseClicked(minecraft, x, y, buttonNum);
	// a click inside one field must not take the focus away again
	super::mouseClicked(x, y, buttonNum);
}

void AddServerScreen::keyPressed(int eventKey)
{
	if (TextField::getFocused() != NULL) {
		if (eventKey == 13 && TextField::getFocused() == tfPort) { TextField::clearFocus(); save(); return; }
		TextField::getFocused()->keyPressed(eventKey);
		return;
	}
	super::keyPressed(eventKey);
}

void AddServerScreen::keyboardNewChar(char inputChar)
{
	if (TextField::getFocused() != NULL)
		TextField::getFocused()->charTyped(inputChar);
}

void AddServerScreen::goBack()
{
	TextField::clearFocus();
	minecraft->screenChooser.setScreen(SCREEN_SELECTWORLD);
}

bool AddServerScreen::handleBackEvent(bool isDown)
{
	if (!isDown) goBack();
	return true;
}
