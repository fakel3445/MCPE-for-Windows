#ifndef NET_MINECRAFT_CLIENT_RENDERER_ENTITY__MinecartRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER_ENTITY__MinecartRenderer_H__

#include "EntityRenderer.h"
#include "../../model/MinecartModel.h"

/**
 * The minecart: an open iron box (20 x 16 pixels, walls 8 pixels high) drawn from entity/minecart.png.
 * Chest and furnace carts carry a block inside, drawn with the block's own terrain textures.
 */
class MinecartRenderer: public EntityRenderer
{
	typedef EntityRenderer super;
public:
	MinecartRenderer();

	void render(Entity* e, float x, float y, float z, float rot, float a);
	void onGraphicsReset() { model.onGraphicsReset(); }
private:
	MinecartModel model;
	struct Uv { float u0, v0, u1, v1; };
	static Uv tileUv(int tex);                          // cell of terrain.png

	// 0 down, 1 up, 2 north (z-), 3 south (z+), 4 west (x-), 5 east (x+)
	void face(int f, float x0, float y0, float z0, float x1, float y1, float z1, const Uv& uv, float shade);
	// block with a terrain texture per face
	void block(float x0, float y0, float z0, float x1, float y1, float z1, const int tex[6], float br);
};

#endif
