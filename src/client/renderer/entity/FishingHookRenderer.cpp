#include "FishingHookRenderer.h"
#include "EntityRenderDispatcher.h"
#include "../Tesselator.h"
#include "../gles.h"
#include "../../Options.h"
#include "../../../util/Mth.h"
#include "../../../world/entity/Mob.h"
#include "../../../world/entity/player/Player.h"
#include "../../../world/entity/projectile/FishingHook.h"
#include "../../../world/level/Level.h"

void FishingHookRenderer::render(Entity* e, float x, float y, float z, float rot, float a)
{
	FishingHook* hook = (FishingHook*) e;

	// --- the bobber: the picture from particles.png (cell 1,2) turned towards the camera
	glPushMatrix2();
	glTranslatef2(x, y, z);
	glScalef2(0.5f, 0.5f, 0.5f);
	bindTexture("particles.png");

	Tesselator& t = Tesselator::instance;
	const int xi = 1, yi = 2;
	float u0 = (xi * 8 + 0) / 128.0f;
	float u1 = (xi * 8 + 8) / 128.0f;
	float v0 = (yi * 8 + 0) / 128.0f;
	float v1 = (yi * 8 + 8) / 128.0f;
	const float r = 1.0f;
	const float xo = 0.5f;
	const float yo = 0.5f;

	glRotatef2(180 - entityRenderDispatcher->playerRotY, 0, 1, 0);
	glRotatef2(-entityRenderDispatcher->playerRotX, 1, 0, 0);
	t.begin();
	t.vertexUV(0 - xo, 0 - yo, 0, u0, v1);
	t.vertexUV(r - xo, 0 - yo, 0, u1, v1);
	t.vertexUV(r - xo, 1 - yo, 0, u1, v0);
	t.vertexUV(0 - xo, 1 - yo, 0, u0, v0);
	t.draw();
	glPopMatrix2();

	// --- the line from the rod to the bobber
	Player* owner = hook->getOwner();
	if (owner == NULL) return;

	const float PI = Mth::PI;
	float swing = owner->getAttackAnim(a);
	float swing2 = Mth::sin(Mth::sqrt(swing) * PI);

	// where the tip of the rod is (first person): a point in front of the right hand, in view space
	float vx = -0.5f, vy = 0.03f, vz = 0.8f;
	{
		float ang = -(owner->xRotO + (owner->xRot - owner->xRotO) * a) * PI / 180;
		float c = Mth::cos(ang), s = Mth::sin(ang);
		float ny = vy * c + vz * s, nz = vz * c - vy * s;
		vy = ny; vz = nz;

		ang = -(owner->yRotO + (owner->yRot - owner->yRotO) * a) * PI / 180;
		c = Mth::cos(ang); s = Mth::sin(ang);
		float nx = vx * c + vz * s; nz = vz * c - vx * s;
		vx = nx; vz = nz;

		ang = swing2 * 0.5f;
		c = Mth::cos(ang); s = Mth::sin(ang);
		nx = vx * c + vz * s; nz = vz * c - vx * s;
		vx = nx; vz = nz;

		ang = -swing2 * 0.7f;
		c = Mth::cos(ang); s = Mth::sin(ang);
		ny = vy * c + vz * s; nz = vz * c - vy * s;
		vy = ny; vz = nz;
	}

	float ox = owner->xOld + (owner->x - owner->xOld) * a;
	float oy = owner->yOld + (owner->y - owner->yOld) * a;
	float oz = owner->zOld + (owner->z - owner->zOld) * a;

	float xp = ox + vx;
	float yp = oy + vy;
	float zp = oz + vz;

	const bool firstPerson = (owner == entityRenderDispatcher->cameraEntity) &&
		!(entityRenderDispatcher->options && entityRenderDispatcher->options->thirdPersonView);
	if (!firstPerson) {
		float rr = (owner->yBodyRotO + (owner->yBodyRot - owner->yBodyRotO) * a) * PI / 180;
		float ss = Mth::sin(rr);
		float cc = Mth::cos(rr);
		xp = ox - cc * 0.35f - ss * 0.85f;
		yp = oy - 0.45f;
		zp = oz - ss * 0.35f + cc * 0.85f;
	}

	float xh = hook->xOld + (hook->x - hook->xOld) * a;
	float yh = hook->yOld + (hook->y - hook->yOld) * a + 0.25f;
	float zh = hook->zOld + (hook->z - hook->zOld) * a;

	float xa = xp - xh;
	float ya = yp - yh;
	float za = zp - zh;

	glDisable2(GL_TEXTURE_2D);
	t.begin(GL_LINE_STRIP);
	t.color(0, 0, 0, 255);
	const int steps = 16;
	for (int i = 0; i <= steps; i++) {
		float aa = i / (float) steps;
		t.vertex(x + xa * aa, y + ya * (aa * aa + aa) * 0.5f + 0.25f, z + za * aa);
	}
	t.draw();
	glEnable2(GL_TEXTURE_2D);
}
