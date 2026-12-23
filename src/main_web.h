#ifndef MAIN_WEB_H__
#define MAIN_WEB_H__

// Entry point of the browser build (Emscripten + WebGL). Counterpart of main_win32.h:
//  - WebGL context on <canvas id="canvas">, fixed function GL through -sLEGACY_GL_EMULATION
//  - keyboard / mouse / wheel / pointer lock ("mouse look") / focus / fullscreen
//  - the frame loop is driven by requestAnimationFrame; there are no threads, so the jobs
//    queued by CThread (level generation) are run between two frames
//  - the page (demo/index.php) hands the login of the website over in Module.mcpeSession
//
// NOTE: inside EM_JS bodies only block comments may be used (the body is a macro argument)

#include <emscripten.h>
#include <emscripten/html5.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <sys/stat.h>

#include "client/renderer/gles.h"
#include "platform/input/Keyboard.h"
#include "platform/input/Mouse.h"
#include "platform/input/Multitouch.h"
#include "platform/CThread.h"
#include "AppPlatform_web.h"
#include "client/gamespace/Gamespace.h"
#include "client/Stats.h"
#include "client/Achievements.h"
#include "client/gui/screens/PhotoAlbumScreen.h"

extern volatile int g_middleClick;

// read by the GetAsyncKeyState()/GetActiveWindow() replacements (platform/web/webcompat.h)
unsigned char g_webKeyState[256];
bool g_webFocused = true;

namespace {

App* g_app = 0;
AppContext g_ctx;
bool g_quit = false;
bool g_fatal = false;

int g_width = 854, g_height = 480;        // size of the drawing buffer (= what the game sees)
int g_cssW = 854, g_cssH = 480;           // size of the canvas on the page
double g_scaleX = 1.0, g_scaleY = 1.0;    // css pixels -> buffer pixels

bool g_wantCapture = false;               // the game wants mouse look right now
bool g_locked = false;                    // the browser really locked the pointer
bool g_hintShown = false;
bool g_swallowMouseUp = false;            // the click that only grabbed the mouse
double g_wheelAcc = 0;
int g_jobDelay = 0;

} // namespace

// ---------------------------------------------------------------------------
// Page glue (JavaScript)
// ---------------------------------------------------------------------------

// the JavaScript below uses the virtual file system (FS)
EM_JS_DEPS(mcpe_web_deps, "$FS");

/* called once at the start: game folders, the login of the website, options from localStorage */
EM_JS(void, mcpe_web_init, (), {
	try { FS.mkdir('/games'); } catch (e) {}
	try { FS.mkdir('/games/com.mojang'); } catch (e) {}

	/* the page hands the login of the website over (see demo/index.php) */
	try {
		var s = Module.mcpeSession;
		if (s && s.token && s.user) {
			var txt = 'user=' + s.user + '\ntoken=' + s.token + '\nauto=0\nshots=0\n';
			if (s.url) txt += 'url=' + s.url + '\n';
			FS.writeFile('/games/com.mojang/gamespace.txt', txt);
		}
	} catch (e) {}

	/* options.txt is kept in the browser (localStorage) between visits */
	var KEY = 'mcpe_demo_options';
	var last = '';
	try {
		var o = window.localStorage.getItem(KEY);
		if (o) { FS.writeFile('/options.txt', o); last = o; }
	} catch (e) {}
	var save = function () {
		try {
			var t = FS.readFile('/options.txt', { encoding: 'utf8' });
			if (t !== last) { last = t; window.localStorage.setItem(KEY, t); }
		} catch (e) {}
	};
	setInterval(save, 4000);
	window.addEventListener('pagehide', save);
	document.addEventListener('visibilitychange', function () { if (document.hidden) save(); });

	/* no browser context menu on the game, no text selection / dragging */
	var c = Module['canvas'] || document.getElementById('canvas');
	if (c) {
		c.addEventListener('contextmenu', function (ev) { ev.preventDefault(); });
		c.setAttribute('tabindex', '0');
		try { c.focus(); } catch (e) {}
	}
});

EM_JS(int, mcpe_web_width, (), { return Math.max(1, window.innerWidth | 0); });
EM_JS(int, mcpe_web_height, (), { return Math.max(1, window.innerHeight | 0); });

EM_JS(int, mcpe_web_is_fullscreen, (), { return document.fullscreenElement ? 1 : 0; });
EM_JS(void, mcpe_web_toggle_fullscreen, (), {
	try {
		if (document.fullscreenElement) document.exitFullscreen();
		else document.documentElement.requestFullscreen();
	} catch (e) {}
});

