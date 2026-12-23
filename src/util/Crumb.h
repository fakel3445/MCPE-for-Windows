#ifndef NET_MINECRAFT_UTIL__Crumb_H__
#define NET_MINECRAFT_UTIL__Crumb_H__

// A tiny "breadcrumb" trail for crash diagnostics: the last 32 places the game passed
// are remembered and printed by the crash handler (crash.log) on Windows.
// MC_CRUMB() only stores a pointer to a string literal, so it is cheap and thread-safe enough.
struct CrumbTrail {
	const char* volatile s[32];
	volatile unsigned n;
};
extern CrumbTrail g_crumbs;
// optional callback (set by the Windows heap checker, see main_win32.h)
extern void (*g_crumbHook)(const char*);
inline void mcCrumb(const char* s) {
	g_crumbs.s[g_crumbs.n & 31] = s; g_crumbs.n = g_crumbs.n + 1;
	if (g_crumbHook) g_crumbHook(s);
}
#define MC_CRUMB(s) mcCrumb(s)

#endif /*NET_MINECRAFT_UTIL__Crumb_H__*/
