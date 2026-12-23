#ifndef NET_MINECRAFT_CLIENT_MODEL__MinecartModel_H__
#define NET_MINECRAFT_CLIENT_MODEL__MinecartModel_H__

//package net.minecraft.client.model;

// The minecart box: floor 20 x 16, four walls 8 high, an inner floor. Texture entity/minecart.png (64 x 32),
// laid out like the original game's one.
#include "Model.h"
#include "geom/ModelPart.h"
#include "../../util/Mth.h"

class MinecartModel: public Model
{
public:
    MinecartModel()
    :   floor(0, 10),
        wallW(0, 0),
        wallE(0, 0),
        wallN(0, 0),
        wallS(0, 0),
        inner(44, 10)
    {
        const int w = 20;   // length
        const int h = 8;    // wall height
        const int d = 16;   // width
        const int yy = 4;

        ModelPart* all[6] = { &floor, &wallW, &wallE, &wallN, &wallS, &inner };
        for (int i = 0; i < 6; ++i) {
            all[i]->setModel(this);
            all[i]->setTexSize(64, 32);
        }

        floor.addBox((float)(-w / 2), (float)(-d / 2), -1.0f, w, d, 2, 0.0f);
        floor.setPos(0, (float)yy, 0);

        inner.addBox((float)(-w / 2 + 1), (float)(-d / 2 + 1), -1.0f, w - 2, d - 2, 1, 0.0f);
        inner.setPos(0, (float)yy, 0);

        wallW.addBox((float)(-w / 2 + 2), (float)(-h - 1), -1.0f, w - 4, h, 2, 0.0f);
        wallW.setPos((float)(-w / 2 + 1), (float)yy, 0);
        wallE.addBox((float)(-w / 2 + 2), (float)(-h - 1), -1.0f, w - 4, h, 2, 0.0f);
        wallE.setPos((float)(w / 2 - 1), (float)yy, 0);
        wallN.addBox((float)(-w / 2 + 2), (float)(-h - 1), -1.0f, w - 4, h, 2, 0.0f);
        wallN.setPos(0, (float)yy, (float)(-d / 2 + 1));
        wallS.addBox((float)(-w / 2 + 2), (float)(-h - 1), -1.0f, w - 4, h, 2, 0.0f);
        wallS.setPos(0, (float)yy, (float)(d / 2 - 1));

        floor.xRot = Mth::PI / 2;
        wallW.yRot = Mth::PI * 3 / 2;
        wallE.yRot = Mth::PI / 2;
        wallN.yRot = Mth::PI;
        wallS.yRot = 0;
        inner.xRot = -Mth::PI / 2;
    }

    void render() {
        floor.render(1 / 16.0f);
        wallW.render(1 / 16.0f);
        wallE.render(1 / 16.0f);
        wallN.render(1 / 16.0f);
        wallS.render(1 / 16.0f);
        inner.render(1 / 16.0f);
    }

    ModelPart floor, wallW, wallE, wallN, wallS, inner;
};

#endif /*NET_MINECRAFT_CLIENT_MODEL__MinecartModel_H__*/
