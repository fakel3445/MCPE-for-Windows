// Mac OS X entry point (the counterpart of main.cpp + main_win32.h).
// The window itself lives in platform/mac/MacWindow.m.
#ifdef MCPE_MAC

#include "platform/log.h"
#include "NinecraftApp.h"
#include "AppPlatform_mac.h"
#include "platform/input/Keyboard.h"
#include "platform/input/Mouse.h"
#include "platform/input/Multitouch.h"
#include "client/gamespace/Gamespace.h"
#include "client/Stats.h"
#include "client/Achievements.h"
#include "client/gui/screens/PhotoAlbumScreen.h"
#include "platform/mac/MacHost.h"

#include "util/Crumb.h"

#include <cstdio>
#include <cstring>
#include <ctime>
#include <dlfcn.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/ucontext.h>
#include <string>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>

unsigned char g_macKeyState[256];
bool g_macFocused = true;
extern volatile int g_middleClick;
extern int g_vsync;

static App* g_app = 0;
static bool g_running = true;
static bool g_fullscreen = false;
static bool g_cursorCaptured = false;
static int g_vsyncApplied = -1;

// ---- functions the game code expects from the platform ----
bool platformIsFullscreen() { return g_fullscreen; }
void platformRequestQuit() { g_running = false; }
void platformMakeDir(const char* path) { mkdir(path, 0755); }
void platformSetCursorCaptured(bool captured) { g_cursorCaptured = captured; macSetCursorCaptured(captured ? 1 : 0); }
bool platformIsCursorCaptured() { return g_cursorCaptured && g_macFocused; }
void mcpeSwapBuffers() {
	if (g_vsyncApplied != g_vsync) { macSetVsync(g_vsync); g_vsyncApplied = g_vsync; }
	macSwapBuffers();
}

// Mac key code -> Windows virtual-key code (what the game code works with)
static int virtualKey(int code) {
	static const unsigned char table[128] = {
		'A','S','D','F','H','G','Z','X','C','V',  0,'B','Q','W','E','R',    //   0
		'Y','T','1','2','3','4','6','5',187,'9','7',189,'8','0',221,'O',    //  16
		'U',219,'I','P', 13,'L','J',222,'K',186,220,188,191,'N','M',190,    //  32
		  9, 32,192,  8,  0, 27,  0,  0, 16, 20, 18, 17, 16, 18, 17,  0,   //  48
		  0,110,  0,106,  0,107,  0,  0,  0,  0,  0,111, 13,  0,109,  0,   //  64
		  0,  0, 96, 97, 98, 99,100,101,102,103,  0,104,105,  0,  0,  0,   //  80
		116,117,118,114,119,120,  0,122,  0,  0,  0,  0,  0,121,  0,123,   //  96
		  0,  0,  0, 36, 33, 46,115, 35,113, 34,112, 37, 39, 40, 38,  0    // 112
	};
	return (code >= 0 && code < 128) ? table[code] : 0;
}

// ---- events from MacWindow.m ----
extern "C" void mcMacToggleFullscreen(void) {
	g_fullscreen = !g_fullscreen;
	macSetFullscreen(g_fullscreen ? 1 : 0);
}

extern "C" void mcMacKey(int macKeyCode, int down) {
	const int vk = virtualKey(macKeyCode);
	if (!vk) return;
	if (vk == 122) { if (down) mcMacToggleFullscreen(); return; } // F11
	g_macKeyState[vk] = down ? 1 : 0;
	Keyboard::feed((unsigned char)vk, down);
}

extern "C" void mcMacText(int c) {
	if (c >= 32 && c < 127) Keyboard::feedText((char)c);
}

extern "C" void mcMacMouseButton(int button, int down, int x, int y) {
	if (button == 3) { if (down) g_middleClick = 1; return; }
	Mouse::feed(button == 1 ? MouseAction::ACTION_LEFT : MouseAction::ACTION_RIGHT, down, x, y);
	if (button == 1) Multitouch::feed(1, down, x, y, 0);
}

