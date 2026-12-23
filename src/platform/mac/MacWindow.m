/*
 * Cocoa window, OpenGL context and input. Objective-C 1.0 with manual
 * retain/release, so that it builds with the Mac OS X 10.4 tools.
 */
#import <Cocoa/Cocoa.h>
#import <OpenGL/OpenGL.h>
#import <OpenGL/gl.h>
#import <ApplicationServices/ApplicationServices.h>
#include "MacHost.h"

@interface McView : NSOpenGLView
@end
@interface McWindow : NSWindow
@end
@interface McDelegate : NSObject
@end

static NSAutoreleasePool* g_pool = nil;
static NSWindow* g_window = nil;      /* the normal window */
static NSWindow* g_fullWindow = nil;  /* borderless window used in fullscreen */
static McView* g_view = nil;
static McDelegate* g_delegate = nil;
static int g_captured = 0;            /* the game wants mouse look */
static int g_cursorHidden = 0;
static int g_focused = 1;
static unsigned int g_lastModifiers = 0;
static int g_leftIsRight = 0;         /* Ctrl+click in progress */

static NSWindow* currentWindow(void) { return g_fullWindow ? g_fullWindow : g_window; }

static void warpToCenter(void)
{
	NSWindow* w = currentWindow();
	NSRect f = [w frame];
	NSRect v = [g_view bounds];
	float screenH = [[[NSScreen screens] objectAtIndex:0] frame].size.height;
	CGPoint p;
	p.x = f.origin.x + v.size.width / 2;
	p.y = screenH - (f.origin.y + v.size.height / 2); /* CoreGraphics counts from the top */
	CGWarpMouseCursorPosition(p);
}

static void applyCapture(void)
{
	int want = g_captured && g_focused;
	if (want == g_cursorHidden) return;
	g_cursorHidden = want;
	if (want) {
		warpToCenter();
		CGAssociateMouseAndMouseCursorPosition(false);
		CGDisplayHideCursor(kCGDirectMainDisplay);
	} else {
		CGAssociateMouseAndMouseCursorPosition(true);
		CGDisplayShowCursor(kCGDirectMainDisplay);
	}
}

/* position of the event in the view, y counted from the top (like Windows) */
static void eventPos(NSEvent* e, int* x, int* y)
{
	NSRect b = [g_view bounds];
	if (g_cursorHidden) {
		*x = (int)(b.size.width / 2);
		*y = (int)(b.size.height / 2);
	} else {
		NSPoint p = [g_view convertPoint:[e locationInWindow] fromView:nil];
		*x = (int)p.x;
		*y = (int)(b.size.height - p.y);
	}
}

static void handleModifiers(unsigned int flags)
{
	/* Shift, Control and Option arrive as flag changes, not as key presses */
	static const unsigned int masks[3] = { NSShiftKeyMask, NSControlKeyMask, NSAlternateKeyMask };
	static const int codes[3] = { 56, 59, 58 };
	int i;
	for (i = 0; i < 3; ++i) {
		if ((flags & masks[i]) != (g_lastModifiers & masks[i]))
			mcMacKey(codes[i], (flags & masks[i]) ? 1 : 0);
	}
	g_lastModifiers = flags;
}

@interface McDelegate (Threads)
- (void)noop:(id)arg;
@end
@implementation McDelegate (Threads)
- (void)noop:(id)arg { }
@end

@implementation McView
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)isOpaque { return YES; }
- (void)drawRect:(NSRect)r { }
- (void)reshape
{
	NSRect b = [self bounds];
	[super reshape];
	[[self openGLContext] update];
	mcMacResize((int)b.size.width, (int)b.size.height);
}
@end

@implementation McWindow
- (BOOL)canBecomeKeyWindow { return YES; }  /* needed for the borderless fullscreen window */
- (BOOL)canBecomeMainWindow { return YES; }
@end

@implementation McDelegate
- (BOOL)windowShouldClose:(id)sender { mcMacQuit(); return NO; }
- (void)windowDidBecomeKey:(NSNotification*)n { g_focused = 1; mcMacFocus(1); applyCapture(); }
- (void)windowDidResignKey:(NSNotification*)n { g_focused = 0; g_lastModifiers = 0; mcMacFocus(0); applyCapture(); }
/* Quit from the Dock: let the main loop save the world first */
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication*)app { mcMacQuit(); return NSTerminateCancel; }
@end