/* asks the browser for the pointer lock (works while the last click / key press is still "fresh") */
EM_JS(void, mcpe_web_lock, (), {
	var c = Module['canvas'] || document.getElementById('canvas');
	if (!c || document.pointerLockElement === c) return;
	try {
		var p = c.requestPointerLock({ unadjustedMovement: true });
		if (p && p.catch) p.catch(function () { try { c.requestPointerLock(); } catch (e) {} });
	} catch (e) {
		try { c.requestPointerLock(); } catch (e2) {}
	}
});
EM_JS(void, mcpe_web_unlock, (), {
	try { if (document.exitPointerLock) document.exitPointerLock(); } catch (e) {}
});

/* "click to play" hint of the page while the game waits for the mouse */
EM_JS(void, mcpe_web_hint, (int on), { if (Module.onCaptureHint) Module.onCaptureHint(on ? true : false); });
EM_JS(void, mcpe_web_ready, (), { if (Module.onStarted) Module.onStarted(); });
EM_JS(void, mcpe_web_quit, (), { if (Module.onQuit) Module.onQuit(); });
EM_JS(void, mcpe_web_fatal, (const char* msg), {
	var e = msg; while (HEAPU8[e]) e++;
	var text = new TextDecoder().decode(HEAPU8.subarray(msg, e));
	if (Module.onFatal) Module.onFatal(text); else console.error(text);
});

/* lets the browser download a file of the virtual file system (screenshots) */
EM_JS(void, mcpe_web_download, (const char* path), {
	var e = path; while (HEAPU8[e]) e++;
	var p = new TextDecoder().decode(HEAPU8.subarray(path, e));
	try {
		var data = FS.readFile(p);
		var blob = new Blob([data], { type: 'image/png' });
		var a = document.createElement('a');
		a.href = URL.createObjectURL(blob);
		a.download = p.split('/').pop();
		a.style.display = 'none';
		document.body.appendChild(a);
		a.click();
		document.body.removeChild(a);
		setTimeout(function () { URL.revokeObjectURL(a.href); }, 20000);
	} catch (err) {}
});

// ---------------------------------------------------------------------------
// Functions the game code expects from the platform (see main_win32.h)
// ---------------------------------------------------------------------------
// size of the drawing buffer; used by AppPlatform_web::getScreenWidth() / getScreenHeight()
int webBufferWidth()  { return g_width; }
int webBufferHeight() { return g_height; }

bool platformIsFullscreen() { return mcpe_web_is_fullscreen() != 0; }

void platformRequestQuit() { g_quit = true; }

void platformMakeDir(const char* path) { mkdir(path, 0755); }

void platformOfferDownload(const char* path) { mcpe_web_download(path); }

/** Called from MouseHandler (game code) when the mouse is grabbed / released */
void platformSetCursorCaptured(bool captured) {
	g_wantCapture = captured;
	if (captured) {
		if (!g_locked) mcpe_web_lock();
	} else {
		g_swallowMouseUp = false;
		if (g_locked) mcpe_web_unlock();
	}
}

bool platformIsCursorCaptured() { return g_locked; }