extern "C" void mcMacMouseMove(int x, int y, int dx, int dy) {
	if (dx || dy) {
		Mouse::feed(MouseAction::ACTION_MOVE, 0, x, y, dx, dy);
		return;
	}
	Mouse::feed(MouseAction::ACTION_MOVE, 0, x, y);
	Multitouch::feed(0, 0, x, y, 0);
}

extern "C" void mcMacWheel(int notches) {
	Mouse::feed(MouseAction::ACTION_WHEEL, 0, Mouse::getX(), Mouse::getY(), 0, (short)notches);
}

extern "C" void mcMacResize(int width, int height) {
	if (g_app && width > 0 && height > 0) g_app->setSize(width, height);
}

extern "C" void mcMacFocus(int focused) {
	g_macFocused = focused != 0;
	if (!focused) { // the key releases go to another program: let go of everything
		for (int vk = 1; vk < 256; ++vk) {
			if (g_macKeyState[vk]) { g_macKeyState[vk] = 0; Keyboard::feed((unsigned char)vk, 0); }
		}
	}
}

extern "C" void mcMacQuit(void) { g_running = false; }

// ---- crash.log (next to options.txt) ----
static void crashWrite(int fd, const char* s) { if (write(fd, s, strlen(s)) < 0) {} }

static void crashAddress(int fd, const char* label, void* address) {
	char line[512];
	Dl_info info;
	if (dladdr(address, &info) && info.dli_sname)
		snprintf(line, sizeof(line), "  %s %p %s+0x%lx\n", label, address, info.dli_sname, (unsigned long)((char*)address - (char*)info.dli_saddr));
	else
		snprintf(line, sizeof(line), "  %s %p\n", label, address);
	crashWrite(fd, line);
}

static void crashHandler(int sig, siginfo_t* info, void* context) {
	const int fd = open("crash.log", O_WRONLY | O_CREAT | O_APPEND, 0644);
	if (fd >= 0) {
		char line[256];
		const time_t now = time(NULL);
		snprintf(line, sizeof(line), "=== crash %s", ctime(&now));
		crashWrite(fd, line);
		snprintf(line, sizeof(line), "signal=%d address=%p\n", sig, info ? info->si_addr : 0);
		crashWrite(fd, line);

		// the last places the game passed (see util/Crumb.h)
		crashWrite(fd, "last steps (oldest first):\n");
		const unsigned int n = g_crumbs.n;
		for (unsigned int i = n > 32 ? n - 32 : 0; i < n; ++i) {
			const char* s = g_crumbs.s[i & 31];
			if (s) { crashWrite(fd, "  - "); crashWrite(fd, s); crashWrite(fd, "\n"); }
		}

		void** frame = (void**)__builtin_frame_address(0);
#if defined(__APPLE__) && defined(__i386__)
		// the registers at the moment of the fault (the field names changed in 10.5)
		const ucontext_t* uc = (const ucontext_t*)context;
	#if defined(__DARWIN_UNIX03) && __DARWIN_UNIX03
		crashAddress(fd, "eip", (void*)uc->uc_mcontext->__ss.__eip);
		frame = (void**)uc->uc_mcontext->__ss.__ebp;
	#else
		crashAddress(fd, "eip", (void*)uc->uc_mcontext->ss.eip);
		frame = (void**)uc->uc_mcontext->ss.ebp;
	#endif
#else
		(void)context;
#endif
		// frame pointer chain (the program is built with -fno-omit-frame-pointer)
		for (int i = 0; i < 32 && frame && !((unsigned long)frame & 3); ++i) {
			void** next = (void**)frame[0];
			if (!frame[1]) break;
			crashAddress(fd, "at ", frame[1]);
			if (next <= frame || (char*)next - (char*)frame > 0x100000) break; // the stack grows down
			frame = next;
		}
		crashWrite(fd, "\n");
		close(fd);
	}
	signal(sig, SIG_DFL); // let the system report it as well
	raise(sig);
}

