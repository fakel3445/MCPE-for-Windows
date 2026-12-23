#ifndef MCPE_MAC_GSCOMPAT_H__
#define MCPE_MAC_GSCOMPAT_H__

// The few Win32 calls Gamespace.cpp uses (critical section, one worker thread,
// directory listing, file times), expressed with POSIX. Only for the Mac build.
#ifdef MCPE_MAC

#include <pthread.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <cstdio>
#include <cstring>
#include <string>

typedef unsigned int DWORD;
typedef unsigned int UINT;
typedef void* LPVOID;
#define WINAPI
#define __int64 long long
#define MAX_PATH 1024
#define CP_ACP 0
#define CP_UTF8 65001
#define INVALID_HANDLE_VALUE ((HANDLE)-1)
#define INVALID_FILE_ATTRIBUTES 0xffffffffu
#define FILE_ATTRIBUTE_DIRECTORY 0x10u
#define FILE_ATTRIBUTE_NORMAL 0x80u
#define FILE_WRITE_ATTRIBUTES 0x100
#define FILE_SHARE_READ 1
#define FILE_SHARE_WRITE 2
#define OPEN_EXISTING 3
#define MOVEFILE_REPLACE_EXISTING 1
#define GetFileExInfoStandard 0

struct FILETIME { DWORD dwLowDateTime, dwHighDateTime; }; // 100 ns units since 1601

inline FILETIME gsFileTime(time_t t) {
	const unsigned long long v = (unsigned long long)t * 10000000ULL + 116444736000000000ULL;
	FILETIME ft;
	ft.dwLowDateTime = (DWORD)(v & 0xffffffffULL);
	ft.dwHighDateTime = (DWORD)(v >> 32);
	return ft;
}

// ---- critical section (recursive, like on Windows) ----
struct CRITICAL_SECTION { pthread_mutex_t m; };
inline void InitializeCriticalSection(CRITICAL_SECTION* cs) {
	pthread_mutexattr_t a;
	pthread_mutexattr_init(&a);
	pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
	pthread_mutex_init(&cs->m, &a);
	pthread_mutexattr_destroy(&a);
}
inline void EnterCriticalSection(CRITICAL_SECTION* cs) { pthread_mutex_lock(&cs->m); }
inline void LeaveCriticalSection(CRITICAL_SECTION* cs) { pthread_mutex_unlock(&cs->m); }

// ---- handles: a thread or a file ----
struct GsHandle {
	bool thread;
	std::string path;                  // file
	pthread_t id;                      // thread
	DWORD (*fn)(LPVOID);
	LPVOID arg;
	volatile bool done;
	bool joined;
	volatile int refs;                 // the creator and the thread itself
};
typedef GsHandle* HANDLE;

inline void gsRelease(GsHandle* h) {
	// a plain mutex: gcc 4.0 (Xcode 2.x) has no __sync builtins
	static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
	pthread_mutex_lock(&m);
	const bool last = --h->refs == 0;
	pthread_mutex_unlock(&m);
	if (last) delete h;
}

inline void* gsThreadMain(void* p) {
	GsHandle* h = (GsHandle*)p;
	h->fn(h->arg);
	h->done = true;
	gsRelease(h);
	return 0;
}

inline HANDLE CreateThread(void*, size_t, DWORD (*fn)(LPVOID), LPVOID arg, DWORD, DWORD*) {
	GsHandle* h = new GsHandle();
	h->thread = true; h->fn = fn; h->arg = arg; h->done = false; h->joined = false; h->refs = 2;
	if (pthread_create(&h->id, 0, gsThreadMain, h) != 0) { delete h; return 0; }
	return h;
}

inline DWORD WaitForSingleObject(HANDLE h, DWORD millis) {
	for (DWORD waited = 0; !h->done && waited < millis; waited += 20) usleep(20000);
	if (!h->done) return 0x102; // timeout
	if (!h->joined) { pthread_join(h->id, 0); h->joined = true; }
	return 0;
}

