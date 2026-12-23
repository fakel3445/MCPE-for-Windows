#include "AppPlatform_web.h"
#include "util/Mth.h"

#ifdef MCPE_WEB

// defined in main_web.h: size of the WebGL drawing buffer (follows the browser window)
int webBufferWidth();
int webBufferHeight();

int AppPlatform_web::getScreenWidth()  { return webBufferWidth(); }
int AppPlatform_web::getScreenHeight() { return webBufferHeight(); }

float AppPlatform_web::getPixelsPerMillimeter() {
	// assuming 24" @ 1920x1200 (same as the desktop build)
	const int w = 1920;
	const int h = 1200;
	const float pixels = Mth::sqrt(w*w + h*h);
	const float mm	   = 24 * 25.4f;
	return pixels / mm;
}

// keyboard + mouse, like the desktop build
bool AppPlatform_web::supportsTouchscreen()  { return false; }
bool AppPlatform_web::hasBuyButtonWhenInvalidLicense() { return true; }

#endif
