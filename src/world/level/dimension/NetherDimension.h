#ifndef NET_MINECRAFT_WORLD_LEVEL_DIMENSION__NetherDimension_H__
#define NET_MINECRAFT_WORLD_LEVEL_DIMENSION__NetherDimension_H__

//package net.minecraft.world.level.dimension;

#include "Dimension.h"
#include "../Level.h"
#include "../levelgen/NetherLevelSource.h"

// The Nether: no sky, a bedrock ceiling, dark red fog, a constant "night" and a warmer light ramp.
class NetherDimension: public Dimension {
public:
	NetherDimension() {
		foggy = true;
		ultraWarm = true;
		hasCeiling = true;
		id = Dimension::NETHER;
	}

	ChunkSource* createRandomLevelSource() {
		return new NetherLevelSource(level, level->getSeed());
	}

	float getTimeOfDay(long time, float a) {
		return 0.5f;
	}

	float* getSunriseColor(float td, float a) {
		return NULL;
	}

	Vec3 getFogColor(float td, float a) {
		return Vec3(0.20f, 0.03f, 0.03f);
	}

	bool isValidSpawn(int x, int z) {
		return true;
	}

	bool mayRespawn() {
		return false;
	}

protected:
	void updateLightRamp() {
		// There is no sky light here, so the ambient light must be enough to see the shapes of the caves.
		const float ambientLight = 0.10f;
		for (int i = 0; i <= 15; i++) {
			float v = (1 - i / (float) 16);
			brightnessRamp[i] = ((1 - v) / (v * 3 + 1)) * (1 - ambientLight) + ambientLight * 2;
		}
	}
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_DIMENSION__NetherDimension_H__*/
