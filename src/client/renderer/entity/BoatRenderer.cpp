#include "BoatRenderer.h"
#include "../Tesselator.h"
#include "../gles.h"
#include "../../../world/entity/item/Boat.h"
#include "../../../world/level/tile/Tile.h"
#include "../../../util/Mth.h"

BoatRenderer::BoatRenderer() {
	shadowRadius = 0.5f;
}

static const float SHADE[6] = { 0.5f, 1.0f, 0.8f, 0.8f, 0.6f, 0.6f };

void BoatRenderer::box(float x0, float y0, float z0, float x1, float y1, float z1, int tex, float br) {
	Tesselator& t = Tesselator::instance;
	const float tu = ((tex & 15) * 16) / 256.0f;
	const float tv = ((tex >> 4) * 16) / 256.0f;
	const float cell = 15.99f / 256.0f; // one whole tile

	t.begin();
	for (int f = 0; f < 6; ++f) {
		// size of the face in blocks: a goes along u, b along v. Anything bigger than a tile is stretched.
		float a, b;
		if (f < 2)       { a = x1 - x0; b = z1 - z0; }
		else if (f < 4)  { a = x1 - x0; b = y1 - y0; }
		else             { a = z1 - z0; b = y1 - y0; }
		if (a > 1) a = 1;
		if (b > 1) b = 1;
		const float u0 = tu, u1 = tu + a * cell;
		const float v0 = tv, v1 = tv + b * cell;
		const float s = SHADE[f] * br;
		t.color(s, s, s);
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
	t.draw();
}

void BoatRenderer::render(Entity* e, float x, float y, float z, float rot, float a) {
	Boat* b = (Boat*) e;
	float br = b->getBrightness(a);
	if (br < 0.25f) br = 0.25f;
	if (br > 1.0f) br = 1.0f;

	glPushMatrix2();
	glTranslatef2(x, y, z);
	glRotatef2(-b->yRot, 0, 1, 0);
	if (b->hurtTime > 0) {
		float w = Mth::sin((b->hurtTime - a) * 1.5f) * (b->hurtTime - a) * b->damage * 0.01f;
		glRotatef2(w * 3.0f, 1, 0, 0);
	}

	bindTexture("terrain.png");
	glColor4f2(1, 1, 1, 1);

	const float px = 1 / 16.0f;
	const int tex = Tile::wood->getTexture(1);
	const float yb = -0.3f;               // the hull's bottom (the entity's centre is 0.3 above it)
	const float yf = yb + 2 * px;         // top of the floor
	const float yt = yb + 8 * px;         // upper edge of the walls

	box(-12 * px, yb, -8 * px, 12 * px, yf, 8 * px, tex, br);              // floor 24 x 16
	box(-12 * px, yf, -8 * px, 12 * px, yt, -6 * px, tex, br);             // long walls
	box(-12 * px, yf,  6 * px, 12 * px, yt,  8 * px, tex, br);
	box(-12 * px, yf, -6 * px, -10 * px, yt,  6 * px, tex, br);            // bow and stern
	box( 10 * px, yf, -6 * px,  12 * px, yt,  6 * px, tex, br);
	box( -1 * px, yf, -6 * px,   2 * px, yf + 3 * px, 6 * px, tex, br);    // a bench in the middle

	glPopMatrix2();
}