static void installCrashHandler() {
	static char stack[64 * 1024]; // so that a stack overflow can be reported too
	stack_t ss;
	memset(&ss, 0, sizeof(ss));
	ss.ss_sp = stack;
	ss.ss_size = sizeof(stack);
	sigaltstack(&ss, 0);

	struct sigaction sa;
	memset(&sa, 0, sizeof(sa));
	sa.sa_sigaction = crashHandler;
	sa.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESETHAND;
	sigemptyset(&sa.sa_mask);
	static const int signals[] = { SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT };
	for (int i = 0; i < 5; ++i) sigaction(signals[i], &sa, 0);
	signal(SIGPIPE, SIG_IGN); // a command server client that went away must not end the game
}

// Run from ~/Library/Application Support/MinecraftPE (options, worlds, screenshots);
// "data" there is a link to the assets inside the application.
static bool setupWorkingDirectory() {
	char support[1024] = "", resources[1024] = "";
	macSupportPath(support, sizeof(support));
	macResourcePath(resources, sizeof(resources));
	if (!support[0] || chdir(support) != 0) return false;
	const std::string assets = std::string(resources) + "/data";
	struct stat st;
	if (stat((assets + "/images/terrain.png").c_str(), &st) == 0) {
		if (lstat("data", &st) == 0 && S_ISLNK(st.st_mode)) unlink("data"); // the application may have been moved
		symlink(assets.c_str(), "data");
	}
	return stat("data/images/terrain.png", &st) == 0;
}

int main(int, char**) {
	macInit();
	if (!setupWorkingDirectory()) {
		macAlert("The game data is missing: data/images/terrain.png was not found.");
		return 1;
	}
	installCrashHandler(); // crash.log goes into the data folder

	AppContext appContext;
	appContext.platform = new AppPlatform_mac();
	appContext.doRender = true;
	if (!macCreateWindow(appContext.platform->getScreenWidth(), appContext.platform->getScreenHeight())) {
		macAlert("Cannot create an OpenGL context.");
		return 1;
	}
	printf("OpenGL: %s / %s / %s\n", (const char*)glGetString(GL_VENDOR), (const char*)glGetString(GL_RENDERER), (const char*)glGetString(GL_VERSION));
	glInit();

	App* app = new NinecraftApp();
	g_app = app;
	((NinecraftApp*)app)->externalStoragePath = ".";
	((NinecraftApp*)app)->externalCacheStoragePath = ".";
	app->init(appContext);
	Gamespace::get().init((Minecraft*)app);
	Stats::init((Minecraft*)app);
	Achievements::init((Minecraft*)app);
	PhotoAlbumScreen::setMinecraft((Minecraft*)app);
	Gamespace::get().onGameStart((Minecraft*)app); // auto-sync at startup (if enabled)
	int width = 0, height = 0;
	macGetViewSize(&width, &height);
	app->setSize(width, height);

	while (g_running && !app->wantToQuit()) {
		macPumpEvents();
		timeval before, after;
		gettimeofday(&before, 0);
		app->update();
		gettimeofday(&after, 0);
		// without vsync (or when the window is hidden) do not spin faster than ~250 fps
		const long used = (after.tv_sec - before.tv_sec) * 1000000L + (after.tv_usec - before.tv_usec);
		if (used < 4000) usleep(4000 - used);
	}

	platformSetCursorCaptured(false);
	// closed while a world was being generated: let that thread finish first
	while (((Minecraft*)app)->generatingLevel()) usleep(20000);
	Stats::save();
	Gamespace::get().shutdown(); // let a running sync finish
	g_app = 0; // no more resize events for a game that is going away
	delete app;
	appContext.platform->finish();
	delete appContext.platform;
	macShutdown();
	return 0;
}

#endif /*MCPE_MAC*/
