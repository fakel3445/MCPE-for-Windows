#ifndef SoundSystemMac_H__
#define SoundSystemMac_H__

#include "SoundSystem.h"

// Mac sound output: the same small software mixer as on Windows, fed to CoreAudio.
// Coordinates given to playAt() are relative to the listener (SoundEngine translates them).
class SoundSystemMac : public SoundSystem
{
public:
	SoundSystemMac();
	virtual ~SoundSystemMac();

	virtual bool isAvailable();
	virtual void setListenerAngle(float deg);
	virtual void playAt(const SoundDesc& desc, float x, float y, float z, float volume, float pitch);

private:
	struct Impl;
	Impl* impl;
	float yaw;
	void start();
};

#endif /*SoundSystemMac_H__ */