// ---------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------
namespace {

void releaseAllKeys() {
	for (int i = 0; i < 256; ++i) {
		if (g_webKeyState[i]) {
			g_webKeyState[i] = 0;
			Keyboard::feed((unsigned char)i, 0);
		}
	}
}

// Firefox reports some keys with other codes than the other browsers / Windows
int normalizeKeyCode(int code) {
	switch (code) {
	case 59:  return 186;	// ;
	case 61:  return 187;	// =
	case 173: return 189;	// -
	default:  return code;
	}
}

void tryLockFromGesture() {
	if (g_wantCapture && !g_locked) mcpe_web_lock();
}

EM_BOOL onKey(int type, const EmscriptenKeyboardEvent* e, void*) {
	const bool down = (type == EMSCRIPTEN_EVENT_KEYDOWN);
	const int code = normalizeKeyCode((int)e->keyCode);
	if (code <= 0 || code > 255) return EM_FALSE;

	// keys that belong to the browser: reload, developer tools, shortcuts with Ctrl / Cmd
	const bool browserKey = e->ctrlKey || e->metaKey || code == 116 /*F5*/ || code == 123 /*F12*/;

	if (code == 122) { // F11 -> full screen of the page (like the desktop version)
		if (down && !e->repeat) mcpe_web_toggle_fullscreen();
		return EM_TRUE;
	}

	if (down) tryLockFromGesture();

	if (down) {
		g_webKeyState[code] = 1;
		Keyboard::feed((unsigned char)code, 1);
		// text typed into chat / sign / name boxes (printable ASCII)
		if (!e->ctrlKey && !e->metaKey && !e->altKey && e->key[0] && !e->key[1]) {
			const unsigned char ch = (unsigned char)e->key[0];
			if (ch >= 32 && ch < 127) Keyboard::feedText((char)ch);
		}
	} else {
		g_webKeyState[code] = 0;
		Keyboard::feed((unsigned char)code, 0);
	}
	return browserKey ? EM_FALSE : EM_TRUE;
}

EM_BOOL onMouse(int type, const EmscriptenMouseEvent* e, void*) {
	int x, y;
	if (g_locked) {
		x = g_width / 2;
		y = g_height / 2;
	} else {
		// the canvas covers the whole page, so page coordinates are canvas coordinates
		x = (int)(e->clientX * g_scaleX);
		y = (int)(e->clientY * g_scaleY);
	}

	switch (type) {
	case EMSCRIPTEN_EVENT_MOUSEDOWN:
		if (g_wantCapture && !g_locked) {
			// the first click only grabs the mouse, it must not hit / place anything
			mcpe_web_lock();
			g_swallowMouseUp = true;
			return EM_TRUE;
		}
		if (e->button == 0) {
			Mouse::feed(MouseAction::ACTION_LEFT, 1, x, y);
			Multitouch::feed(1, 1, x, y, 0);
		} else if (e->button == 1) {
			g_middleClick = 1;
		} else if (e->button == 2) {
			Mouse::feed(MouseAction::ACTION_RIGHT, 1, x, y);
		}
		return EM_TRUE;

	case EMSCRIPTEN_EVENT_MOUSEUP:
		if (g_swallowMouseUp) {
			g_swallowMouseUp = false;
			return EM_TRUE;
		}
		tryLockFromGesture();
		if (e->button == 0) {
			Mouse::feed(MouseAction::ACTION_LEFT, 0, x, y);
			Multitouch::feed(1, 0, x, y, 0);
		} else if (e->button == 2) {
			Mouse::feed(MouseAction::ACTION_RIGHT, 0, x, y);
		}
		return EM_TRUE;

	case EMSCRIPTEN_EVENT_MOUSEMOVE:
		if (g_locked) {
			// mouse look: the movement is reported relative to the middle of the window
			const int dx = (int)e->movementX;
			const int dy = (int)e->movementY;
			if (dx != 0 || dy != 0)
				Mouse::feed(MouseAction::ACTION_MOVE, 0, x, y, dx, dy);
			return EM_TRUE;
		}
		Mouse::feed(MouseAction::ACTION_MOVE, 0, x, y);
		Multitouch::feed(0, 0, x, y, 0);
		return EM_TRUE;
	}
	return EM_FALSE;
}

EM_BOOL onWheel(int, const EmscriptenWheelEvent* e, void*) {
	double d = e->deltaY;
	if (d == 0) return EM_FALSE;
	// normalize to "notches": pixels (Chrome: 100 per notch), lines (Firefox: 3 per notch), pages
	if (e->deltaMode == DOM_DELTA_PIXEL) d /= 100.0;
	else if (e->deltaMode == DOM_DELTA_LINE) d /= 3.0;
	g_wheelAcc += d;
	int notches = 0;
	while (g_wheelAcc >= 1.0)  { g_wheelAcc -= 1.0; --notches; }	// scrolling down
	while (g_wheelAcc <= -1.0) { g_wheelAcc += 1.0; ++notches; }	// scrolling up
	if (notches != 0)
		Mouse::feed(MouseAction::ACTION_WHEEL, 0, Mouse::getX(), Mouse::getY(), 0, (short)notches);
	return EM_TRUE;
}

EM_BOOL onFocus(int type, const EmscriptenFocusEvent*, void*) {
	g_webFocused = (type == EMSCRIPTEN_EVENT_FOCUS);
	if (!g_webFocused) releaseAllKeys();
	return EM_FALSE;
}

EM_BOOL onPointerLockChange(int, const EmscriptenPointerlockChangeEvent* e, void*) {
	const bool wasLocked = g_locked;
	g_locked = e->isActive != 0;
	if (wasLocked && !g_locked && g_wantCapture) {
		// The browser took the mouse back (Esc, Alt+Tab, ...). Esc is not delivered to the page
		// in that case, so open the pause menu the same way the Esc key would.
		Keyboard::feed((unsigned char)27, 1);
		Keyboard::feed((unsigned char)27, 0);
		releaseAllKeys();
	}
	return EM_FALSE;
}

// Follows the size of the browser window; very large windows are rendered smaller and scaled up
void applySize() {
	const int cw = mcpe_web_width(), ch = mcpe_web_height();
	if (cw == g_cssW && cw > 0 && ch == g_cssH) return;
	g_cssW = cw;
	g_cssH = ch;
	const int longSide = cw > ch ? cw : ch;
	const double k = longSide > 1600 ? 1600.0 / longSide : 1.0;
	g_width  = (int)(cw * k); if (g_width  < 1) g_width  = 1;
	g_height = (int)(ch * k); if (g_height < 1) g_height = 1;
	g_scaleX = (double)g_width  / cw;
	g_scaleY = (double)g_height / ch;
	emscripten_set_canvas_element_size("#canvas", g_width, g_height);
	if (g_app) g_app->setSize(g_width, g_height);
}

void shutdownGame() {
	emscripten_cancel_main_loop();
	g_wantCapture = false;
	if (g_locked) mcpe_web_unlock();
	Stats::save();
	Gamespace::get().shutdown();
	mcpe_web_quit();
}

void frame() {
	if (g_fatal) return;
	if (g_quit || g_app->wantToQuit()) {
		shutdownGame();
		return;
	}
	applySize();
	g_app->update();

	// no threads in the browser: run the queued background job (level generation) now and then.
	// A few frames are rendered first so that the "generating level" screen is on the page.
	if (CThread::hasPending()) {
		if (++g_jobDelay >= 3) {
			g_jobDelay = 0;
			CThread::runPending();
		}
	} else {
		g_jobDelay = 0;
	}

	const bool hint = g_wantCapture && !g_locked;
	if (hint != g_hintShown) {
		g_hintShown = hint;
		mcpe_web_hint(hint ? 1 : 0);
	}
}

} // namespace

