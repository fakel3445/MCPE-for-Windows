#ifndef NET_MINECRAFT_CLIENT_RENDERER_TILEENTITY__MobSpawnerRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER_TILEENTITY__MobSpawnerRenderer_H__

#include "TileEntityRenderer.h"

// draws the little spinning mob inside a configured spawner
class MobSpawnerRenderer: public TileEntityRenderer
{
public:
	void render(TileEntity* te, float x, float y, float z, float a);
};

#endif