void macInit(void)
{
	g_pool = [[NSAutoreleasePool alloc] init];
	[NSApplication sharedApplication];
	g_delegate = [[McDelegate alloc] init];
	[NSApp setDelegate:g_delegate];
	/* tells Cocoa that there is more than one thread (the game uses POSIX threads) */
	[NSThread detachNewThreadSelector:@selector(noop:) toTarget:g_delegate withObject:nil];
	[NSApp finishLaunching];
}

int macCreateWindow(int width, int height)
{
	NSOpenGLPixelFormatAttribute attrs[] = {
		NSOpenGLPFADoubleBuffer,
		NSOpenGLPFAColorSize, 24,
		NSOpenGLPFAAlphaSize, 8,
		NSOpenGLPFADepthSize, 24,
		0
	};
	NSOpenGLPixelFormat* format = [[[NSOpenGLPixelFormat alloc] initWithAttributes:attrs] autorelease];
	NSRect r = NSMakeRect(0, 0, width, height);
	if (!format) return 0;

	g_window = [[McWindow alloc] initWithContentRect:r
		styleMask:(NSTitledWindowMask | NSClosableWindowMask | NSMiniaturizableWindowMask | NSResizableWindowMask)
		backing:NSBackingStoreBuffered defer:NO];
	g_view = [[McView alloc] initWithFrame:r pixelFormat:format];
	if (!g_window || !g_view) return 0;

	[g_window setTitle:@"Minecraft"];
	[g_window setContentView:g_view];
	[g_window setDelegate:(id)g_delegate];
	[g_window setAcceptsMouseMovedEvents:YES];
	[g_window setReleasedWhenClosed:NO];
	[g_window center];
	[g_window makeKeyAndOrderFront:nil];
	[g_window makeFirstResponder:g_view];
	[NSApp activateIgnoringOtherApps:YES];
	[[g_view openGLContext] makeCurrentContext];
	return 1;
}

static void handleMouseMove(NSEvent* e)
{
	int x, y;
	eventPos(e, &x, &y);
	if (g_cursorHidden) {
		int dx = (int)[e deltaX], dy = (int)[e deltaY];
		if (dx || dy) mcMacMouseMove(x, y, dx, dy);
	} else {
		mcMacMouseMove(x, y, 0, 0);
	}
}

/* returns 1 if the event was used up by the game */
static int handleEvent(NSEvent* e)
{
	NSEventType type = [e type];
	int x, y;
	/* clicks on the title bar belong to the system */
	int inView = 0;
	if ([e window] == currentWindow()) {
		NSPoint p = [g_view convertPoint:[e locationInWindow] fromView:nil];
		inView = g_cursorHidden || NSPointInRect(p, [g_view bounds]);
	}

	switch (type) {
	case NSKeyDown: {
		NSString* s = [e characters];
		unsigned int i;
		if ([e modifierFlags] & NSCommandKeyMask) {
			NSString* k = [e charactersIgnoringModifiers];
			if ([k isEqualToString:@"q"]) mcMacQuit();
			else if ([k isEqualToString:@"f"]) mcMacToggleFullscreen();
			return 1;
		}
		if (![e isARepeat] || [e keyCode] == 51) mcMacKey([e keyCode], 1);
		for (i = 0; i < [s length]; ++i) mcMacText([s characterAtIndex:i]);
		return 1;
	}
	case NSKeyUp:
		mcMacKey([e keyCode], 0);
		return 1;
	case NSFlagsChanged:
		handleModifiers([e modifierFlags]);
		return 0;
	case NSLeftMouseDown:
		if (!inView) return 0;
		eventPos(e, &x, &y);
		g_leftIsRight = ([e modifierFlags] & NSControlKeyMask) && !g_cursorHidden; /* one button mice */
		mcMacMouseButton(g_leftIsRight ? 2 : 1, 1, x, y);
		return 0;
	case NSLeftMouseUp:
		eventPos(e, &x, &y);
		mcMacMouseButton(g_leftIsRight ? 2 : 1, 0, x, y);
		g_leftIsRight = 0;
		return 0;
	case NSRightMouseDown:
		if (!inView) return 0;
		eventPos(e, &x, &y);
		mcMacMouseButton(2, 1, x, y);
		return 1;
	case NSRightMouseUp:
		eventPos(e, &x, &y);
		mcMacMouseButton(2, 0, x, y);
		return 1;
	case NSOtherMouseDown:
		eventPos(e, &x, &y);
		mcMacMouseButton(3, 1, x, y);
		return 1;
	case NSMouseMoved:
	case NSLeftMouseDragged:
	case NSRightMouseDragged:
		if ([e window] == currentWindow()) handleMouseMove(e);
		return 0;
	case NSScrollWheel: {
		float d = [e deltaY];
		if (d != 0) mcMacWheel(d > 0 ? 1 : -1);
		return 1;
	}
	default:
		return 0;
	}
}

