#ifndef MCPE_WEBCOMPAT_H__
#define MCPE_WEBCOMPAT_H__

// Browser build only: tiny replacement for the few Win32 calls the game code uses directly
// (async key state and "window has the focus"). The state is filled by main_web.h.
#ifdef MCPE_WEB

#include <cstdio>
#define _snprintf snprintf // MSVC name used by a few diagnostics

extern unsigned char g_webKeyState[256]; // 1 = key currently down (JS keyCode == Windows virtual-key code)
extern bool g_webFocused;                // the page has the focus

#ifndef VK_TAB
	#define VK_TAB		0x09
#endif
#ifndef VK_CONTROL
	#define VK_CONTROL	0x11
#endif

typedef void* HWND;

// like the Win32 function: the high bit is set (negative value) while the key is down
inline short GetAsyncKeyState(int vk) { return (vk > 0 && vk < 256 && g_webKeyState[vk]) ? (short)0x8001 : (short)0; }
inline HWND GetActiveWindow() { return g_webFocused ? (HWND)1 : (HWND)0; }

#endif
#endif /*MCPE_WEBCOMPAT_H__*/
