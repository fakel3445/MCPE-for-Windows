#ifndef NET_MINECRAFT_CLIENT_PARTICLE__SplashParticle_H__
#define NET_MINECRAFT_CLIENT_PARTICLE__SplashParticle_H__

//package net.minecraft.client.particle;

#include "../../util/Mth.h"
#include "../../world/level/Level.h"
#include "../../world/level/material/Material.h"
#include "Particle.h"

// A drop of water that jumps out of the surface (used when a fish bites).
// particles.png: row 1, cells 3.. hold the drop pictures.
class SplashParticle: public Particle
{
	typedef Particle super;

public:
	SplashParticle(Level* level, float x, float y, float z, float xa, float ya, float za)
	:	super(level, x, y, z, 0, 0, 0)
	{
		xd *= 0.3f;
		yd = (float) Mth::random() * 0.2f + 0.1f;
		zd *= 0.3f;

		rCol = 1.0f;
		gCol = 1.0f;
		bCol = 1.0f;

		tex = 16 + 4;
		setSize(0.01f, 0.01f);
		gravity = 0.04f;
		lifetime = (int) (8.0f / ((float) Mth::random() * 0.8f + 0.2f));

		if (ya == 0 && (xa != 0 || za != 0)) {
			xd = xa;
			yd = ya + 0.1f;
			zd = za;
		}
	}

	void tick() {
		xo = x;
		yo = y;
		zo = z;

		yd -= gravity;
		move(xd, yd, zd);
		xd *= 0.98f;
		yd *= 0.98f;
		zd *= 0.98f;

		if (lifetime-- <= 0) remove();

		if (onGround) {
			if (Mth::random() < 0.5f) remove();
			xd *= 0.7f;
			zd *= 0.7f;
		}

		const Material* m = level->getMaterial(Mth::floor(x), Mth::floor(y), Mth::floor(z));
		if (m->isSolid()) {
			remove();
		} else if (m->isLiquid() && y < Mth::floor(y) + 0.88f) {
			remove();
		}
	}
};

#endif /*NET_MINECRAFT_CLIENT_PARTICLE__SplashParticle_H__*/
