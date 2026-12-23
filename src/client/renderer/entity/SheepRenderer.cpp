#include "SheepRenderer.h"
#include "../../../world/entity/animal/Sheep.h"
#include "../gles.h"

SheepRenderer::SheepRenderer( Model* model, Model* armor, float shadow )
:   super(model, shadow)
{
	setArmor(armor);
}

SheepRenderer::~SheepRenderer() {
	delete getArmor();
}

int SheepRenderer::prepareArmor(Mob* mob, int layer, float a) {
	Sheep* sheep = (Sheep*) mob;

	if (layer == 0 && !sheep->isSheared()) {
		// the fur is the lower half of the sheep's own picture and already has the colour of the dye
		bindTexture(sheep->getTexture());

		float brightness = sheep->getBrightness(a);
		glColor4f2(brightness, brightness, brightness, 1);
		return 1;
	}
	return -1;
}