inline bool CloseHandle(HANDLE h) {
	if (!h || h == INVALID_HANDLE_VALUE) return false;
	if (!h->thread) { delete h; return true; }
	if (!h->joined) pthread_detach(h->id);
	gsRelease(h);
	return true;
}

// ---- files ----
inline HANDLE CreateFileA(const char* path, int, int, void*, int, int, void*) {
	struct stat st;
	if (stat(path, &st) != 0) return INVALID_HANDLE_VALUE;
	GsHandle* h = new GsHandle();
	h->thread = false; h->path = path;
	return h;
}

inline bool SetFileTime(HANDLE h, const FILETIME*, const FILETIME*, const FILETIME* written) {
	const unsigned long long v = ((unsigned long long)written->dwHighDateTime << 32) | written->dwLowDateTime;
	timeval tv[2];
	tv[0].tv_sec = tv[1].tv_sec = (time_t)((v - 116444736000000000ULL) / 10000000ULL);
	tv[0].tv_usec = tv[1].tv_usec = 0;
	return utimes(h->path.c_str(), tv) == 0;
}

struct WIN32_FIND_DATAA {
	DWORD dwFileAttributes;
	FILETIME ftLastWriteTime;
	DWORD nFileSizeLow;
	char cFileName[MAX_PATH];
};

struct GsFind { DIR* dir; std::string folder, suffix; };

inline bool gsFindNext(GsFind* f, WIN32_FIND_DATAA* out) {
	while (dirent* e = readdir(f->dir)) {
		const size_t n = strlen(e->d_name), s = f->suffix.size();
		if (n >= MAX_PATH || n < s || f->suffix.compare(e->d_name + n - s) != 0) continue;
		struct stat st;
		if (stat((f->folder + e->d_name).c_str(), &st) != 0) continue;
		out->dwFileAttributes = S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
		out->ftLastWriteTime = gsFileTime(st.st_mtime);
		out->nFileSizeLow = (DWORD)st.st_size;
		strcpy(out->cFileName, e->d_name);
		return true;
	}
	return false;
}

// patterns: "folder/*" and "folder/*.ext"
#define GS_FIND_INVALID ((GsFind*)-1)
inline GsFind* gsFindFirst(const char* pattern, WIN32_FIND_DATAA* out) {
	const std::string p(pattern);
	const size_t star = p.rfind('*');
	if (star == std::string::npos) return GS_FIND_INVALID;
	GsFind* f = new GsFind();
	f->folder = p.substr(0, star);
	f->suffix = p.substr(star + 1);
	f->dir = opendir(f->folder.c_str());
	if (f->dir && gsFindNext(f, out)) return f;
	if (f->dir) closedir(f->dir);
	delete f;
	return GS_FIND_INVALID;
}
inline void gsFindClose(GsFind* f) { closedir(f->dir); delete f; }

inline DWORD GetFileAttributesA(const char* path) {
	struct stat st;
	if (stat(path, &st) != 0) return INVALID_FILE_ATTRIBUTES;
	return S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
}
struct WIN32_FILE_ATTRIBUTE_DATA { DWORD nFileSizeLow; };
inline bool GetFileAttributesExA(const char* path, int, WIN32_FILE_ATTRIBUTE_DATA* out) {
	struct stat st;
	if (stat(path, &st) != 0) return false;
	out->nFileSizeLow = (DWORD)st.st_size;
	return true;
}
inline bool MoveFileExA(const char* from, const char* to, int) { return rename(from, to) == 0; }
inline bool DeleteFileA(const char* path) { return unlink(path) == 0; }
inline bool CreateDirectoryA(const char* path, void*) { return mkdir(path, 0755) == 0; }
inline bool RemoveDirectoryA(const char* path) { return rmdir(path) == 0; }
inline DWORD GetCurrentDirectoryA(DWORD size, char* out) { return getcwd(out, size) ? (DWORD)strlen(out) : 0; }

#endif
#endif /*MCPE_MAC_GSCOMPAT_H__*/
