#include "ChestRenderer.h"
#include "TileEntityRenderer.h"
#include "../gles.h"
#include "../../model/ChestModel.h"
#include "../../model/LargeChestModel.h"
#include "../../../world/level/Level.h"
#include "../../../world/level/tile/Tile.h"
#include "../../../world/level/tile/entity/ChestTileEntity.h"
#include "../../../world/level/tile/ChestTile.h"
#include "../../../util/Mth.h"

// Draws a chest as a 3D model with an animated lid. Two chests that stand side by side and look the same
// way (see ChestTile::getPartner) are drawn as one large chest by the north / west half; the other half
// draws nothing.

static float chestOpenness(ChestTileEntity* c, float a) {
	return c->oOpenness + (c->openness - c->oOpenness) * a;
}

void ChestRenderer::render( TileEntity* entity, float x, float y, float z, float a )
{
	ChestTileEntity* chest = (ChestTileEntity*) entity;
	if (!chest->level || chest->clientSideOnly) return;

	Tile* tile = chest->getTile();
	if (tile == NULL || tile->id != Tile::chest->id) return; // the block is gone, the entity is about to be removed

	int data = chest->getData();
	if (data == 0) {
		// old worlds: chests placed before they had a direction
		((ChestTile*)tile)->recalcLockDir(chest->level, chest->x, chest->y, chest->z);
		data = chest->getData();
	}

	chest->checkNeighbors();
	if (chest->n != NULL || chest->w != NULL) return; // the other half draws the whole chest

	const bool large = (chest->e != NULL || chest->s != NULL);
	ChestModel* single = &chestModel;
	LargeChestModel* big = &largeChestModel;
	if (large) bindTexture("item/chest/double_normal.png");
	else       bindTexture("item/chest/normal.png");

	glPushMatrix2();
	glTranslatef2(x, y + 1, z + 1);
	glScalef2(1, -1, -1);

	glTranslatef2(0.5f, 0.5f, 0.5f);
	GLfloat rot = 0;
	if (data == 2) rot = 180;
	if (data == 3) rot = 0;
	if (data == 4) rot = 90;
	if (data == 5) rot = -90;

	if (data == 2 && chest->e != NULL) {
		glTranslatef2(1, 0, 0);
	}
	if (data == 5 && chest->s != NULL) {
		glTranslatef2(0, 0, -1);
	}
	glRotatef2(rot, 0, 1, 0);
	glTranslatef2(-0.5f, -0.5f, -0.5f);

	float open = chestOpenness(chest, a);
	if (chest->e != NULL) open = Mth::Max(open, chestOpenness(chest->e, a));
	if (chest->s != NULL) open = Mth::Max(open, chestOpenness(chest->s, a));

	open = 1 - open;
	open = 1 - open * open * open;

	if (large) {
		big->lid.xRot = -(open * Mth::PI / 2);
		big->render();
	} else {
		single->lid.xRot = -(open * Mth::PI / 2);
		single->render();
	}
	glPopMatrix2();
	glColor4f2(1, 1, 1, 1);
}

void ChestRenderer::onGraphicsReset()
{
	chestModel.onGraphicsReset();
	largeChestModel.onGraphicsReset();
}
