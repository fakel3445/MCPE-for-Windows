/*
 * Sound output through the default output AudioUnit (works from Mac OS X 10.4 on).
 */
#include <AudioUnit/AudioUnit.h>
#include <CoreServices/CoreServices.h>
#include <string.h>
#include "MacHost.h"

static AudioUnit g_unit;
static int g_started = 0;
static MacAudioCallback g_callback = 0;
static void* g_user = 0;

static OSStatus render(void* ref, AudioUnitRenderActionFlags* flags, const AudioTimeStamp* time,
		UInt32 bus, UInt32 frames, AudioBufferList* data)
{
	(void)ref; (void)flags; (void)time; (void)bus;
	g_callback(g_user, (short*)data->mBuffers[0].mData, (int)frames);
	return noErr;
}

int macAudioStart(MacAudioCallback callback, void* user)
{
	ComponentDescription desc;
	Component comp;
	AURenderCallbackStruct cb;
	AudioStreamBasicDescription fmt;

	if (g_started) return 1;
	g_callback = callback;
	g_user = user;

	memset(&desc, 0, sizeof(desc));
	desc.componentType = kAudioUnitType_Output;
	desc.componentSubType = kAudioUnitSubType_DefaultOutput;
	desc.componentManufacturer = kAudioUnitManufacturer_Apple;
	comp = FindNextComponent(NULL, &desc);
	if (!comp || OpenAComponent(comp, &g_unit) != noErr) return 0;

	memset(&fmt, 0, sizeof(fmt));
	fmt.mSampleRate = 44100.0;
	fmt.mFormatID = kAudioFormatLinearPCM;
	fmt.mFormatFlags = kLinearPCMFormatFlagIsSignedInteger | kLinearPCMFormatFlagIsPacked; /* native little endian */
	fmt.mFramesPerPacket = 1;
	fmt.mChannelsPerFrame = 2;
	fmt.mBitsPerChannel = 16;
	fmt.mBytesPerFrame = 4;
	fmt.mBytesPerPacket = 4;

	cb.inputProc = render;
	cb.inputProcRefCon = NULL;

	if (AudioUnitSetProperty(g_unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &fmt, sizeof(fmt)) != noErr
			|| AudioUnitSetProperty(g_unit, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &cb, sizeof(cb)) != noErr
			|| AudioUnitInitialize(g_unit) != noErr) {
		CloseComponent(g_unit);
		return 0;
	}
	if (AudioOutputUnitStart(g_unit) != noErr) {
		AudioUnitUninitialize(g_unit);
		CloseComponent(g_unit);
		return 0;
	}
	g_started = 1;
	return 1;
}

void macAudioStop(void)
{
	if (!g_started) return;
	AudioOutputUnitStop(g_unit);
	AudioUnitUninitialize(g_unit);
	CloseComponent(g_unit);
	g_started = 0;
}
