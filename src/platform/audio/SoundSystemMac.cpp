#include "SoundSystemMac.h"

#ifdef MCPE_MAC

#include "../../client/sound/Sound.h"
#include "../mac/MacHost.h"
#include <pthread.h>
#include <cmath>
#include <string.h>

namespace {

const int OUT_RATE   = 44100;
const int BUF_FRAMES = 1024;
const int MAX_VOICES = 32;

struct Voice {
	bool active;
	const char* data;      // PCM of the sound (stays valid: it is compiled into the program)
	int numFrames, channels, byteWidth;
	double pos, step;      // position in source frames, source frames per output frame
	float gl, gr;          // left / right gain
};

} // namespace

struct SoundSystemMac::Impl {
	pthread_mutex_t cs;
	bool ok;
	Voice voices[MAX_VOICES];

	Impl() : ok(false) {
		pthread_mutex_init(&cs, NULL);
		memset(voices, 0, sizeof(voices));
	}

	// fills one buffer with the mix of all active voices
	void mix(short* out, int frames) {   // frames <= BUF_FRAMES
		int acc[BUF_FRAMES * 2];
		memset(acc, 0, sizeof(acc));
		pthread_mutex_lock(&cs);
		for (int v = 0; v < MAX_VOICES; ++v) {
			Voice& s = voices[v];
			if (!s.active) continue;
			const int ch = s.channels, bw = s.byteWidth;
			for (int i = 0; i < frames; ++i) {
				int p = (int)s.pos;
				if (p >= s.numFrames - 1) { s.active = false; break; }
				float f = (float)(s.pos - p);
				float l, r;
				const char* a = s.data + (size_t)p * ch * bw;
				const char* b = a + ch * bw;
				if (bw == 2) {
					const short* sa = (const short*)a; const short* sb = (const short*)b;
					l = sa[0] + (sb[0] - sa[0]) * f;
					r = ch > 1 ? sa[1] + (sb[1] - sa[1]) * f : l;
				} else { // 8 bit unsigned
					const unsigned char* ua = (const unsigned char*)a; const unsigned char* ub = (const unsigned char*)b;
					l = ((ua[0] - 128) + ((int)ub[0] - (int)ua[0]) * f) * 256.0f;
					r = ch > 1 ? ((ua[1] - 128) + ((int)ub[1] - (int)ua[1]) * f) * 256.0f : l;
				}
				acc[i * 2]     += (int)(l * s.gl);
				acc[i * 2 + 1] += (int)(r * s.gr);
				s.pos += s.step;
			}
		}
		pthread_mutex_unlock(&cs);
		for (int i = 0; i < frames * 2; ++i) {
			int x = acc[i];
			out[i] = (short)(x > 32767 ? 32767 : (x < -32768 ? -32768 : x));
		}
	}

	// CoreAudio thread
	static void render(void* user, short* out, int frames) {
		while (frames > 0) {
			const int n = frames > BUF_FRAMES ? BUF_FRAMES : frames;
			((Impl*)user)->mix(out, n);
			out += n * 2;
			frames -= n;
		}
	}
};

SoundSystemMac::SoundSystemMac() : impl(NULL), yaw(0) {}

SoundSystemMac::~SoundSystemMac()
{
	if (!impl) return;
	macAudioStop();
	pthread_mutex_destroy(&impl->cs);
	delete impl;
}

// opens the device on first use
void SoundSystemMac::start()
{
	if (impl) return;
	impl = new Impl();
	impl->ok = macAudioStart(Impl::render, impl) != 0;
}

bool SoundSystemMac::isAvailable() { start(); return impl && impl->ok; }

void SoundSystemMac::setListenerAngle(float deg) { yaw = deg; }

void SoundSystemMac::playAt(const SoundDesc& d, float x, float y, float z, float volume, float pitch)
{
	if (!d.isValid() || d.numFrames < 2 || volume <= 0) return;
	if (d.byteWidth != 2 && d.byteWidth != 1) return;
	if (d.channels < 1 || d.channels > 2) return;
	start();
	if (!impl || !impl->ok) return;
	if (pitch < 0.25f) pitch = 0.25f; else if (pitch > 4.0f) pitch = 4.0f;

	// stereo position from the direction of the sound relative to where the player looks
	float pan = 0;
	const float dist = std::sqrt(x * x + z * z);
	if (dist > 0.01f) {
		const float a = yaw * 3.14159265f / 180.0f;
		pan = (x * -std::cos(a) + z * -std::sin(a)) / dist;   // +1 = right
		pan *= 0.7f;
	}
	const float ang = (pan + 1.0f) * 0.78539816f;             // 0..pi/2
	const float gl = volume * std::cos(ang) * 1.4142f, gr = volume * std::sin(ang) * 1.4142f;

	pthread_mutex_lock(&impl->cs);
	int slot = -1; double best = -1;
	for (int i = 0; i < MAX_VOICES; ++i) {
		if (!impl->voices[i].active) { slot = i; break; }
		double done = impl->voices[i].pos / impl->voices[i].numFrames;   // steal the one that is closest to its end
		if (done > best) { best = done; slot = i; }
	}
	Voice& v = impl->voices[slot];
	v.data = d.frames; v.numFrames = d.numFrames; v.channels = d.channels; v.byteWidth = d.byteWidth;
	v.pos = 0; v.step = (double)d.frameRate * pitch / OUT_RATE;
	v.gl = gl; v.gr = gr;
	v.active = true;
	pthread_mutex_unlock(&impl->cs);
}

#endif /*MCPE_MAC*/