void macPumpEvents(void)
{
	NSEvent* e;
	[g_pool release];
	g_pool = [[NSAutoreleasePool alloc] init];
	while ((e = [NSApp nextEventMatchingMask:NSAnyEventMask untilDate:[NSDate distantPast]
			inMode:NSDefaultRunLoopMode dequeue:YES]) != nil) {
		if (!handleEvent(e))
			[NSApp sendEvent:e];
	}
}

void macSwapBuffers(void) { [[g_view openGLContext] flushBuffer]; }

void macSetVsync(int on)
{
	long value = on ? 1 : 0; /* GLint is 32 bit on i386, the same as long */
	[[g_view openGLContext] setValues:(void*)&value forParameter:NSOpenGLCPSwapInterval];
}

void macSetCursorCaptured(int captured)
{
	g_captured = captured;
	applyCapture();
}

void macSetFullscreen(int fullscreen)
{
	NSRect r;
	if (!g_view || (fullscreen != 0) == (g_fullWindow != nil)) return;
	[g_view retain];
	if (fullscreen) {
		NSScreen* screen = [g_window screen];
		if (!screen) screen = [NSScreen mainScreen];
		r = [screen frame];
		g_fullWindow = [[McWindow alloc] initWithContentRect:r styleMask:NSBorderlessWindowMask
			backing:NSBackingStoreBuffered defer:NO];
		[g_fullWindow setLevel:NSMainMenuWindowLevel + 1];
		[g_fullWindow setAcceptsMouseMovedEvents:YES];
		[g_fullWindow setReleasedWhenClosed:NO];
		[g_window setContentView:[[[NSView alloc] initWithFrame:NSZeroRect] autorelease]];
		[g_window orderOut:nil];
		[g_fullWindow setContentView:g_view];
		[g_fullWindow setDelegate:(id)g_delegate];
		[g_fullWindow makeKeyAndOrderFront:nil];
	} else {
		NSWindow* old = g_fullWindow;
		[old setDelegate:nil];
		[old setContentView:[[[NSView alloc] initWithFrame:NSZeroRect] autorelease]];
		g_fullWindow = nil;
		[old orderOut:nil];
		[old release];
		[g_window setContentView:g_view];
		[g_window makeKeyAndOrderFront:nil];
	}
	[currentWindow() makeFirstResponder:g_view];
	[[g_view openGLContext] setView:g_view];
	[[g_view openGLContext] update];
	r = [g_view bounds];
	mcMacResize((int)r.size.width, (int)r.size.height);
	if (g_cursorHidden) warpToCenter();
	[g_view release];
}

void macGetViewSize(int* width, int* height)
{
	NSRect b = [g_view bounds];
	*width = (int)b.size.width;
	*height = (int)b.size.height;
}

void macShutdown(void)
{
	macSetCursorCaptured(0);
	macSetFullscreen(0);
	[g_window orderOut:nil];
}

void macResourcePath(char* out, int cap)
{
	NSString* p = [[NSBundle mainBundle] resourcePath];
	if (![p getCString:out maxLength:cap encoding:NSUTF8StringEncoding] && cap > 0) out[0] = 0;
}

void macSupportPath(char* out, int cap)
{
	NSArray* dirs = NSSearchPathForDirectoriesInDomains(NSLibraryDirectory, NSUserDomainMask, YES);
	NSString* p = [dirs count] ? [dirs objectAtIndex:0] : NSHomeDirectory();
	NSFileManager* fm = [NSFileManager defaultManager];
	p = [p stringByAppendingPathComponent:@"Application Support"];
	[fm createDirectoryAtPath:p attributes:nil];
	p = [p stringByAppendingPathComponent:@"MinecraftPE"];
	[fm createDirectoryAtPath:p attributes:nil];
	if (![p getCString:out maxLength:cap encoding:NSUTF8StringEncoding] && cap > 0) out[0] = 0;
}

void macAlert(const char* message)
{
	NSRunAlertPanel(@"Minecraft", @"%@", @"OK", nil, nil, [NSString stringWithUTF8String:message]);
}
