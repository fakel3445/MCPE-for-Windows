#ifndef MCPE_MACHOST_H__
#define MCPE_MACHOST_H__

/*
 * Plain C border between the game (C++) and the Mac system code.
 * The Cocoa / CoreAudio headers define names like Button, Point or check() that
 * clash with the game, so they are only included on the other side of this file.
 */
#ifdef __cplusplus
extern "C" {
#endif

/* MacWindow.m */
void macInit(void);                                  /* application object, autorelease pool */
int  macCreateWindow(int width, int height);         /* window + OpenGL context; 0 = failed */
void macPumpEvents(void);                            /* delivers events through the mcMac* callbacks */
void macSwapBuffers(void);
void macSetVsync(int on);
void macSetCursorCaptured(int captured);
void macSetFullscreen(int fullscreen);
void macGetViewSize(int* width, int* height);
void macShutdown(void);
void macResourcePath(char* out, int cap);            /* Minecraft.app/Contents/Resources */
void macSupportPath(char* out, int cap);             /* ~/Library/Application Support/MinecraftPE */
void macAlert(const char* message);

/* implemented in main_mac.cpp, called by MacWindow.m */
void mcMacKey(int macKeyCode, int down);
void mcMacText(int character);
void mcMacMouseButton(int button, int down, int x, int y); /* 1 = left, 2 = right, 3 = middle */
void mcMacMouseMove(int x, int y, int dx, int dy);
void mcMacWheel(int notches);
void mcMacResize(int width, int height);
void mcMacFocus(int focused);
void mcMacQuit(void);
void mcMacToggleFullscreen(void);

/* MacHttp.m: blocking request (POST when body != NULL). Returns the HTTP status, 0 = no answer
   (errorCode = NSURLError code). *out is malloc'ed, the caller frees it. */
int macHttpRequest(const char* url, const void* body, int bodyLen, const char* contentType,
		const char* cookie, char** out, int* outLen, int* errorCode);

/* MacAudio.c: 44100 Hz, 16 bit stereo output; the callback runs on the audio thread */
typedef void (*MacAudioCallback)(void* user, short* interleavedStereo, int frames);
int  macAudioStart(MacAudioCallback callback, void* user);
void macAudioStop(void);

#ifdef __cplusplus
}
#endif

#endif /*MCPE_MACHOST_H__*/
