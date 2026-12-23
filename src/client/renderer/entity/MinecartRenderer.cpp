#include "MinecartRenderer.h"
#include "../Tesselator.h"
#include "../../model/MinecartModel.h"
#include "../../../world/entity/item/Minecart.h"
#include "../../../world/level/tile/Tile.h"
#include "../../../util/Mth.h"

MinecartRenderer::MinecartRenderer() {
	shadowRadius = 0.5f;
}

MinecartRenderer::Uv MinecartRenderer::tileUv(int tex) {
	Uv uv;
	uv.u0 = ((tex & 15) * 16) / 256.0f;
	uv.u1 = ((tex & 15) * 16 + 15.99f) / 256.0f;
	uv.v0 = ((tex >> 4) * 16) / 256.0f;
	uv.v1 = ((tex >> 4) * 16 + 15.99f) / 256.0f;
	return uv;
}

void MinecartRenderer::face(int f, float x0, float y0, float z0, float x1, float y1, float z1, const Uv& uv, float shade) {
	Tesselator& t = Tesselator::instance;
	const float u0 = uv.u0, v0 = uv.v0, u1 = uv.u1, v1 = uv.v1;
	t.color(shade, shade, shade);
	switch (f) {
	case 0:
		t.vertexUV(x0, y0, z1, u0, v1); t.vertexUV(x0, y0, z0, u0, v0); t.vertexUV(x1, y0, z0, u1, v0); t.vertexUV(x1, y0, z1, u1, v1);
		break;
	case 1:
		t.vertexUV(x1, y1, z1, u1, v1); t.vertexUV(x1, y1, z0, u1, v0); t.vertexUV(x0, y1, z0, u0, v0); t.vertexUV(x0, y1, z1, u0, v1);
		break;
	case 2:
		t.vertexUV(x0, y1, z0, u1, v0); t.vertexUV(x1, y1, z0, u0, v0); t.vertexUV(x1, y0, z0, u0, v1); t.vertexUV(x0, y0, z0, u1, v1);
		break;
	case 3:
		t.vertexUV(x1, y1, z1, u1, v0); t.vertexUV(x0, y1, z1, u0, v0); t.vertexUV(x0, y0, z1, u0, v1); t.vertexUV(x1, y0, z1, u1, v1);
		break;
	case 4:
		t.vertexUV(x0, y1, z1, u1, v0); t.vertexUV(x0, y1, z0, u0, v0); t.vertexUV(x0, y0, z0, u0, v1); t.vertexUV(x0, y0, z1, u1, v1);
		break;
	case 5:
		t.vertexUV(x1, y1, z0, u1, v0); t.vertexUV(x1, y1, z1, u0, v0); t.vertexUV(x1, y0, z1, u0, v1); t.vertexUV(x1, y0, z0, u1, v1);
		break;
	}
}

static const float SHADE[6] = { 0.5f, 1.0f, 0.8f, 0.8f, 0.6f, 0.6f };

void MinecartRenderer::block(float x0, float y0, float z0, float x1, float y1, float z1, const int tex[6], float br) {
	Tesselator& t = Tesselator::instance;
	t.begin();
	for (int f = 0; f < 6; ++f)
		face(f, x0, y0, z0, x1, y1, z1, tileUv(tex[f]), SHADE[f] * br);
	t.draw();
}

void MinecartRenderer::render(Entity* e, float x, float y, float z, float rot, float a) {
	Minecart* c = (Minecart*) e;
	float br = c->getBrightness(a);
	if (br < 0.25f) br = 0.25f;
	if (br > 1.0f) br = 1.0f;

	glPushMatrix2();
	glTranslatef2(x, y, z);
	glRotatef2(-c->yRot, 0, 1, 0);
	if (c->hurtTime > 0) {
		float w = Mth::sin((c->hurtTime - a) * 1.5f) * (c->hurtTime - a) * c->damage * 0.01f;
		glRotatef2(w * 3.0f, 1, 0, 0);
	}

	// Measures in pixels / 16 like the original: floor 20 x 16 x 2, walls 8 high and 2 thick, 20 x 16 outside.
	// The model is built upside down (y points down), like all models.
	const float px = 1 / 16.0f;
	const float yFloor1 = -3 * px;

	glPushMatrix2();
	glScalef2(-1, -1, 1);
	bindTexture("entity/minecart.png");
	glColor4f2(br, br, br, 1);
	model.render();
	glPopMatrix2();
	glColor4f2(1, 1, 1, 1);

	// chest / furnace carried inside: a little smaller than the inside (12 x 16), standing on the floor
	Tile* inside = NULL;
	int tex[6];
	if (c->type == Minecart::CHEST) {
		inside = Tile::chest;
		for (int f = 0; f < 6; ++f) tex[f] = inside->getTexture(f);
	} else if (c->type == Minecart::FURNACE) {
		inside = Tile::furnace;
		for (int f = 0; f < 6; ++f) tex[f] = inside->getTexture(f);
		if (c->fuel > 0) tex[3] = Tile::furnace_lit->getTexture(3) + 17; // the lit front sits 17 cells after the unlit one
	}
	if (inside != NULL) {
		bindTexture("terrain.png");
		const float h = 5.5f * px;  // half of the width: 11 pixels
		block(-h, yFloor1, -h, h, yFloor1 + 11 * px, h, tex, br);
	}
	glPopMatrix2();
}
