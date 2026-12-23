#include "SoundSystemWeb.h"

#ifdef MCPE_WEB

#include "../../client/sound/Sound.h"
#include <emscripten.h>
#include <cmath>

// NOTE: inside EM_JS bodies only block comments may be used (the body is a macro argument)

EM_JS(int, mcpe_audio_start, (), {
	if (Module.mcpeAudio) return Module.mcpeAudio.ok ? 1 : 0;
	var A = Module.mcpeAudio = { ok: false, ctx: null, master: null, buffers: [], active: 0 };
	try {
		var C = window.AudioContext || window.webkitAudioContext;
		A.ctx = new C();
		A.master = A.ctx.createGain();
		A.master.gain.value = 1.0;
		A.master.connect(A.ctx.destination);
		A.ok = true;
	} catch (e) {
		A.ok = false;
	}
	return A.ok ? 1 : 0;
});

/* converts interleaved PCM (16 bit signed or 8 bit unsigned) to an AudioBuffer, returns its id or -1 */
EM_JS(int, mcpe_audio_buffer, (const char* data, int numFrames, int channels, int byteWidth, int rate), {
	var A = Module.mcpeAudio;
	if (!A || !A.ok) return -1;
	try {
		var buf = A.ctx.createBuffer(channels, numFrames, rate);
		var heap = HEAPU8;
		for (var c = 0; c < channels; ++c) {
			var out = buf.getChannelData(c);
			if (byteWidth === 2) {
				var dv = new DataView(heap.buffer, data, numFrames * channels * 2);
				for (var i = 0; i < numFrames; ++i) out[i] = dv.getInt16((i * channels + c) * 2, true) / 32768;
			} else {
				for (var i = 0; i < numFrames; ++i) out[i] = (heap[data + i * channels + c] - 128) / 128;
			}
		}
		A.buffers.push(buf);
		return A.buffers.length - 1;
	} catch (e) {
		return -1;
	}
});

EM_JS(void, mcpe_audio_play, (int id, float volume, float pan, float pitch), {
	var A = Module.mcpeAudio;
	if (!A || !A.ok || id < 0 || A.active > 32) return;
	if (A.ctx.state === 'suspended') A.ctx.resume();
	var src = A.ctx.createBufferSource();
	src.buffer = A.buffers[id];
	src.playbackRate.value = pitch;
	var g = A.ctx.createGain();
	g.gain.value = volume;
	src.connect(g);
	if (A.ctx.createStereoPanner) {
		var p = A.ctx.createStereoPanner();
		p.pan.value = pan;
		g.connect(p);
		p.connect(A.master);
	} else {
		g.connect(A.master);
	}
	A.active++;
	src.onended = function () { A.active--; };
	src.start(0);
});

SoundSystemWeb::SoundSystemWeb() : started(false), ok(false), yaw(0) {}
SoundSystemWeb::~SoundSystemWeb() {}

// the audio context is created on first use (the browser only allows it after a click / key press)
void SoundSystemWeb::start()
{
	if (started) return;
	started = true;
	ok = mcpe_audio_start() != 0;
}

bool SoundSystemWeb::isAvailable() { start(); return ok; }

void SoundSystemWeb::setListenerAngle(float deg) { yaw = deg; }

void SoundSystemWeb::playAt(const SoundDesc& d, float x, float y, float z, float volume, float pitch)
{
	if (!d.isValid() || d.numFrames < 2 || volume <= 0) return;
	if (d.byteWidth != 2 && d.byteWidth != 1) return;
	if (d.channels < 1 || d.channels > 2) return;
	start();
	if (!ok) return;
	if (pitch < 0.25f) pitch = 0.25f; else if (pitch > 4.0f) pitch = 4.0f;

	int id;
	std::map<const char*, int>::iterator it = buffers.find(d.frames);
	if (it == buffers.end()) {
		id = mcpe_audio_buffer(d.frames, d.numFrames, d.channels, d.byteWidth, d.frameRate);
		buffers[d.frames] = id;
	} else id = it->second;
	if (id < 0) return;

	// stereo position from the direction of the sound relative to where the player looks (same maths as SoundSystemWin)
	float pan = 0;
	const float dist = std::sqrt(x * x + z * z);
	if (dist > 0.01f) {
		const float a = yaw * 3.14159265f / 180.0f;
		pan = (x * -std::cos(a) + z * -std::sin(a)) / dist; // +1 = right
		pan *= 0.7f;
	}
	if (volume > 1.0f) volume = 1.0f;
	mcpe_audio_play(id, volume, pan, pitch);
}

#endif /*MCPE_WEB*/
