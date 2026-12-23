#include "gamespace/Gamespace.h"
#include "Stats.h"
#ifdef WIN32
#include "gamespace/PngUtil.h"
#endif
#include "Minecraft.h"
#include "../locale/I18n.h"

#if defined(APPLE_DEMO_PROMOTION)
    #define NO_NETWORK
#endif

#if defined(RPI)
	#define CREATORMODE
#endif

#include "../network/RakNetInstance.h"
#include "../network/ClientSideNetworkHandler.h"
#include "../network/ServerSideNetworkHandler.h"
#include "../world/entity/player/Player.h"
#include "../world/entity/player/Inventory.h"
#include "../world/level/tile/NetherReactor.h"
#include "../world/item/crafting/Recipes.h"
#include "../network/packet/SendInventoryPacket.h"
#include "../network/packet/PlayerArmorEquipmentPacket.h"
//#include "../network/Packet.h"
#include "../world/entity/player/Inventory.h"
#include "../world/level/chunk/ChunkCache.h"
#include "../world/level/tile/Tile.h"
#include "../world/level/storage/LevelStorageSource.h"
#include "../world/level/storage/LevelStorage.h"
#include "../world/level/storage/LevelData.h"
#include "player/input/KeyboardInput.h"
#ifndef STANDALONE_SERVER
#include "player/input/touchscreen/TouchInputHolder.h"
#endif
#include "player/LocalPlayer.h"
#include "gamemode/CreativeMode.h"
#include "gamemode/SurvivalMode.h"
#include "player/LocalPlayer.h"
#ifndef STANDALONE_SERVER
#include "particle/ParticleEngine.h"
#include "gui/Screen.h"
#include "gui/Font.h"
#include "gui/screens/RenameMPLevelScreen.h"
#include "sound/SoundEngine.h"
#endif
#include "../platform/CThread.h"
#include "../platform/input/Mouse.h"
#include "../AppPlatform.h"
#include "../Performance.h"
#include "../LicenseCodes.h"
#include "../util/PerfTimer.h"
#include "../util/Crumb.h"
#include "../util/PerfRenderer.h"
#include "player/input/MouseBuildInput.h"

#include "../world/Facing.h"

#include "../network/packet/PlaceBlockPacket.h"

#include "player/input/IInputHolder.h"
#ifndef STANDALONE_SERVER
#include "player/input/touchscreen/TouchscreenInput.h"

#include "player/input/ControllerTurnInput.h"
#include "player/input/XperiaPlayInput.h"

#endif

#include "player/input/MouseTurnInput.h"
#include "../world/entity/MobFactory.h"
#include "../world/level/MobSpawner.h"
#include "../util/Mth.h"
#include "../network/packet/InteractPacket.h"
#ifndef STANDALONE_SERVER
#include "gui/screens/PrerenderTilesScreen.h"
#include "renderer/Textures.h"
#include "gui/screens/DeathScreen.h"
#endif

#include "../network/packet/RespawnPacket.h"
#include "IConfigListener.h"
#include "../world/entity/MobCategory.h"
#ifndef STANDALONE_SERVER
#include "gui/screens/FurnaceScreen.h"
#endif
#include "../world/Difficulty.h"
#include "../server/ServerLevel.h"
#include "../world/level/dimension/NetherDimension.h"
#include "../world/level/PortalForcer.h"
#include "../world/level/tile/PortalTile.h"
#include "gui/screens/ProgressScreen.h"
#ifdef CREATORMODE
#include "../server/CreatorLevel.h"
#endif
#include "../network/packet/AdventureSettingsPacket.h"
#include "../network/packet/SetSpawnPositionPacket.h"
#include "../network/command/CommandServer.h"
#include "gamemode/CreatorMode.h"
#ifndef STANDALONE_SERVER
#include "gui/screens/ArmorScreen.h"
#include "gui/screens/ChatScreen.h"
#include "WorldEdit.h"
#include "../locale/I18n.h"
#include "../platform/time.h"
#include <cstdio>
#include <ctime>
#include <vector>
#endif
#include "../world/level/levelgen/synth/ImprovedNoise.h"
#ifndef STANDALONE_SERVER
#include "renderer/tileentity/TileEntityRenderDispatcher.h"
#endif

#ifndef STANDALONE_SERVER
#include "renderer/ptexture/DynamicTexture.h"
#include "renderer/GameRenderer.h"
#include "renderer/ItemInHandRenderer.h"
#include "renderer/LevelRenderer.h"
#include "renderer/entity/EntityRenderDispatcher.h"
#include "gui/Screen.h"
#include "gui/Font.h"
#include "gui/screens/RenameMPLevelScreen.h"
#include "sound/SoundEngine.h"
#endif

static void checkGlError(const char* tag) {
#ifdef GLDEBUG
	while (1) {
        const int errCode = glGetError();
        if (errCode == GL_NO_ERROR) break;

		LOGE("################\nOpenGL-error @ %s : #%d\n", tag, errCode);
	}
#endif /*GLDEBUG*/
}

/*static*/
const char* Minecraft::progressMessages[] = {
	"Locating server",
	"Building terrain",
	"Preparing",
	"Saving chunks"
};

int Minecraft::customDebugId = Minecraft::CDI_NONE;

#if defined(_MSC_VER)
	#pragma warning( disable : 4355 ) // 'this' pointer in initialization list which is perfectly legal
#endif

bool Minecraft::useAmbientOcclusion = false;

// ---------------------------------------------------------------------------
// Screenshots (F2 normal, F7 isometric)
// ---------------------------------------------------------------------------
#ifdef WIN32
void platformMakeDir(const char* path);
#ifdef MCPE_WEB
void platformOfferDownload(const char* path); // main_web.h
#endif

static bool g_screenshotRequested = false;
static bool g_isoScreenshotRequested = false;

static unsigned int pngCrcTable[256];
static void pngInitCrc() {
	static bool done = false;
	if (done) return;
	for (unsigned int n = 0; n < 256; ++n) {
		unsigned int c = n;
		for (int k = 0; k < 8; ++k) c = (c & 1)? (0xedb88320u ^ (c >> 1)) : (c >> 1);
		pngCrcTable[n] = c;
	}
	done = true;
}
static unsigned int pngCrc(unsigned int crc, const unsigned char* buf, size_t len) {
	crc ^= 0xffffffffu;
	for (size_t i = 0; i < len; ++i) crc = pngCrcTable[(crc ^ buf[i]) & 0xff] ^ (crc >> 8);
	return crc ^ 0xffffffffu;
}
static void pngPut32(std::vector<unsigned char>& v, unsigned int x) {
	v.push_back((unsigned char)(x >> 24)); v.push_back((unsigned char)(x >> 16));
	v.push_back((unsigned char)(x >> 8));  v.push_back((unsigned char)x);
}
static void pngChunk(FILE* f, const char* type, const std::vector<unsigned char>& data) {
	std::vector<unsigned char> head;
	pngPut32(head, (unsigned int)data.size());
	fwrite(&head[0], 1, 4, f);
	std::vector<unsigned char> body(type, type + 4);
	body.insert(body.end(), data.begin(), data.end());
	fwrite(&body[0], 1, body.size(), f);
	std::vector<unsigned char> crc;
	pngPut32(crc, pngCrc(0, &body[0], body.size()));
	fwrite(&crc[0], 1, 4, f);
}
// Writes an RGB image as a compressed PNG (libpng, in memory) to path
static bool writePngRgb(const char* path, int w, int h, const std::vector<unsigned char>& rgb) {
	std::string data;
	if (!pngutil::encodeRgb(&rgb[0], w, h, data)) return false;
	FILE* f = fopen(path, "wb");
	if (!f) return false;
	bool ok = fwrite(data.data(), 1, data.size(), f) == data.size();
	fclose(f);
	return ok;
}

// Reads the current frame buffer and saves it into ./screenshots/
static std::string saveScreenshot(int w, int h, const char* suffix) {
	std::vector<unsigned char> px((size_t)w * h * 4);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, &px[0]);

	std::vector<unsigned char> rgb((size_t)w * h * 3);
	for (int y = 0; y < h; ++y) {
		const unsigned char* src = &px[(size_t)(h - 1 - y) * w * 4]; // flip vertically
		unsigned char* dst = &rgb[(size_t)y * w * 3];
		for (int x = 0; x < w; ++x) { dst[x*3] = src[x*4]; dst[x*3+1] = src[x*4+1]; dst[x*3+2] = src[x*4+2]; }
	}

	platformMakeDir("screenshots");
	time_t t = time(NULL);
	struct tm* lt = localtime(&t);
	char name[128];
	strftime(name, sizeof(name), "%Y-%m-%d_%H.%M.%S", lt);
	std::string path = std::string("screenshots/") + name + suffix + ".png";
	// avoid overwriting when two shots are taken in the same second
	for (int i = 1; i < 100; ++i) {
		FILE* f = fopen(path.c_str(), "rb");
		if (!f) break;
		fclose(f);
		char num[16]; sprintf(num, "_%d", i);
		path = std::string("screenshots/") + name + suffix + num + ".png";
	}
	return writePngRgb(path.c_str(), w, h, rgb)? path : std::string();
}
#endif


Minecraft::Minecraft()
:	user(NULL),
	level(NULL),
	player(NULL),
	cameraTargetPlayer(NULL),
	levelRenderer(NULL),
	gameRenderer(NULL),
#ifndef STANDALONE_SERVER
	particleEngine(NULL),
	_perfRenderer(NULL),
#endif
	_commandServer(NULL),
#ifndef STANDALONE_SERVER
	textures(NULL),