int main(int, char**) {
	mcpe_web_init();

	g_ctx.platform = new AppPlatform_web();
	g_ctx.doRender = true;
	g_cssW = g_cssH = 0;	// forces the first applySize()

	// WebGL 1 context (the fixed function pipeline is emulated by Emscripten on top of it)
	EmscriptenWebGLContextAttributes attr;
	emscripten_webgl_init_context_attributes(&attr);
	attr.alpha = EM_FALSE;
	attr.depth = EM_TRUE;
	attr.stencil = EM_FALSE;
	attr.antialias = EM_FALSE;
	attr.premultipliedAlpha = EM_FALSE;
	attr.preserveDrawingBuffer = EM_FALSE;
	attr.powerPreference = EM_WEBGL_POWER_PREFERENCE_HIGH_PERFORMANCE;
	attr.failIfMajorPerformanceCaveat = EM_FALSE;
	attr.majorVersion = 1;
	attr.minorVersion = 0;
	attr.enableExtensionsByDefault = 1;

	EMSCRIPTEN_WEBGL_CONTEXT_HANDLE ctx = emscripten_webgl_create_context("#canvas", &attr);
	if (ctx <= 0) {
		g_fatal = true;
		mcpe_web_fatal("WebGL is not available in this browser.");
		return 1;
	}
	emscripten_webgl_make_context_current(ctx);

	glInit();

	applySize();	// sets the canvas / buffer size from the size of the browser window

	g_app = new MAIN_CLASS();
	((MAIN_CLASS*)g_app)->externalStoragePath = ".";
	((MAIN_CLASS*)g_app)->externalCacheStoragePath = ".";

	g_app->init(g_ctx);
	Gamespace::get().init((Minecraft*)g_app);
	Stats::init((Minecraft*)g_app);
	Achievements::init((Minecraft*)g_app);
	PhotoAlbumScreen::setMinecraft((Minecraft*)g_app);
	Gamespace::get().onGameStart((Minecraft*)g_app);
	g_app->setSize(g_width, g_height);

	emscripten_set_keydown_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, 0, 1, onKey);
	emscripten_set_keyup_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, 0, 1, onKey);
	emscripten_set_mousedown_callback("#canvas", 0, 1, onMouse);
	emscripten_set_mouseup_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, 0, 1, onMouse);
	emscripten_set_mousemove_callback("#canvas", 0, 1, onMouse);
	emscripten_set_wheel_callback("#canvas", 0, 1, onWheel);
	emscripten_set_focus_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, 0, 1, onFocus);
	emscripten_set_blur_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, 0, 1, onFocus);
	emscripten_set_pointerlockchange_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, 0, 1, onPointerLockChange);

	mcpe_web_ready();

	// requestAnimationFrame loop. simulate_infinite_loop = 1: main() does not return.
	emscripten_set_main_loop(frame, 0, 1);
	return 0;
}

#endif /*MAIN_WEB_H__*/
