#include "StartMenuScreen.h"
#include "SelectWorldScreen.h"
#include "ProgressScreen.h"
#include "JoinGameScreen.h"
#include "OptionsScreen.h"
#include "GamespaceScreen.h"
#include "InvalidLicenseScreen.h"

#include "../../../util/Mth.h"

#include "../Font.h"

#include "../../Minecraft.h"
#include "../../../locale/I18n.h"
#ifdef WIN32
void platformRequestQuit();
#endif
#include "../../renderer/Tesselator.h"
#include "../../../AppPlatform.h"
#include "../../../LicenseCodes.h"
#include "SimpleChooseLevelScreen.h"
#include "../../renderer/Textures.h"
#include "../../../SharedConstants.h"

StartMenuScreen::StartMenuScreen()
:	bPlay(      2, 0, 0, 100, 29, I18n::get("menu.play")),
	bGamespace( 3, 0, 0, 100, 29, "Gamespace"),
	bOptions(   4, 0, 0,  29, 29, "")
{
	bOptions.icon = Ui072::ICON_WRENCH;
}

StartMenuScreen::~StartMenuScreen()
{
}

void StartMenuScreen::init()
{
	buttons.push_back(&bPlay);
	buttons.push_back(&bGamespace);
	buttons.push_back(&bOptions);

	tabButtons.push_back(&bPlay);
	tabButtons.push_back(&bGamespace);
	tabButtons.push_back(&bOptions);

	std::string versionString = Common::getGameVersionString();
	footer = versionString; // the copyright goes on the second line (see render)

	bPlay.active = bGamespace.active = bOptions.active = false;
}

void StartMenuScreen::setupPositions()
{
	const float k = Ui072::k(width);
	const int bw = (int)(100 * k);
	const int bh = (int)(29 * k);
	const int gap = (int)(11 * k);

	const int logoW = (int)(width * 0.5375f);
	const int logoBottom = 4 + logoW / 4;
	int top = (int)(height * 0.43f);
	if (top < logoBottom + 8) top = logoBottom + 8;
	if (top + bh * 2 + gap > height - 14) top = height - 14 - bh * 2 - gap;

	bPlay.width = bGamespace.width = bw;
	bPlay.height = bGamespace.height = bh;
	bPlay.x = bGamespace.x = (width - bw) / 2;
	bPlay.y = top;
	bGamespace.y = top + bh + gap;

	bOptions.width = bOptions.height = bh;
	bOptions.x = width - 3 - bh;
	bOptions.y = height - 3 - bh;
	bOptions.iconScale = k;
}

void StartMenuScreen::tick()
{
	_updateLicense();
}

void StartMenuScreen::buttonClicked(Button* button)
{
	if (button == &bPlay)
	{
		#if defined(DEMO_MODE) || defined(APPLE_DEMO_PROMOTION)
			minecraft->setScreen( new SimpleChooseLevelScreen("_DemoLevel") );
		#else
			minecraft->screenChooser.setScreen(SCREEN_SELECTWORLD);
		#endif
	}
	else if (button == &bGamespace)
	{
		minecraft->setScreen(new GamespaceScreen());
	}
	else if (button == &bOptions)
	{
		minecraft->setScreen(new OptionsScreen());
	}
}

bool StartMenuScreen::isInGameScreen() { return false; }

void StartMenuScreen::render( int xm, int ym, float a )
{
	Ui072::g().background(minecraft, width, height);

	TextureId id = minecraft->textures->loadTexture("gui/title.png");
	const TextureData* data = minecraft->textures->getTemporaryTextureData(id);
	if (data) {
		minecraft->textures->bind(id);

		const float wh = width * 0.5375f / 2.0f;
		const float h = wh * 2.0f * (float)data->h / (float)data->w;
		const float x = (float)width / 2;
		const float y = 4;

		Tesselator& t = Tesselator::instance;
		glColor4f2(1, 1, 1, 1);
		t.begin();
		t.vertexUV(x-wh, y+h, blitOffset, 0, 1);
		t.vertexUV(x+wh, y+h, blitOffset, 1, 1);
		t.vertexUV(x+wh, y+0, blitOffset, 1, 0);
		t.vertexUV(x-wh, y+0, blitOffset, 0, 0);
		t.draw();
	}

	{
		const float fs = Ui072::textScale(minecraft);
		// two lines in the bottom left corner like in 0.7.x: version, then the copyright
		const int lineH = (int)(9 * fs + 0.5f);
		const int lowY = height - 4 - (int)(4 * fs);
		Ui072::g().text(minecraft, "\xA9Mojang AB", 4, lowY, 0xffdddddd, fs);
		Ui072::g().text(minecraft, footer, 4, lowY - lineH, 0xffdddddd, fs);
	}

	Screen::render(xm, ym, a);
}

void StartMenuScreen::_updateLicense()
{
	int id = minecraft->getLicenseId();
	if (LicenseCodes::isReady(id))
	{
		if (LicenseCodes::isOk(id))
			bPlay.active = bGamespace.active = bOptions.active = true;
		else
		{
			bool hasBuyButton = minecraft->platform()->hasBuyButtonWhenInvalidLicense();
			minecraft->setScreen(new InvalidLicenseScreen(id, hasBuyButton));
		}
	} else {
		bPlay.active = bGamespace.active = bOptions.active = false;
	}
}

bool StartMenuScreen::handleBackEvent( bool isDown ) {
	minecraft->quit();
	return true;
}