#endif
	lastTickTime(-1),
	lastTime(0),
	ticksSinceLastUpdate(0),
	gameMode(NULL),
	mouseGrabbed(true),
	missTime(0),
	pause(false),
	_running(false),
	timer(20),
#ifndef STANDALONE_SERVER
	gui(this),
#endif
	netCallback(NULL),
#ifndef STANDALONE_SERVER
	screen(NULL),
	font(NULL),
#endif
	screenMutex(false),
#ifndef STANDALONE_SERVER
	scheduledScreen(NULL),
	hasScheduledScreen(false),
	soundEngine(NULL),
#endif
	ticks(0),
	isGeneratingLevel(false),
	_hasSignaledGeneratingLevelFinished(true),
	generateLevelThread(NULL),
	progressStagePercentage(0),
	progressStageStatusId(0),
	isLookingForMultiplayer(false),
	_licenseId(LicenseCodes::WAIT_PLATFORM_NOT_READY),
	inputHolder(0),
	_supportsNonTouchscreen(false),
#ifndef STANDALONE_SERVER
	screenChooser(this),
#endif
	width(1), height(1),
	//_respawnPlayerTicks(-1),
#if defined(__APPLE__) && !defined(MCPE_MAC)
    _isSuperFast(false),
#endif
	_powerVr(false),
	commandPort(4711),
	reserved_d1(0),reserved_d2(0),
	reserved_f1(0),reserved_f2(0),
	_oldNetherEnabled(false),
	_hasPendingDimensionChange(false),
	_pendingDimension(0),
	_pendingRespawn(false),
	_transferPlayer(NULL),
	_transferRespawn(false),
	_transferFromDimension(0),
	_transferX(0), _transferY(0), _transferZ(0)
{
//#ifdef ANDROID

#if defined(NO_NETWORK)
    raknetInstance = new IRakNetInstance();
#else
	raknetInstance = new RakNetInstance();
#endif
#ifndef STANDALONE_SERVER
	soundEngine = new SoundEngine(20.0f);
	soundEngine->init(this, &options);
#endif
	//setupPieces();
}

Minecraft::~Minecraft()
{
	delete netCallback;
	delete raknetInstance;
#ifndef STANDALONE_SERVER
	delete levelRenderer;
	delete gameRenderer;
	delete particleEngine;

	delete soundEngine;
#endif
	delete gameMode;
#ifndef STANDALONE_SERVER
	delete font;
	delete textures;

	if (screen != NULL) {
		delete screen;
		screen = NULL;
	}
#endif
	delete _transferPlayer;	// only set while a dimension change is in progress
	_transferPlayer = NULL;

	if (level != NULL) {
		level->saveGame();
		if (level->getChunkSource())
			level->getChunkSource()->saveAll(true);
		delete level->getLevelStorage();
		delete level;
		level = NULL;
	}

	//delete player;
	delete user;
	delete inputHolder;

	delete storageSource;
	delete _perfRenderer;
	delete _commandServer;

	MobFactory::clearStaticTestMobs();
#ifndef STANDALONE_SERVER
	EntityRenderDispatcher::destroy();
#endif
}

// Only called by server
#ifdef WIN32
extern volatile int g_middleClick;
extern int g_vsync;
#endif
CrumbTrail g_crumbs;
void (*g_crumbHook)(const char*) = 0;

// --- small helpers for the marker files of a world (see _writeDimensionMarkers) ---
static bool markerExists(const std::string& path) {
	FILE* f = fopen(path.c_str(), "rb");
	if (!f) return false;
	fclose(f);
	return true;
}
static void markerWrite(const std::string& path) {
	FILE* f = fopen(path.c_str(), "wb");
	if (f) { fputs("1", f); fclose(f); }
}

std::string Minecraft::_worldPath() {
	if (_levelId.empty() || !storageSource) return "";
	return storageSource->getLevelPath(_levelId);
}

