#ifndef NET_MINECRAFT_CLIENT_RENDERER_ENTITY__BoatRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER_ENTITY__BoatRenderer_H__

#include "EntityRenderer.h"

/**
 * The boat: an open wooden tub (24 x 16 pixels, walls 8 pixels high).
 * There is no boat texture in the resources, so it is built from boxes with the planks tile of terrain.png.
 */
class BoatRenderer: public EntityRenderer
{
	typedef EntityRenderer super;
public:
	BoatRenderer();

	void render(Entity* e, float x, float y, float z, float rot, float a);
private:
	// box from (x0,y0,z0) to (x1,y1,z1) in blocks, textured with the terrain tile `tex`
	void box(float x0, float y0, float z0, float x1, float y1, float z1, int tex, float br);
};

#endif
