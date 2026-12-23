#include "MobSpawnerRenderer.h"
#include "../entity/EntityRenderDispatcher.h"
#include "../gles.h"
#include "../../../platform/time.h"
#include "../../../world/level/Level.h"
#include "../../../world/entity/Mob.h"
#include "../../../world/entity/MobFactory.h"
#include "../../../world/level/tile/entity/MobSpawnerTileEntity.h"

void MobSpawnerRenderer::render(TileEntity* te, float x, float y, float z, float a)
{
	MobSpawnerTileEntity* sp = (MobSpawnerTileEntity*) te;
	Level* level = te->level;
	if (!level) return;
	int kind = level->getData(te->x, te->y, te->z);
	if (kind <= 0) return;

	if (!sp->displayMob || sp->displayKind != kind) {
		delete sp->displayMob;
		sp->displayMob = MobFactory::CreateMob(MobSpawnerTileEntity::mobTypeFor(kind), level);
		sp->displayKind = kind;
	}
	Mob* mob = sp->displayMob;
	if (!mob) return;

	float spin = (float)((getTimeMs() / 20) % 360);
	mob->moveTo(te->x + 0.5f, (float)te->y + 0.1f, te->z + 0.5f, spin, 0);
	mob->yRotO = mob->yRot = spin;
	mob->yBodyRotO = mob->yBodyRot = spin;

	glPushMatrix();
	glTranslatef(x + 0.5f, y + 0.1f, z + 0.5f);
	glScalef(0.42f, 0.42f, 0.42f);
	EntityRenderDispatcher::getInstance()->render(mob, 0, 0, 0, spin, 1);
	glPopMatrix();
	glEnable(GL_RESCALE_NORMAL);
}
