#ifndef SoundSystemWeb_H__
#define SoundSystemWeb_H__

#include "SoundSystem.h"
#include <map>

// Browser sound output (Web Audio). Every sound is converted to an AudioBuffer once and then
// played through a gain + stereo panner node. Coordinates given to playAt() are relative to the
// listener (SoundEngine translates them), like in the Windows version.
class SoundSystemWeb : public SoundSystem
{
public:
	SoundSystemWeb();
	virtual ~SoundSystemWeb();

	virtual bool isAvailable();
	virtual void setListenerAngle(float deg);
	virtual void playAt(const SoundDesc& desc, float x, float y, float z, float volume, float pitch);

private:
	std::map<const char*, int> buffers; // PCM data (compiled into the build) -> AudioBuffer id in JS, -1 = failed
	bool started;
	bool ok;
	float yaw;
	void start();
};

#endif /*SoundSystemWeb_H__ */