void Minecraft::selectLevel( const std::string& levelId, const std::string& levelName, const LevelSettings& settings )
{
	MC_CRUMB("M selectLevel: begin");
	_levelId = levelId;
	_levelName = levelName;
	_hasPendingDimensionChange = false;
	bool startInNether = false;
	bool oldNether = false;
	if (levelId != LevelStorageSource::TempLevelId) {
		const std::string worldPath = _worldPath();
		if (!worldPath.empty()) {
			oldNether = markerExists(worldPath + "/old_nether");
#if !defined(DEMO_MODE) && !defined(STANDALONE_SERVER) && !defined(CREATORMODE)
			// the game was left while the player was in the Nether: go back there
			startInNether = markerExists(worldPath + "/DIM-1/active");
#endif
		}
	}
	// the Nether Reactor (crafting + lighting) belongs to the world that has asked for it with /old_nether
	setOldNetherEnabled(oldNether, false);

	if (startInNether) {
		level = new ServerLevel(
			storageSource->selectLevel(levelId + "/DIM-1", false),
			levelName,
			settings,
			SharedConstants::GeneratorVersion,
			new NetherDimension());
	} else
#if defined(CREATORMODE)
	level = new CreatorLevel(
#else
	level = new ServerLevel(
#endif
		storageSource->selectLevel(levelId, false),
		levelName,
		settings,
		SharedConstants::GeneratorVersion);

	MC_CRUMB("M selectLevel: level object created");
	// note: settings is useless beyond this point, since it's
	//       either copied to LevelData (or LevelData read from file)
	setLevel(level, "Generating level");
	MC_CRUMB("M selectLevel: setLevel done");
	setIsCreativeMode(level->getLevelData()->getGameType() == GameType::Creative);
	_running = true;
	MC_CRUMB("M selectLevel: end");
}

void Minecraft::setLevel(Level* level, const std::string& message /* ="" */, LocalPlayer* forceInsertPlayer /* = NULL */) {
	cameraTargetPlayer = NULL;
	LOGI("Seed is %ld\n", level->getSeed());

	if (level != NULL) {
		level->raknetInstance = raknetInstance;
        gameMode->initLevel(level);

		if (!player && forceInsertPlayer)
		{
			player = forceInsertPlayer;
			player->resetPos(false);
			//level->addEntity(forceInsertPlayer);
		}
		else if (player != NULL) {
			player->resetPos(false);
			if (level != NULL) {
				level->addEntity(player);
			}
		}
		this->level = level;
		if (!level->isClientSide) {
			// each world remembers its own difficulty (also when it was changed with /difficulty)
			LevelData* ld = level->getLevelData();
			if (ld->getDifficulty() >= 0 && ld->getDifficulty() <= 3) options.difficulty = ld->getDifficulty();
			else ld->setDifficulty(options.difficulty);
		}
		_hasSignaledGeneratingLevelFinished = false;
#ifdef STANDALONE_SERVER
		const bool threadedLevelCreation = false;
#else
		const bool threadedLevelCreation = true;
#endif

		if (threadedLevelCreation) {
			// Threaded
			// "Lock"
			isGeneratingLevel = true;
			generateLevelThread = new CThread(Minecraft::prepareLevel_tspawn, this);
		} else {
			// Non-threaded
			generateLevel("Currently not used", level);
		}
    } else {
        player = NULL;
    }

    this->lastTickTime = 0;
	this->_running = true;
}

void Minecraft::leaveGame(bool renameLevel /*=false*/)
{
    if (isGeneratingLevel || !_hasSignaledGeneratingLevelFinished)
        return;
    
	isGeneratingLevel = false;
	bool saveLevel = level && (!level->isClientSide || renameLevel);

	if (level && player && level->isClientSide && player->guestInvReady) {
		SendInventoryPacket inv(player, false);
		raknetInstance->send(inv);
		PlayerArmorEquipmentPacket armor(player);
		raknetInstance->send(armor);
	} else if (level && !level->isClientSide && netCallback) {
		((ServerSideNetworkHandler*)netCallback)->saveGuests();
	}
	raknetInstance->disconnect();
	if (saveLevel) {
		// If server or wanting to save level as client, save all unsaved chunks!
		level->getChunkSource()->saveAll(true);
		// the Nether is entered again where it was left (see selectLevel), so write the player down too
		if (level->dimension->id != 0) level->saveLevelData();
	}

	LOGI("Clearing levels\n");

	cameraTargetPlayer = NULL;
#ifndef STANDALONE_SERVER
	levelRenderer->setLevel(NULL);
	particleEngine->setLevel(NULL);
#endif
	LOGI("Erasing callback\n");
	delete netCallback;
	netCallback = NULL;

	LOGI("Erasing level\n");
	if (level != NULL) {
		delete level->getLevelStorage();
		delete level;
		level = NULL;
	}
	//delete player;
	player = NULL;
	cameraTargetPlayer = NULL;

	_running = false;
#ifndef STANDALONE_SERVER
	if (renameLevel) {
		setScreen(new RenameMPLevelScreen(LevelStorageSource::TempLevelId));
	}
	else
		screenChooser.setScreen(SCREEN_STARTMENU);
#endif
#ifdef WIN32
	Stats::onLeaveGame();
	Gamespace::get().onLeaveGame(this); // auto-sync after the world has been saved
#endif
}

void Minecraft::prepareLevel(const std::string& title) {
	MC_CRUMB("W prepareLevel: begin");
	LOGI("status: 1\n");
	progressStageStatusId = 1;

	Stopwatch A, B, C, D;
	A.start();

	Stopwatch L;

	// Dont update lights if we load the level (ok, actually just with leveldata version=1.+(?))
	if (!level->isNew())
		level->setUpdateLights(false);

	int Max = CHUNK_CACHE_WIDTH * CHUNK_CACHE_WIDTH;
	int pp = 0;
	for (int x = 8; x < (CHUNK_CACHE_WIDTH * CHUNK_WIDTH); x += CHUNK_WIDTH) {
        for (int z = 8; z < (CHUNK_CACHE_WIDTH * CHUNK_WIDTH); z += CHUNK_WIDTH) {
            progressStagePercentage = 100 * pp++ / Max;
            //printf("level generation progress %d\n", progressStagePercentage);
			B.start();
            level->getTile(x, 64, z);
			B.stop();
			L.start();
			if (level->isNew())
				while (level->updateLights())
					;
			L.stop();
        }
    }
	A.stop();
	MC_CRUMB("W prepareLevel: chunks generated");
	level->setUpdateLights(true);

	C.start();
	for (int x = 0; x < CHUNK_CACHE_WIDTH; x++)
	{
		for (int z = 0; z < CHUNK_CACHE_WIDTH; z++)
		{
			LevelChunk* chunk = level->getChunk(x, z);
			if (chunk && !chunk->createdFromSave)
			{
				chunk->unsaved = false;
				chunk->clearUpdateMap();
			}
		}
	}
	C.stop();

	LOGI("status: 3\n");
	progressStageStatusId = 3;
	MC_CRUMB("W prepareLevel: saving");
	if (level->isNew()) {
		level->setInitialSpawn(); // @note: should obviously be called from Level itself
		MC_CRUMB("W prepareLevel: spawn set");
		level->saveLevelData();
		MC_CRUMB("W prepareLevel: level data saved");
		level->getChunkSource()->saveAll(false);
		MC_CRUMB("W prepareLevel: chunks saved");
		level->saveGame();
		MC_CRUMB("W prepareLevel: game saved");
	} else {
		level->saveLevelData();
		level->loadEntities();
	}

	progressStagePercentage = -1;
	progressStageStatusId = 2;
	LOGI("status: 2\n");

	D.start();
	MC_CRUMB("W prepareLevel: prepare()");
	level->prepare();
	D.stop();
	MC_CRUMB("W prepareLevel: end");

	A.print("Generate level: ");
	L.print(" - light: ");
	B.print(" - getTl: ");
	C.print(" - clear: ");
	D.print(" - prepr: ");
	progressStageStatusId = 0;
}

void Minecraft::update() {
	//LOGI("Enter Update\n");

	if (Options::debugGl)
		LOGI(">>>>>>>>>>\n");

	TIMER_PUSH("root");

	//if (level) {
	//	LOGI("numplayers: %d\n", level->players.size());
	//	for (int i = 0; i < level->players.size(); ++i) {
	//		Player* p = level->players[i];
	//		bool inEnt = std::find(level->entities.begin(), level->entities.end(), p) != level->entities.end();
	//		LOGI("  %p, %d, %d - in? %d\n", p, p->entityId, p->owner.ToUint32(p->owner), inEnt);
	//	}
	//}

	if (pause && level != NULL) {
		float lastA = timer.a;
		timer.advanceTime();
		timer.a = lastA;
	} else {
		timer.advanceTime();
	}

	if (raknetInstance) {
		raknetInstance->runEvents(netCallback);
	}

	_processDimensionChange();

	TIMER_PUSH("tick");
	int toTick = timer.ticks;
	for (int i = 0; i < toTick; ++i, ++ticks)
		tick(i, toTick-1);

	TIMER_POP_PUSH("updatelights");
	if (level && !isGeneratingLevel) {
		level->updateLights();
	}
	TIMER_POP();

	#ifndef STANDALONE_SERVER
		if (gameMode != NULL) gameMode->render(timer.a);
		TIMER_PUSH("sound");
		soundEngine->update(player, timer.a);
		TIMER_POP_PUSH("render");
		#ifdef WIN32
		if (g_isoScreenshotRequested) {
			// Render one extra frame from an isometric camera without GUI
			g_isoScreenshotRequested = false;
			if (player && !screen) {
				const bool oldHide = options.hideGui;
				options.hideGui = true;
				gameRenderer->isometric = true;
				gameRenderer->render(timer.a);
				gameRenderer->isometric = false;
				options.hideGui = oldHide;
				std::string f = saveScreenshot(width, height, "_iso");
				gui.addMessage(f.empty()? I18n::get("screenshot.failed") : I18n::get("screenshot.saved") + " " + f);
			}
		}
		#endif
		gameRenderer->render(timer.a);
		#ifdef WIN32
		if (g_screenshotRequested) {
			g_screenshotRequested = false;
			std::string f = saveScreenshot(width, height, "");
			#ifdef MCPE_WEB
			if (!f.empty()) platformOfferDownload(f.c_str()); // lets the browser download the PNG
			#endif
			gui.addMessage(f.empty()? I18n::get("screenshot.failed") : I18n::get("screenshot.saved") + " " + f);
		}
		#endif
		TIMER_POP();
	#else
	CThread::sleep(1);
	#endif
#ifndef STANDALONE_SERVER
	Multitouch::resetThisUpdate();
#endif
	TIMER_POP();
#ifndef STANDALONE_SERVER
	checkGlError("Update finished");

	if (options.renderDebug) {
		if (!PerfTimer::enabled) {
			PerfTimer::reset();
			PerfTimer::enabled = true;
		}

		//TIMER_PUSH("debugfps");
		_perfRenderer->renderFpsMeter(1);
		checkGlError("render debug");
		//TIMER_POP();
	} else {
		PerfTimer::enabled = false;
	}
#endif
	//LOGI("Exit Update\n");
}

void Minecraft::tick(int nTick, int maxTick) {
	Stats::tick(this);
	if (level && player && !pause) {
		static int guestTick = 0;
		++guestTick;
		if (level->isClientSide) {
			// guest: keep the host up to date with our inventory (it is saved with the world there)
			if (!player->guestInvReady && ++player->guestInvTicks > 100) player->guestInvReady = true;
			if (player->guestInvReady && (guestTick % 100) == 0) {
				SendInventoryPacket inv(player, false);
				raknetInstance->send(inv);
			}
			if (player->guestInvReady && (guestTick % 20) == 0) {
				static int lastArmorHash = -1;
				int h = player->getArmorTypeHash();
				if (h != lastArmorHash || (guestTick % 400) == 0) {
					lastArmorHash = h;
					PlayerArmorEquipmentPacket armor(player);
					raknetInstance->send(armor);
				}
			}
		} else if (netCallback && (guestTick % 200) == 0) {
			((ServerSideNetworkHandler*)netCallback)->saveGuests();
		}
	}
	if (missTime > 0) missTime--;
#ifndef STANDALONE_SERVER
	if (!screen && player) {
		if (player->health <= 0) {
			setScreen(new DeathScreen());
		}
	}
#endif
	TIMER_PUSH("gameMode");
	if (level && !pause) {
		gameMode->tick();
	}

	TIMER_POP_PUSH("commandServer");
	if (level && _commandServer) {
		_commandServer->tick();
	}

	TIMER_POP_PUSH("input");
	tickInput();
#ifndef STANDALONE_SERVER
	TIMER_POP_PUSH("gui");
	gui.tick();
#endif
	//
	// Ongoing level generation in a (perhaps) different thread. When it's
	// ready, _levelGenerated() is called once and any threads are deleted.
	//
	if (isGeneratingLevel) {
		return;
	} else if (!_hasSignaledGeneratingLevelFinished) {
		if (generateLevelThread) {
			delete generateLevelThread;
			generateLevelThread = NULL;
		}
		_levelGenerated();
	}

	//
	// Normal game loop, run before or efter level generation
	//
	if (level != NULL)
	{
		if (!pause) {
#ifndef STANDALONE_SERVER
			TIMER_POP_PUSH("gameRenderer");
			gameRenderer->tick(nTick, maxTick);

			TIMER_POP_PUSH("levelRenderer");
			levelRenderer->tick();
#endif
			level->difficulty = options.difficulty;
			if (!level->isClientSide) level->getLevelData()->setDifficulty(options.difficulty);
			if (level->isClientSide) level->difficulty = Difficulty::EASY;

			TIMER_POP_PUSH("level");
			level->tickEntities();
			level->tick();
#ifndef STANDALONE_SERVER
			TIMER_POP_PUSH("animateTick");
			if (player) {
				level->animateTick(Mth::floor(player->x), Mth::floor(player->y), Mth::floor(player->z));
			}
#endif
		}
	}
#ifndef STANDALONE_SERVER
	textures->loadAndBindTexture("terrain.png");
	if (!pause && !(screen && !screen->renderGameBehind())) {
		#if !defined(RPI)
			#if defined(__APPLE__) && !defined(MCPE_MAC)
			if (isSuperFast())
			#endif
			{
			if (nTick == maxTick) {
				TIMER_POP_PUSH("textures");
				{ extern int g_diagOff; textures->tick((g_diagOff & 1) == 0); }
			}
			}
		#endif
	}
	TIMER_POP_PUSH("particles");
	particleEngine->tick();
	if (screen) {
		screenMutex = true;
		screen->tick();
		screenMutex = false;
	}

	// @note: fix to keep "isPressed" and "isReleased" as long as necessary.
	//      Most likely keyboard and mouse could/should be reset here as well.
	Multitouch::reset();
#endif
	TIMER_POP();
}

class InputRAII {
public:
	~InputRAII() {
#ifndef STANDALONE_SERVER
		Mouse::reset();
		Keyboard::reset();
#endif
	}
};

void Minecraft::tickInput() {
#ifndef STANDALONE_SERVER
	InputRAII raiiInput;

	if (screen && !screen->passEvents) {
		screenMutex = true;
		screen->updateEvents();
		//screen->updateSetScreen();
		screenMutex = false;
		if (hasScheduledScreen) {
			setScreen(scheduledScreen);
			scheduledScreen = NULL;
			hasScheduledScreen = false;
		}
		return;
	}

	if (!player) {
		return;
	}

#ifdef RPI
	bool mouseDiggable = true;
	bool allowGuiClicks = !mouseGrabbed;
#else
	bool mouseDiggable = !gui.isInside(Mouse::getX(), Mouse::getY());
	bool allowGuiClicks = true;
#endif

	TIMER_PUSH("mouse");
	while (Mouse::next()) {
		//if (Mouse::getButtonState(MouseAction::ACTION_LEFT))
		//	LOGI("mouse-down-at: %d, %d\n", Mouse::getX(), Mouse::getY());
        	int passedTime = getTimeMs() - lastTickTime;
        	if (passedTime > 200) continue; // @note: As long Mouse::clear CLEARS the whole buffer, it's safe to break here
		// But since it might be rewritten anyway (and hopefully there aren't a lot of messages, we just continue.

		const MouseAction& e = Mouse::getEvent();

#ifdef RPI // If clicked when not having focus, get focus @keyboard
		if (!mouseGrabbed) {
			if (!screen && e.data == MouseAction::DATA_DOWN) {
				grabMouse();
			}
		}
#endif

		if (allowGuiClicks && e.action == MouseAction::ACTION_LEFT && e.data == MouseAction::DATA_DOWN) {
			gui.handleClick(MouseAction::ACTION_LEFT, Mouse::getX(), Mouse::getY());
		}
#ifdef WIN32
		// mouse controls: one left click = one hit on the pointed mob / player
		if (e.action == MouseAction::ACTION_LEFT && e.data == MouseAction::DATA_DOWN
			&& mouseDiggable && !options.useTouchScreen && !screen && hitResult.type == ENTITY) {
			BuildActionIntention hit(BuildActionIntention::BAI_ATTACK);
			handleBuildAction(&hit);
		}
#endif

		if (e.action == MouseAction::ACTION_WHEEL) {
			Inventory* v = player->inventory;
			int numSlots = gui.getNumItemSlots();
			int slot = (v->selected - e.dy + numSlots) % numSlots;
			v->selectSlot(slot);
		}
		/*
		if (mouseDiggable && options.useMouseForDigging) {
			if (Mouse::getEventButton() == MouseAction::ACTION_LEFT && Mouse::getEventButtonState()) {
				handleMouseClick(MouseAction::ACTION_LEFT);
				lastClickTick = ticks;
			}
			if (Mouse::getEventButton() == MouseAction::ACTION_RIGHT && Mouse::getEventButtonState()) {
				handleMouseClick(MouseAction::ACTION_RIGHT);
				lastClickTick = ticks;
			}
		}
		*/
	}

	TIMER_POP_PUSH("keyboard");
#ifdef WIN32
	{
		// Middle mouse button in creative: copy the pointed block into the selected hotbar slot
		if (g_middleClick) {
			g_middleClick = 0;
			if (!screen && player && level && isCreativeMode() && hitResult.type == TILE) {
				int tid = level->getTile(hitResult.x, hitResult.y, hitResult.z);
				if (tid > 0) {
					int data = level->getData(hitResult.x, hitResult.y, hitResult.z);
					Inventory* inv = player->inventory;
					int slot = inv->getSlot(tid, data);
					if (slot < 0) slot = inv->getSlot(tid, 0);
					if (slot >= 0) {
						inv->moveToSelectedSlot(slot, true);
						gui.flashSlot(inv->selected);
					}
				}
			}
		}
	}
#endif
#ifdef WIN32
	{
		// Q drops the selected item; holding it drops more and more quickly
		static int qTicks = 0;
		const bool qDown = options.keyDrop.key > 0 && (GetAsyncKeyState(options.keyDrop.key) & 0x8000) != 0 && !screen && player->health > 0 && GetActiveWindow() != NULL;
		if (qDown) {
			if (qTicks == 0 || qTicks >= 8) { // first press: one item at once; after ~0.4 s one item per tick
				ItemInstance* sel = player->inventory->getSelected();
				if (sel && !sel->isNull() && sel->count > 0) {
					ItemInstance* one = new ItemInstance(sel->id, 1, sel->getAuxValue());
					if (!isCreativeMode()) {
						sel->count--;
						if (sel->count <= 0) player->inventory->clearSlot(player->inventory->selected);
					}
					player->drop(one, false);
				}
			}
			++qTicks;
		} else qTicks = 0;
	}
#endif
	while (Keyboard::next()) {
		int key = Keyboard::getEventKey();
		bool isPressed = (Keyboard::getEventKeyState() == KeyboardAction::KEYDOWN);
		player->setKey(key, isPressed);

		if (isPressed) {
			gui.handleKeyPressed(key);

			#if defined(WIN32) || defined(RPI)//|| defined(_DEBUG) || defined(DEBUG)
				if (key >= '0' && key <= '9') {
					int digit = key - '0';
					int slot = digit - 1;

					if (slot >= 0 && slot < gui.getNumItemSlots())
						player->inventory->selectSlot(slot);

					#if defined(WIN32) && defined(_DEBUG)
						if (digit >= 1 && GetAsyncKeyState(VK_CONTROL) < 0) {
							// Set adventure settings here!
							AdventureSettingsPacket p(level->adventureSettings);
							p.toggle((AdventureSettingsPacket::Flags)(1 << slot));
							p.fillIn(level->adventureSettings);
							raknetInstance->send(p);
						}
						if (digit == 0) {
							Pos pos((int)player->x, (int)player->y-1, (int)player->z);
							SetSpawnPositionPacket p(pos);
							raknetInstance->send(p);
						}
					#endif
				}
			#endif
			#if defined(RPI)
				if (key == Keyboard::KEY_E) {
					screenChooser.setScreen(SCREEN_BLOCKSELECTION);
				}
				if (!screen && key == Keyboard::KEY_O || key == 250) {
					releaseMouse();
				}
			#endif
			#if defined(WIN32)
				// --- Keys available in every build ---
				if (key == options.keyBuild.key) {
					screenChooser.setScreen(SCREEN_BLOCKSELECTION);
				}
				if (key == options.keyChat.key)
					setScreen(new ChatScreen("", 't'));
				if (key == 191) // '/' on the US layout
					setScreen(new ChatScreen("/", '/'));
				if (key == Keyboard::KEY_F2)
					g_screenshotRequested = true;
			#if !defined(MCPE_WEB) // browser demo: no debug overlay / isometric shot, F5 stays "reload page"
				if (key == Keyboard::KEY_F3)
					options.showDebugInfo = !options.showDebugInfo;
				if (key == Keyboard::KEY_F5)
					options.thirdPersonView = !options.thirdPersonView;
				if (key == Keyboard::KEY_F7)
					g_isoScreenshotRequested = true;
			#endif
			#endif
			#if defined(WIN32) && defined(_DEBUG) // debug keys: only in Debug builds
				if (key == Keyboard::KEY_F) {
					options.isFlying = !options.isFlying;
					player->noPhysics = options.isFlying;
				}

				if (key == Keyboard::KEY_O) {
					useAmbientOcclusion = !useAmbientOcclusion;
					options.ambientOcclusion = useAmbientOcclusion;
					levelRenderer->allChanged();
				}

				if (key == Keyboard::KEY_L)
					options.viewDistance = (options.viewDistance + 1) % 4;

				if (key == Keyboard::KEY_U) {
					onGraphicsReset();
					player->heal(100);
				}

				if (key == Keyboard::KEY_B || key == 108) // Toggle the game mode
					setIsCreativeMode(!isCreativeMode());

				if (key == Keyboard::KEY_P) // Step forward in time
					level->setTime( level->getTime() + 1000);

				if (key == Keyboard::KEY_G) {
					setScreen(new ArmorScreen());
					/*
					std::vector<AABB>& boxs = level->getCubes(NULL, AABB(128.1f, 73, 128.1f, 128.9f, 74.9f, 128.9f));
					LOGI("boxes: %d\n", (int)boxs.size());
					*/
				}

				if (key == Keyboard::KEY_Y) {
					textures->reloadAll();
					player->hurtTo(2);
				}
				if (key == Keyboard::KEY_Z || key == 108) {
					for (int i = 0; i < 1; ++i) {
						Mob* mob = NULL;
						int forceId = 0;//MobTypes::Sheep;

						int types[] = {
							MobTypes::Sheep,
							MobTypes::Pig,
							MobTypes::Chicken,
							MobTypes::Cow,
						};

						int mobType = (forceId > 0)? forceId : types[Mth::random(sizeof(types) / sizeof(int))];
						mob = MobFactory::CreateMob(mobType, level);

						//((Animal*)mob)->setAge(-1000);
						float dx = 4 - 8 * Mth::random() + 4 * Mth::sin(Mth::DEGRAD * player->yRot);
						float dz = 4 - 8 * Mth::random() + 4 * Mth::cos(Mth::DEGRAD * player->yRot);
						if (mob && !MobSpawner::addMob(level, mob, player->x + dx, player->y, player->z + dz, Mth::random()*360, 0, true))
							delete mob;
					}
				}

				if (key == Keyboard::KEY_X) {
					const EntityList& entities = level->getAllEntities();
					for (int i = entities.size()-1; i >= 0; --i) {
						Entity* e = entities[i];
						if (!e->isPlayer())
							level->removeEntity(e);
					}
				}

				if (key == Keyboard::KEY_C /*|| key == 4*/) {
					player->inventory->clearInventoryWithDefault();
					// @todo: Add saving here for benchmarking
				}
				if (key == Keyboard::KEY_H) {
					setScreen( new PrerenderTilesScreen() );
				}

				if (key == Keyboard::KEY_O) {
					for (int i = Inventory::MAX_SELECTION_SIZE; i < player->inventory->getContainerSize(); ++i)
						if (player->inventory->getItem(i))
							player->inventory->dropSlot(i, false);
				}
				if (key == Keyboard::KEY_F4) {
					options.renderDebug = !options.renderDebug;
				}
				if (key == Keyboard::KEY_M) {
					options.difficulty = (options.difficulty == Difficulty::PEACEFUL)?
						Difficulty::NORMAL : Difficulty::PEACEFUL;
					//setIsCreativeMode( !isCreativeMode() );
				}

				if (options.renderDebug) {
					if (key >= '0' && key <= '9') {
						_perfRenderer->debugFpsMeterKeyPress(key - '0');
					}
				}
			#endif

			#ifndef RPI
				// 82 = Android "menu/back" button, ESC = PC keyboard
			#if defined(WIN32) && !defined(_DEBUG)
				if (key == Keyboard::KEY_ESCAPE) // (82 is the letter R on Windows)
			#else
				if (key == 82 || key == Keyboard::KEY_ESCAPE)
			#endif
					pauseGame(false);
			#else
				if (key == Keyboard::KEY_ESCAPE)
					pauseGame(false);
			#endif

			#ifndef OPENGL_ES
				if (key == Keyboard::KEY_P) {
					static bool isWireFrame = false;
					isWireFrame = !isWireFrame;
					glPolygonMode(GL_FRONT, isWireFrame? GL_LINE : GL_FILL);
					//glPolygonMode(GL_BACK, isWireFrame? GL_LINE : GL_FILL);
				}
			#endif
		}
		#if defined(WIN32) && defined(_DEBUG)
			if (key == Keyboard::KEY_M) {
				for (int i = 0; i < 5 * SharedConstants::TicksPerSecond; ++i)
					level->tick();
			}
		#endif


		//if (!isPressed) LOGI("Key released: %d\n", key);

		if (!options.useMouseForDigging) {
			int passedTime = getTimeMs() - lastTickTime;
			if (passedTime > 200) continue;

			// Destroy and attack is on same button
			if (key == options.keyDestroy.key && isPressed) {
				BuildActionIntention bai(BuildActionIntention::BAI_REMOVE | BuildActionIntention::BAI_ATTACK);
				handleBuildAction(&bai);
			}
			else // Build and use/interact is on same button
			if (key == options.keyUse.key && isPressed) {
				BuildActionIntention bai(BuildActionIntention::BAI_BUILD | BuildActionIntention::BAI_INTERACT);
				handleBuildAction(&bai);
			}
		}
	}

	TIMER_POP_PUSH("tickbuild");
	BuildActionIntention bai;
	// @note: This might be a problem. This method is polling based here, but
	//        event based when using mouse (or keys..), and in java. Not quite
	//        sure just yet what way to go.
	bool buildHandled = inputHolder->getBuildInput()->tickBuild(player, &bai);
	if (buildHandled) {
#ifdef WIN32
		// the "remove" (left button held) is never passed to handleBuildAction, so the
		// debug axe has to see it here
		if (bai.isRemoveContinue()) WorldEdit::handleWand(this, &bai);
#endif
		if (!bai.isRemoveContinue())
			handleBuildAction(&bai);
	}

	bool isTryingToDestroyBlock = (options.useMouseForDigging
			?	(Mouse::isButtonDown(MouseAction::ACTION_LEFT) && mouseDiggable)
			:	Keyboard::isKeyDown(options.keyDestroy.key))
		||	(buildHandled && bai.isRemove());

	TIMER_POP_PUSH("handlemouse");
#ifdef RPI
	handleMouseDown(MouseAction::ACTION_LEFT, isTryingToDestroyBlock);
	handleMouseClick(buildHandled && bai.isInteract()
		|| options.useMouseForDigging && Mouse::isButtonDown(MouseAction::ACTION_RIGHT));
#else
#ifdef WIN32
	// with mouse controls only the left button digs (the right button just places / uses / blocks)
	handleMouseDown(MouseAction::ACTION_LEFT, isTryingToDestroyBlock || (options.useTouchScreen && buildHandled && bai.isInteract()));
#else
	handleMouseDown(MouseAction::ACTION_LEFT, isTryingToDestroyBlock || (buildHandled && bai.isInteract()));
#endif
#endif

	lastTickTime = getTimeMs();

	// we have (hopefully) handled the keyboard & mouse queue and it
	// can now be emptied. If wanted, the reset could be changed to:
	// index -= numRead; // then this code doesn't have to be placed here
	// + it prepares for tick not handling all or any events.
	// update: RAII'ing instead, see above
	//Keyboard::reset();
	//Mouse::reset();

	TIMER_POP();
#endif
}

void Minecraft::handleMouseDown(int button, bool down) {
#ifndef STANDALONE_SERVER
#ifndef RPI
	if(player->isUsingItem()) {
		if(!down && !Keyboard::isKeyDown(options.keyUse.key) && Mouse::getButtonState(MouseAction::ACTION_RIGHT) == 0) {
			gameMode->releaseUsingItem(player);
		}
		return;
	}
#endif
	if(player->isSleeping()) {
		return;
	}
    if (button == MouseAction::ACTION_LEFT && missTime > 0) return;
	if (down && hitResult.type == TILE && button == MouseAction::ACTION_LEFT && !hitResult.indirectHit
#ifdef WIN32
		&& !(WorldEdit::isHoldingWand(this) && WorldEdit::isAvailable(this))
#endif
		) {
        int x = hitResult.x;
        int y = hitResult.y;
        int z = hitResult.z;
        gameMode->continueDestroyBlock(x, y, z, hitResult.f);
        particleEngine->crack(x, y, z, hitResult.f);
		player->swing();
    } else {
        gameMode->stopDestroyBlock();
    }
#endif
}

void Minecraft::handleMouseClick(int button) {
//	BuildActionIntention bai(
//		(button == MouseAction::ACTION_LEFT)?
//			BuildActionIntention::BAI_REMOVE
//		:	BuildActionIntention::BAI_BUILD);
//
//	handleBuildAction(&bai);
}

void Minecraft::handleBuildAction(BuildActionIntention* action) {
#ifndef STANDALONE_SERVER
#ifdef WIN32
	// WorldEdit debug axe: left click = position 1, right click = position 2
	if (WorldEdit::handleWand(this, action)) return;
#endif
	if (action->isRemove()) {
		if (missTime > 0) return;
		player->swing();
	}
	if(player->isUsingItem())
		return;
#ifdef WIN32
	// a sword in hand only blocks with the right mouse button: it never opens crafting tables,
	// furnaces, chests, doors, trapdoors ... or uses anything
	if (action->isInteract() && !options.useTouchScreen && Player::isSwordItem(player->inventory->getSelected()))
		return;
#endif
    bool mayUse = true;

	if (!hitResult.isHit()) {
		if (action->isRemove() && !gameMode->isCreativeType()) {
			missTime = 10;
		}
    } else if (hitResult.type == ENTITY) {
        if (action->isAttack()) {
			player->swing();
			//LOGI("attacking!\n");
			InteractPacket packet(InteractPacket::Attack, player->entityId, hitResult.entity->entityId);
			raknetInstance->send(packet);
            gameMode->attack(player, hitResult.entity);
		} else if (action->isInteract()) {
			if (hitResult.entity->interactPreventDefault())
				mayUse = false;
			//LOGI("interacting!\n");
			InteractPacket packet(InteractPacket::Interact, player->entityId, hitResult.entity->entityId);
			raknetInstance->send(packet);
            gameMode->interact(player, hitResult.entity);
        }
    } else if (hitResult.type == TILE) {
		int x = hitResult.x;
        int y = hitResult.y;
        int z = hitResult.z;
        int face = hitResult.f;

		int oldTileId = level->getTile(x, y, z);
        Tile* oldTile = Tile::tiles[oldTileId];

		//bool tryDestroyBlock = false;

		if (action->isRemove()) {
			if (!oldTile)
				return;

			//LOGI("tile: %s - %d, %d, %d. b: %f - %f\n", oldTile->getDescriptionId().c_str(), x, y, z, oldTile->getBrightness(level, x, y, z), oldTile->getBrightness(level, x, y+1, z));
            level->extinguishFire(x, y, z, hitResult.f);
			gameMode->startDestroyBlock(x, y, z, hitResult.f);
        }
		else {
			ItemInstance* item = player->inventory->getSelected();
 			if (gameMode->useItemOn(player, level, item, x, y, z, face, hitResult.pos)) {
			    mayUse = false;
			    player->swing();
			#ifdef RPI
				} else if (item && item->id == ((Item*)Item::sword_iron)->id) {
					player->swing();
			#endif
			}
			if (item && item->count <= 0) {
				player->inventory->clearSlot(player->inventory->selected);
			}
			//} else if (item && item->count != oldCount) {
			//	  gameRenderer->itemInHandRenderer->itemPlaced();
			//}
		}
	}
	if (mayUse && action->isInteract()) {
		ItemInstance* item = player->inventory->getSelected();
		if (item && !player->isUsingItem()) {
			if (gameMode->useItem(player, level, item)) {
				gameRenderer->itemInHandRenderer->itemUsed();
			}
			if (item && item->count <= 0) {
				player->inventory->clearSlot(player->inventory->selected);
			}
		}
	}
#endif
}

bool Minecraft::isOnlineClient()
{
    return (level != NULL && level->isClientSide);
}

bool Minecraft::isOnline()
{
	return netCallback != NULL;
}

void Minecraft::pauseGame(bool isBackPaused) {
#ifndef STANDALONE_SERVER
	if (screen != NULL) return;
	screenChooser.setScreen(isBackPaused? SCREEN_PAUSEPREV : SCREEN_PAUSE);
#endif
}
void Minecraft::gameLostFocus() {
#ifndef STANDALONE_SERVER
	if(screen != NULL) {
		screen->lostFocus();
	}
#endif
}


void Minecraft::setScreen( Screen* screen )
{
#ifndef	STANDALONE_SERVER
	Mouse::reset();
	Multitouch::reset();
	Multitouch::resetThisUpdate();

	if (screenMutex) {
		hasScheduledScreen = true;
		scheduledScreen = screen;
		return;
	}

	if (screen != NULL && screen->isErrorScreen())
		return;
	if (screen == NULL && level == NULL)
		screen = screenChooser.createScreen(SCREEN_STARTMENU);

	if (this->screen != NULL) {
		this->screen->removed();
		delete this->screen;
	}

	this->screen = screen;
	if (screen != NULL) {
		releaseMouse();
		//ScreenSizeCalculator ssc = new ScreenSizeCalculator(options, width, height);
		int screenWidth = (int)(width * Gui::InvGuiScale); //ssc.getWidth();
		int screenHeight = (int)(height * Gui::InvGuiScale); //ssc.getHeight();
		screen->init(this, screenWidth, screenHeight);

		if (screen->isInGameScreen() && level) {
			level->saveLevelData();
            level->saveGame();
        }

		//noRender = false;
	} else {
		grabMouse();
	}
#endif
}

void Minecraft::grabMouse()
{
#ifndef STANDALONE_SERVER
	if (mouseGrabbed) return;
	mouseGrabbed = true;
	mouseHandler.grab();
	//setScreen(NULL);
#endif
}

void Minecraft::releaseMouse()
{
#ifndef STANDALONE_SERVER
	if (!mouseGrabbed) {
		return;
	}
	if (player) {
		player->releaseAllKeys();
	}
	mouseGrabbed = false;
	mouseHandler.release();
#endif
}

bool Minecraft::useTouchscreen() {
#ifdef RPI
	return false;
#endif
	return options.useTouchScreen || !_supportsNonTouchscreen;
}
bool Minecraft::supportNonTouchScreen() {
	return _supportsNonTouchscreen;
}
void Minecraft::init()
{
	options.minecraft = this;
	options.initDefaultValues();
#ifndef STANDALONE_SERVER
	I18n::loadLanguage(platform(), options.language); // (re-loaded below once options.txt is read)
	checkGlError("Init enter");

	_supportsNonTouchscreen = !platform()->supportsTouchscreen();

	LOGI("IS TOUCHSCREEN? %d\n", options.useTouchScreen);

	textures = new Textures(&options, platform());
	textures->addDynamicTexture(new WaterTexture());
	textures->addDynamicTexture(new WaterSideTexture());
	textures->addDynamicTexture(new CompassTexture(this, textures));
	textures->addDynamicTexture(new WatchTexture(this, textures));
	textures->addDynamicTexture(new PortalTexture());
	textures->addDynamicTexture(new FireTexture(0));
	textures->addDynamicTexture(new FireTexture(1));
	gui.texturesLoaded(textures);

	levelRenderer = new LevelRenderer(this);
	gameRenderer = new GameRenderer(this);
	particleEngine = new ParticleEngine(level, textures);

	// Platform specific initialization here
	font = new Font(&options, "font/default8.png", textures);

	_perfRenderer = new PerfRenderer(this, font);

	checkGlError("Init complete");
#endif

	user = new User("TestUser", "");
	setIsCreativeMode(false); // false means it's Survival Mode
	reloadOptions();
	I18n::loadLanguage(platform(), options.language); // language from options.txt

}

void Minecraft::setSize(int w, int h) {
#ifndef STANDALONE_SERVER
    transformResolution(&w, &h);

	width  = w;
	height = h;

	if (width >= 1000) {
        #if defined(__APPLE__) && !defined(MCPE_MAC)
            Gui::GuiScale = (width > 2000)? 8.0f : 4.0f;
        #else
            Gui::GuiScale = 4.0f;
        #endif
    }
	else if (width >= 800) {
#if defined(__APPLE__) && !defined(MCPE_MAC)
        Gui::GuiScale = 4.0f;
#else
		Gui::GuiScale = 3.0f;
#endif
    }
	else if (width >= 400)
		Gui::GuiScale = 2.0f;
	else
		Gui::GuiScale = 1.0f;

#ifdef WIN32
	// fixed GUI size chosen in the settings (1x .. 4x); 0 = automatic
	if (options.guiScale >= 1 && options.guiScale <= 4) Gui::GuiScale = (float)options.guiScale;
#endif
	Gui::InvGuiScale = 1.0f / Gui::GuiScale;
	int screenWidth  = (int)(width  * Gui::InvGuiScale);
	int screenHeight = (int)(height * Gui::InvGuiScale);

	if (platform()) {
		float pixelsPerMillimeter = options.getProgressValue(&Options::Option::PIXELS_PER_MILLIMETER);
		pixelCalc.setPixelsPerMillimeter(pixelsPerMillimeter);
		pixelCalcUi.setPixelsPerMillimeter(pixelsPerMillimeter * Gui::InvGuiScale);
	}

	Config config = createConfig(this);
	gui.onConfigChanged(config);
    
	if (screen)
		screen->setSize(screenWidth, screenHeight);

	if (inputHolder)
		inputHolder->onConfigChanged(config);
	//LOGI("Setting size: %d, %d: %f\n", width, height, Gui::InvGuiScale);

#ifdef WIN32
	char resbuf[128];
	sprintf(resbuf, "            %d x %d @ scale %.2f", width, height, Gui::GuiScale);
	//gui.addMessage(resbuf);
#endif
#endif /* STANDALONE_SERVER */
}

void Minecraft::reloadOptions() {
	options.update();
	options.save();
	bool wasTouchscreen = options.useTouchScreen;
	options.useTouchScreen = useTouchscreen();
	options.save();

	if ((wasTouchscreen != options.useTouchScreen) || (inputHolder == 0))
		_reloadInput();

	user->name = options.username;

	LOGI("Reloading-options\n");

    // @todo @fix Android and iOS behaves a bit differently when leaving
    //            an options screen (Android recreates OpenGL surface)
    setSize(width, height);
}

void Minecraft::_reloadInput() {
#ifndef STANDALONE_SERVER
	delete inputHolder;

	if (useTouchscreen()) {
		inputHolder = new TouchInputHolder(this, &options);
	} else {
		#if defined(ANDROID) || (defined(__APPLE__) && !defined(MCPE_MAC)) 
			inputHolder = new CustomInputHolder(
				new XperiaPlayInput(&options),
				new ControllerTurnInput(2, ControllerTurnInput::MODE_DELTA),
				new IBuildInput());
		#else
			inputHolder = new CustomInputHolder(
				new KeyboardInput(&options),
				new MouseTurnInput(MouseTurnInput::MODE_DELTA, width/2, height/2),
				new MouseBuildInput());
		#endif
	}

	mouseHandler.setTurnInput(inputHolder->getTurnInput());
#ifdef WIN32
	// The touch controls only turn while a button is held; on PC the cursor is
	// captured, so add the raw mouse movement. (Crosshair mode already uses it.)
	mouseHandler.setRawMouseLook(useTouchscreen());
#endif
	if (level && player) {
		player->input = inputHolder->getMoveInput();
	}
#endif
}


//
// Multiplayer
//
void Minecraft::locateMultiplayer() {
	isLookingForMultiplayer = true;

	raknetInstance->pingForHosts(19132);
	netCallback = new ClientSideNetworkHandler(this, raknetInstance);
}

std::string Minecraft::getAnnounceName() {
	std::string n = user ? user->name : options.username;
	if (level && level->getLevelData()) {
		std::string w = level->getLevelData()->getLevelName();
		if (!w.empty()) n += "|" + w;
	}
	return n;
}

void Minecraft::cancelLocateMultiplayer() {
	isLookingForMultiplayer = false;

	raknetInstance->stopPingForHosts();

	delete netCallback;
	netCallback = NULL;
}

bool Minecraft::joinMultiplayerByAddress( const std::string& address )
{
	if (!isLookingForMultiplayer || !netCallback) return false;

	std::string host = address;
	int port = 19132;
	// strip spaces
	while (!host.empty() && host[0] == ' ') host.erase(0, 1);
	while (!host.empty() && host[host.size() - 1] == ' ') host.erase(host.size() - 1, 1);
	std::string::size_type colon = host.rfind(':');
	if (colon != std::string::npos && host.find(':') == colon) {
		port = atoi(host.substr(colon + 1).c_str());
		host = host.substr(0, colon);
		if (port <= 0 || port > 65535) port = 19132;
	}
	if (host.empty()) return false;

	options.lastServer = address;
	options.save();
	isLookingForMultiplayer = false;
	return raknetInstance->connect(host.c_str(), port);
}

bool Minecraft::joinMultiplayer( const PingedCompatibleServer& server )
{
	if (isLookingForMultiplayer && netCallback) {
		isLookingForMultiplayer = false;
		return raknetInstance->connect(server.address.ToString(false), server.address.GetPort());
	}
	return false;
}

void Minecraft::hostMultiplayer(int port) {
    // Tear down last instance
    raknetInstance->disconnect();
    delete netCallback;
    netCallback = NULL;

#if !defined(NO_NETWORK)
	netCallback = new ServerSideNetworkHandler(this, raknetInstance);
    #ifdef STANDALONE_SERVER
        raknetInstance->host(user->name, port, 16);
    #else
        raknetInstance->host(user->name, port);
    #endif
#endif
}

//
// Level generation
//
/*static*/

	void* Minecraft::prepareLevel_tspawn(void *p_param)
{
	Minecraft* mc = (Minecraft*) p_param;
	mc->generateLevel("Currently not used", mc->level);
	return 0;
}

void Minecraft::generateLevel( const std::string& message, Level* level )
{
	Stopwatch s;
	s.start();
	prepareLevel(message);
	s.stop();
	s.print("Level generated: ");

	// "Unlock"
	isGeneratingLevel = false;
}

void Minecraft::_levelGenerated()
{
	MC_CRUMB("M levelGenerated: begin");
	bool transferred = false;
#ifndef STANDALONE_SERVER
	if (player == NULL && _transferPlayer != NULL) {
		// we came here through a portal: the same player continues in the new level
		player = _transferPlayer;
		_transferPlayer = NULL;
		transferred = true;
		player->setLevel(level);
		player->dimension = level->dimension->id;
	}
	if (player == NULL) {
		player = (LocalPlayer*) gameMode->createPlayer(level);
		MC_CRUMB("M levelGenerated: player created");
		gameMode->initPlayer(player);
		MC_CRUMB("M levelGenerated: player initialised");
	}

	if (player) {
		player->input = inputHolder->getMoveInput();
	}

	MC_CRUMB("M levelGenerated: renderer");
	if (levelRenderer != NULL) levelRenderer->setLevel(level);
	if (particleEngine != NULL) particleEngine->setLevel(level);

	MC_CRUMB("M levelGenerated: adjustPlayer");
	gameMode->adjustPlayer(player);
	gui.onLevelGenerated();
#endif

	MC_CRUMB("M levelGenerated: validateSpawn");
	level->validateSpawn();
	MC_CRUMB("M levelGenerated: loadPlayer");
	if (transferred) {
		_placeTransferredPlayer();
	} else {
		level->loadPlayer(player, true);
	}
	MC_CRUMB("M levelGenerated: player loaded");
	// if we are client side, we trust the server to have given us a correct position
	if (player && !level->isClientSide) {
		player->resetPos(false);
	}

	this->cameraTargetPlayer = player;

	if (raknetInstance->isServer())
		raknetInstance->announceServer(getAnnounceName());

	MC_CRUMB("M levelGenerated: network");
	if (netCallback) {
		netCallback->levelGenerated(level);
	}

	MC_CRUMB("M levelGenerated: command server");
#if (defined(WIN32) && !defined(MCPE_WEB)) || defined(RPI)
	if (_commandServer && transferred) {
		// the command server already runs (it uses Minecraft::level, so it follows the player into the new level)
	} else {
	if (_commandServer) {
		delete _commandServer;
	}
	_commandServer = new CommandServer(this);
	_commandServer->init(commandPort);
	}
#endif

	if (transferred) _writeDimensionMarkers();

	// Hack to (hopefully) get the players to show (note: in LevelListener
	// instead, since adding yourself always generates a entityAdded)
	//EntityRenderDispatcher::getInstance()->onGraphicsReset();
	_hasSignaledGeneratingLevelFinished = true;
	MC_CRUMB("M levelGenerated: done");
}

Player* Minecraft::respawnPlayer(int playerId) {
	for (unsigned int i = 0; i < level->players.size(); ++i) {
		if (level->players[i]->entityId == playerId) {
			resetPlayer(level->players[i]);
			return level->players[i];
		}
	}
	return NULL;
}

void Minecraft::resetPlayer(Player* player) {
	level->validateSpawn();
	player->reset();

	Pos p;
	if(player->hasRespawnPosition()) {
		p = player->getRespawnPosition();
	}
	else {
		p = level->getSharedSpawnPos();
	}
	player->setPos((float)p.x + 0.5f, (float)p.y + 1.0f, (float)p.z + 0.5f);

	// A friend who dies in the Nether comes back next to somebody who is still there (the world spawn
	// point is somewhere in the rock). The host who dies is sent to the overworld instead.
	if (level->dimension->id == Dimension::NETHER && !player->hasRespawnPosition() && (player != this->player || level->isClientSide)) {
		for (unsigned int i = 0; i < level->players.size(); ++i) {
			Player* other = level->players[i];
			if (other == player || other->health <= 0) continue;
			player->setPos(other->x, other->y, other->z);
			break;
		}
	}
	player->resetPos(true);

	gameMode->initAbilities(player->abilities);
	if (player->inventory->isCreative() != isCreativeMode())
		player->inventory->switchMode(isCreativeMode());
	else if (isCreativeMode())
		player->inventory->clearInventoryWithDefault();
}

void Minecraft::respawnPlayer() {
	// RESET THE FRACKING PLAYER HERE
	//bool slowCheck = false;
	//for (int i = 0; i < level->entities.size(); ++i)
	//	if (level->entities[i] == player) slowCheck = true;
	//
	//LOGI("Has entity? %d, %d\n", level->getEntity(player->entityId), slowCheck);

	resetPlayer(player);

	// tell server (or other client) that we re-spawned
	RespawnPacket packet(player);
	raknetInstance->send(packet);

	// the respawn point is in the overworld (the host takes the friends who are connected along)
	if (level && !level->isClientSide && level->dimension->id != 0 && canChangeDimension())
		requestDimensionChange(0, true);
}

// ---------------------------------------------------------------------------------------------
// Dimensions
// ---------------------------------------------------------------------------------------------
int Minecraft::getDimensionId() {
	return level ? level->dimension->id : 0;
}

void Minecraft::setOldNetherEnabled(bool enabled, bool remember /*= true*/) {
	_oldNetherEnabled = enabled;
	NetherReactor::setEnabled(enabled);
	Recipes::setNetherReactorRecipe(enabled);

	if (remember) {
		const std::string worldPath = _worldPath();
		if (!worldPath.empty()) {
			if (enabled) markerWrite(worldPath + "/old_nether");
			else remove((worldPath + "/old_nether").c_str());
		}
	}

	// the creative inventory of the player who is already in the world
	if (player && player->inventory && player->inventory->isCreative() && player->inventory->hasCreativeTabs()) {
		Inventory* inv = player->inventory;
		bool has = false;
		for (int i = 0; i < inv->getContainerSize(); ++i) {
			ItemInstance* it = inv->getItem(i);
			if (it && it->id == Tile::netherReactor->id) { has = true; break; }
		}
		// (when it is switched off again it just stays in the list until the next time the world is loaded)
		if (enabled && !has) inv->addCreative(Inventory::TAB_BLOCKS, new ItemInstance(Tile::netherReactor));
	}
}

bool Minecraft::canEnableNether() {
#if defined(DEMO_MODE) || defined(STANDALONE_SERVER) || defined(CREATORMODE)
	return false;
#else
	// (every world started from the menu is also hosted for the LAN, so netCallback is no reason to say no)
	if (!level || !player || level->isClientSide) return false;
	if (_levelId.empty() || _levelId == LevelStorageSource::TempLevelId) return false;
	return !_worldPath().empty();
#endif
}

bool Minecraft::canChangeDimension() {
	// (guests of a LAN game follow the host: ServerSideNetworkHandler moves them into the new level)
	return canEnableNether();
}

void Minecraft::requestDimensionChange(int dimensionId, bool respawn /*= false*/) {
	if (!canChangeDimension()) return;
	if (isGeneratingLevel || !_hasSignaledGeneratingLevelFinished) return;
	if (dimensionId != 0 && dimensionId != Dimension::NETHER) return;
	_hasPendingDimensionChange = true;
	_pendingDimension = dimensionId;
	_pendingRespawn = respawn;
}

// Runs at the start of update(), never while a level is ticking its entities.
void Minecraft::_processDimensionChange() {
	if (!_hasPendingDimensionChange) return;
	_hasPendingDimensionChange = false;

#ifndef STANDALONE_SERVER
	const int target = _pendingDimension;
	const bool respawn = _pendingRespawn;
	_pendingRespawn = false;

	if (!canChangeDimension()) return;
	if (isGeneratingLevel || !_hasSignaledGeneratingLevelFinished || _transferPlayer) return;
	const int from = level->dimension->id;
	if (from == target) return;

	MC_CRUMB("M changeDimension: begin");
	LocalPlayer* travelling = player;

	// where we left, in blocks (the portal on the other side is looked for around the same place)
	_transferFromDimension = from;
	_transferX = travelling->x;
	_transferY = travelling->y - travelling->heightOffset;
	_transferZ = travelling->z;
	_transferRespawn = respawn;

	const long seed = level->getSeed();
	const int gameType = level->getLevelData()->getGameType();

	// 1. write the old dimension down (the player is still in it, so the position next to the portal is saved)
	level->saveLevelData();
	level->saveGame();
	level->getChunkSource()->saveAll(true);
	MC_CRUMB("M changeDimension: saved");

	// 2. take the player out of it, so deleting the level does not delete the player
	cameraTargetPlayer = NULL;
	level->detachPlayer(travelling);
	travelling->fishingHookId = 0;	// the bobber and the vehicle stay behind in the old level
	travelling->ridingCart = false;
	travelling->inPortal = false;
	// no player is set while the loading screen opens, so releaseMouse() cannot let go of the keys:
	// a key released during the loading screen would stay "pressed" (the player keeps jumping)
	travelling->releaseAllKeys();

	// a LAN host: the network handler must not keep (or use) the level that is about to go
	if (netCallback) netCallback->levelGenerated(NULL);

	if (levelRenderer) levelRenderer->setLevel(NULL);
	if (particleEngine) particleEngine->setLevel(NULL);

	delete level->getLevelStorage();
	delete level;
	level = NULL;
	_transferPlayer = travelling;
	player = NULL;
	MC_CRUMB("M changeDimension: old level deleted");

	// 3. the new one. It is generated (or loaded) like any other level; _levelGenerated() then puts the player in it.
	Dimension* dimension = NULL;
	std::string path = _levelId;
	if (target == Dimension::NETHER) {
		dimension = new NetherDimension();
		path = _levelId + "/DIM-1";
	}
	level = new ServerLevel(
		storageSource->selectLevel(path, false),
		_levelName,
		LevelSettings(seed, gameType),
		SharedConstants::GeneratorVersion,
		dimension);
	setLevel(level, "Generating level");
	setScreen(new ProgressScreen());
	MC_CRUMB("M changeDimension: new level started");
#endif
}

// A LAN guest follows the host into another dimension. Runs from the network events at the start of update(),
// never while a level is ticking.
LocalPlayer* Minecraft::takePlayerOutOfLevel() {
#ifdef STANDALONE_SERVER
	return NULL;
#else
	if (!level || !player || !level->isClientSide) return NULL;
	if (isGeneratingLevel || !_hasSignaledGeneratingLevelFinished) return NULL;

	// (an open inventory or chest screen belongs to the old level)
	setScreen(new ProgressScreen());

	LocalPlayer* travelling = player;
	cameraTargetPlayer = NULL;
	level->detachPlayer(travelling);
	travelling->fishingHookId = 0;	// the bobber and the vehicle stay behind in the old level
	travelling->ridingCart = false;
	travelling->inPortal = false;
	travelling->releaseAllKeys();

	if (netCallback) netCallback->levelGenerated(NULL);
	if (levelRenderer) levelRenderer->setLevel(NULL);
	if (particleEngine) particleEngine->setLevel(NULL);

	delete level->getLevelStorage();
	delete level;
	level = NULL;
	player = NULL;
	return travelling;
#endif
}

// Called from _levelGenerated() with player == the traveller, who is not in any level yet.
void Minecraft::_placeTransferredPlayer() {
	Player* p = player;

	if (_transferRespawn) {
		// back from the dead: bed or world spawn of the overworld
		Pos sp = p->hasRespawnPosition() ? p->getRespawnPosition() : level->getSharedSpawnPos();
		p->setPos((float)sp.x + 0.5f, (float)sp.y + 1.0f, (float)sp.z + 0.5f);
		p->resetPos(true);
	} else {
		float tx = _transferX, tz = _transferZ, ty = _transferY;
		if (tx < 0) tx = 0; if (tx > 255) tx = 255;
		if (tz < 0) tz = 0; if (tz > 255) tz = 255;
		if (level->dimension->id == Dimension::NETHER) {
			if (ty < 36) ty = 36; if (ty > 116) ty = 116;
		} else {
			if (ty < 6) ty = 6; if (ty > 118) ty = 118;
		}

		float ox = tx, oy = ty, oz = tz;
		PortalForcer::findOrCreatePortal(level, tx, ty, tz, ox, oy, oz);
		p->moveTo(ox, oy, oz, p->yRot, p->xRot);
	}

	p->xd = p->yd = p->zd = 0;
	p->fallDistance = 0;
	if (player) player->releaseAllKeys();
	p->inPortal = false;
	p->portalTime = p->oPortalTime = 0;
	p->portalCooldown = 10;	// do not go straight back while still standing in the portal

	level->addEntity(p);
}

// <world>/DIM-1/active exists while the player is in the Nether (see selectLevel).
void Minecraft::_writeDimensionMarkers() {
	const std::string worldPath = _worldPath();
	if (worldPath.empty()) return;
	if (level->dimension->id == Dimension::NETHER) {
		markerWrite(worldPath + "/DIM-1/active");
	} else {
		remove((worldPath + "/DIM-1/active").c_str());
	}
	// save now, so that quitting right after arriving does not lose where we are
	level->saveLevelData();
}

void Minecraft::onGraphicsReset()
{
#ifndef STANDALONE_SERVER
	textures->clear();
	
	font->onGraphicsReset();
	gui.onGraphicsReset();

	if (levelRenderer) levelRenderer->onGraphicsReset();
	if (gameRenderer) gameRenderer->onGraphicsReset();

	EntityRenderDispatcher::getInstance()->onGraphicsReset();
	TileEntityRenderDispatcher::getInstance()->onGraphicsReset();
#endif
}

int Minecraft::getProgressStatusId() {
	return progressStageStatusId;
}

const char* Minecraft::getProgressMessage()
{
	return progressMessages[progressStageStatusId];
}

bool Minecraft::isLevelGenerated()
{
	return level != NULL && !isGeneratingLevel;
}

LevelStorageSource* Minecraft::getLevelSource()
{
	return storageSource;
}

int Minecraft::getLicenseId() {
	if (!LicenseCodes::isReady(_licenseId))
		_licenseId = platform()->checkLicense();
	return _licenseId;
}

void Minecraft::audioEngineOn() {
#ifndef STANDALONE_SERVER
    soundEngine->enable(true);
#endif
}
void Minecraft::audioEngineOff() {
#ifndef STANDALONE_SERVER
    soundEngine->enable(false);
#endif
}

void Minecraft::setIsCreativeMode(bool isCreative)
{
#ifdef CREATORMODE
	delete gameMode;
	gameMode = new CreatorMode(this);
	_isCreativeMode = true;
#else
	if (!gameMode || isCreative != _isCreativeMode)
	{
		delete gameMode;
		if (isCreative) gameMode = new CreativeMode(this);
		else			gameMode = new SurvivalMode(this);
		_isCreativeMode = isCreative;
	}
#endif
	if (level && level->getLevelData())
		level->getLevelData()->setGameType(_isCreativeMode ? GameType::Creative : GameType::Survival);
	if (player) {
		player->abilities.flying = false;
		player->abilities.mayfly = false;
		player->abilities.instabuild = false;
		player->abilities.invulnerable = false;
		gameMode->initAbilities(player->abilities);
		if (player->inventory && player->inventory->isCreative() != _isCreativeMode)
			player->inventory->switchMode(_isCreativeMode);
	}
}

volatile int g_middleClick = 0; // set by the window procedure (middle mouse button)
int g_diagOff = 0; // diagnostic bisect mask (see main_win32.h)

void Minecraft::debugStats(char* buf, int n) {
	buf[0] = 0;
#ifndef STANDALONE_SERVER
	if (!level) return;
	_snprintf(buf, n, "entities=%d tileEnt=%d particles=%d lightQ=%d dirtyChunks=%d",
		(int)level->entities.size(), (int)level->tileEntities.size(),
		particleEngine ? particleEngine->debugCount() : -1,
		level->debugLightUpdates(),
		levelRenderer ? levelRenderer->debugDirty() : -1);
	buf[n - 1] = 0;
#endif
}

bool Minecraft::isCreativeMode() {
	return _isCreativeMode;
}

bool Minecraft::isKindleFire(int kindleVersion) {
	if (kindleVersion != 1)
		return false;

	std::string model = platform()->getPlatformStringVar(PlatformStringVars::DEVICE_BUILD_MODEL);
	std::string modelLower(model);
	std::transform(modelLower.begin(), modelLower.end(), modelLower.begin(), tolower);

	return (modelLower.find("kindle") != std::string::npos) && (modelLower.find("fire") != std::string::npos);
}

bool Minecraft::transformResolution(int* w, int* h)
{
	bool changed = false;

	// Kindle Fire 1: reporting wrong height in
	// certain cases (e.g. after screen lock)
	if (isKindleFire(1) && *h >= 560 && *h <= 620) {
		*h = 580;
		changed = true;
	}

	return changed;
}

ICreator* Minecraft::getCreator()
{
#ifdef CREATORMODE
	return ((CreatorMode*)gameMode)->getCreator();
#else
	return NULL;
#endif
}

void Minecraft::optionUpdated( const Options::Option* option, bool value ) {
#ifdef WIN32
	if (option == &Options::Option::VSYNC) g_vsync = value ? 1 : 0;
#endif
#ifndef STANDALONE_SERVER
	if (option == &Options::Option::CROSSHAIR_MODE || option == &Options::Option::USE_TOUCHSCREEN) {
		// Switch between touch controls and crosshair (Java-style) controls right away
		_reloadInput();
		gui.onConfigChanged(createConfig(this)); // the number of hotbar slots differs
	}
	if (option == &Options::Option::FANCY_GRAPHICS) {
		// leaves with holes / opaque leaves are part of the chunk geometry: build it again
		if (levelRenderer && level && isLevelGenerated()) levelRenderer->allChanged();
		else { Tile::leaves->setFancy(options.fancyGraphics); Tile::leaves_carried->setFancy(options.fancyGraphics); }
	}
#endif
	if(netCallback != NULL && option == &Options::Option::SERVER_VISIBLE) {
		ServerSideNetworkHandler* ss = (ServerSideNetworkHandler*) netCallback;
		ss->allowIncomingConnections(value);
	}
}

void Minecraft::optionUpdated( const Options::Option* option, float value ) {
#ifndef STANDALONE_SERVER
	if(option == &Options::Option::PIXELS_PER_MILLIMETER) {
		pixelCalcUi.setPixelsPerMillimeter(value * Gui::InvGuiScale);
		pixelCalc.setPixelsPerMillimeter(value);
	}
#endif
}

void Minecraft::optionUpdated( const Options::Option* option, int value ) {
#ifndef STANDALONE_SERVER
	if (option == &Options::Option::GUI_SCALE) setSize(width, height); // re-layout everything with the new size
#endif

}
