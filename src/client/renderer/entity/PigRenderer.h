#ifndef NET_MINECRAFT_CLIENT_RENDERER_ENTITY__PigRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER_ENTITY__PigRenderer_H__

//package net.minecraft.client.renderer.entity;

#include "MobRenderer.h"
#include "../../model/Model.h"
#include "../../../world/entity/animal/Pig.h"

class PigRenderer: public MobRenderer
{
	typedef MobRenderer super;
public:
    PigRenderer(Model* model, Model* armor, float shadow)
	:	super(model, shadow)
	{
		setArmor(armor);
    }

	~PigRenderer() {
		delete getArmor();
	}

protected:
	// the saddle is drawn as a second, slightly larger pig model on top
	int prepareArmor(Mob* mob, int layer, float a) {
		Pig* pig = (Pig*) mob;
		if (layer == 0 && pig->hasSaddle()) {
			bindTexture("mob/saddle.png");
			return 1;
		}
		return -1;
	}
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_ENTITY__PigRenderer_H__*/
