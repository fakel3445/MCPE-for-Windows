#ifndef NET_MINECRAFT_WORLD_LEVEL_MATERIAL__PortalMaterial_H__
#define NET_MINECRAFT_WORLD_LEVEL_MATERIAL__PortalMaterial_H__

//package net.minecraft.world.level.material;
#include "Material.h"

// The inside of a Nether portal: you can walk through it, it lets the light through
// and nothing can be built into it.
class PortalMaterial: public Material
{
public:
	PortalMaterial() {}

	bool isSolid() const {
		return false;
	}

	bool blocksLight() const {
		return false;
	}

	bool blocksMotion() const {
		return false;
	}
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_MATERIAL__PortalMaterial_H__*/
