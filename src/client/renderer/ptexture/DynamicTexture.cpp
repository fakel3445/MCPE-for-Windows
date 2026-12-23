#include "DynamicTexture.h"

#include <cstring>
#include <cmath>
#include "../Textures.h"
#include "../../Minecraft.h"
#include "../../../world/level/Level.h"
#include "../../player/LocalPlayer.h"
#include "../../../world/level/tile/Tile.h"
#include "../../../world/level/tile/FireTile.h"
#include "../../../util/Mth.h"

//
// DynamicTexture
//
DynamicTexture::DynamicTexture(int tex_)
:   tex(tex_),
	replicate(1),
	isWater(false)
{
	memset(pixels, 0, 16*16*4);
}

void DynamicTexture::bindTexture(Textures* tex) {
	tex->loadAndBindTexture("terrain.png");
}

//
// WaterTexture
// I was thinking of adding something simple (a simple frame copy from a
// "still water image sequence") every n:th tick for calm water, and shifting
// the rows of a texture for the running water. I might do that, but I got
// impressed over the java code, so I will try that first.. and I suspect they
// wont mix very good.
/*
WaterTexture::WaterTexture()
:   super(Tile::water->tex),
	_tick(0),
	_frame(0)
{
}

void WaterTexture::tick() {
}
*/

WaterTexture::WaterTexture()
:   super(Tile::water->tex),
	_tick(0),
	_frame(0)
{
	isWater = true;
	current = new float[16*16];
	next = new float[16*16];
	heat = new float[16*16];
	heata = new float[16*16];

	for (int i = 0; i < 256; ++i) {
		current[i] = 0;
		next[i] = 0;
		heat[i] = 0;
		heata[i] = 0;
	}
}

WaterTexture::~WaterTexture() {
	delete[] current;
	delete[] next;
	delete[] heat;
	delete[] heata;
}

void WaterTexture::tick()
{
	for (int x = 0; x < 16; x++)
		for (int y = 0; y < 16; y++) {
			float pow = 0;
			for (int xx = x - 1; xx <= x + 1; xx++) {
				int xi = (xx) & 15;
				int yi = (y) & 15;
				pow += current[xi + yi * 16];
			}
			next[x + y * 16] = pow / 3.3f + heat[x + y * 16] * 0.8f;
		}

	for (int x = 0; x < 16; x++)
		for (int y = 0; y < 16; y++) {
			heat[x + y * 16] += heata[x + y * 16] * 0.05f;

			if (heat[x + y * 16] < 0) heat[x + y * 16] = 0;
			heata[x + y * 16] -= 0.1f;
			if (Mth::random() < 0.05f) {
				heata[x + y * 16] = 0.5f;
			}
		}

	float* tmp = next;
	next = current;
	current = tmp;

	for (int i = 0; i < 256; i++) {
		float pow = current[i];
		if (pow > 1) pow = 1;
		if (pow < 0) pow = 0;

		float pp = pow * pow;

		int r = (int) (32 + pp * 32);
		int g = (int) (50 + pp * 64);
		int b = (int) (255);
		int a = (int) (146 + pp * 50);

		//if (anaglyph3d) {
		//	int rr = (r * 30 + g * 59 + b * 11) / 100;
		//	int gg = (r * 30 + g * 70) / (100);
		//	int bb = (r * 30 + b * 70) / (100);

		//	r = rr;
		//	g = gg;
		//	b = bb;
		//}

		pixels[i * 4 + 0] = r;
		pixels[i * 4 + 1] = g;
		pixels[i * 4 + 2] = b;
		pixels[i * 4 + 3] = a;
	}
}

//
// PortalTexture
//
PortalTexture::PortalTexture()
:   super(Tile::portalTile->tex),
	_time(0)
{
	// small private random generator so that the frames look the same on every run
	unsigned int seed = 100;

	for (int i = 0; i < 32; ++i) {
		for (int x = 0; x < 16; ++x) {
			for (int y = 0; y < 16; ++y) {
				float br = 0;
				for (int j = 0; j < 2; ++j) {
					float xo = (float)(j * 8);
					float yo = (float)(j * 8);
					float xd = ((x - xo) / 16.0f) * 2.0f;
					float yd = ((y - yo) / 16.0f) * 2.0f;
					if (xd < -1.0f) xd += 2.0f;
					if (xd >= 1.0f) xd -= 2.0f;
					if (yd < -1.0f) yd += 2.0f;
					if (yd >= 1.0f) yd -= 2.0f;
					float dd = xd * xd + yd * yd;
					float angle = (float)atan2((double)yd, (double)xd) + (i / 32.0f * 3.14159265f * 2.0f - dd * 10.0f + j * 2.0f) * (j * 2 - 1);
					float br2 = (float)sin((double)angle) * 0.5f + 0.5f;
					br2 = br2 / (dd + 0.5f);
					br += br2 * 0.5f;
				}
				seed = seed * 1664525u + 1013904223u;
				br += ((seed >> 8) & 0xffff) / 65536.0f * 0.1f + 0.8f;
				if (br > 1.0f) br = 1.0f;
				if (br < 0.0f) br = 0.0f;

				int r = (int)(br * br * 140.0f + 50.0f);
				int g = (int)(br * br * br * 60.0f + 5.0f);
				int b = (int)(br * 120.0f + 135.0f);
				int a = (int)(br * 100.0f + 135.0f);

				unsigned char* d = &frames[i][(x + y * 16) * 4];
				d[0] = (unsigned char) r;
				d[1] = (unsigned char) g;
				d[2] = (unsigned char) b;
				d[3] = (unsigned char) a;
			}
		}
	}
	memcpy(pixels, frames[0], 16*16*4);
}

void PortalTexture::tick() {
	++_time;
	memcpy(pixels, frames[_time & 31], 16*16*4);
}

//
// FireTexture
//
FireTexture::FireTexture(int layer)
:   super(((Tile*)Tile::fire)->tex + layer * 16)
{
	for (int i = 0; i < 16*20; ++i) {
		current[i] = 0;
		next[i] = 0;
	}
	// start with something already burning, so that the first frames after loading are not empty
	for (int i = 0; i < 24; ++i)
		tick();
}

void FireTexture::tick() {
	for (int x = 0; x < 16; x++) {
		for (int y = 0; y < 20; y++) {
			int count = 18;
			float pow = current[x + ((y + 1) % 20) * 16] * count;
			for (int xx = x - 1; xx <= x + 1; xx++) {
				for (int yy = y; yy <= y + 1; yy++) {
					if (xx >= 0 && yy >= 0 && xx < 16 && yy < 20) {
						pow += current[xx + yy * 16];
					}
					count++;
				}
			}
			next[x + y * 16] = pow / (count * 1.06f);
			if (y >= 19) {
				next[x + y * 16] = Mth::random() * Mth::random() * Mth::random() * 4.0f + Mth::random() * 0.1f + 0.2f;
			}
		}
	}

	for (int i = 0; i < 16*20; ++i) {
		float t = next[i];
		next[i] = current[i];
		current[i] = t;
	}

	for (int i = 0; i < 256; i++) {
		float pow = current[i] * 1.8f;
		if (pow > 1) pow = 1;
		if (pow < 0) pow = 0;

		int r = (int) (pow * 155 + 100);
		int g = (int) (pow * pow * 255);
		float p2 = pow * pow;
		float p4 = p2 * p2;
		int b = (int) (p4 * p4 * p2 * 255);	// pow^10
		int a = 255;
		if (pow < 0.5f) a = 0;

		pixels[i * 4 + 0] = (unsigned char) r;
		pixels[i * 4 + 1] = (unsigned char) g;
		pixels[i * 4 + 2] = (unsigned char) b;
		pixels[i * 4 + 3] = (unsigned char) a;
	}
}

//
// WaterSideTexture
//
WaterSideTexture::WaterSideTexture()
:   super(Tile::water->tex + 1),
	_tick(0),
	_frame(0),
	_tickCount(0)
{
	replicate = 2;
	isWater = true;

	current = new float[16*16];
	next = new float[16*16];
	heat = new float[16*16];
	heata = new float[16*16];

	for (int i = 0; i < 256; ++i) {
		current[i] = 0;
		next[i] = 0;
		heat[i] = 0;
		heata[i] = 0;
	}
}

WaterSideTexture::~WaterSideTexture() {
	delete[] current;
	delete[] next;
	delete[] heat;
	delete[] heata;
}

void WaterSideTexture::tick() {
	++_tickCount;
	for (int x = 0; x < 16; x++)
		for (int y = 0; y < 16; y++) {
			float pow = 0;
			for (int xx = y - 2; xx <= y; xx++) {
				int xi = (x) & 15;
				int yi = (xx) & 15;
				pow += current[xi + yi * 16];
			}
			next[x + y * 16] = pow / 3.2f + heat[x + y * 16] * 0.8f;
		}

	for (int x = 0; x < 16; x++)
		for (int y = 0; y < 16; y++) {
			heat[x + y * 16] += heata[x + y * 16] * 0.05f;

			if (heat[x + y * 16] < 0) heat[x + y * 16] = 0;
			heata[x + y * 16] -= 0.3f;
			if (Mth::random() < 0.2) {
				heata[x + y * 16] = 0.5f;
			}
		}
	float* tmp = next;
	next = current;
	current = tmp;

	for (int i = 0; i < 256; i++) {
		float pow = current[(i - _tickCount * 16) & 255];
		if (pow > 1) pow = 1;
		if (pow < 0) pow = 0;

		float pp = pow * pow;

		int r = (int) (32 + pp * 32);
		int g = (int) (50 + pp * 64);
		int b = (int) (255);
		int a = (int) (146 + pp * 50);

		//if (anaglyph3d) {
		//	int rr = (r * 30 + g * 59 + b * 11) / 100;
		//	int gg = (r * 30 + g * 70) / (100);
		//	int bb = (r * 30 + b * 70) / (100);

		//	r = rr;
		//	g = gg;
		//	b = bb;
		//}

		pixels[i * 4 + 0] = r;
		pixels[i * 4 + 1] = g;
		pixels[i * 4 + 2] = b;
		pixels[i * 4 + 3] = a;
	}
}


//
// ItemAnimTexture
//
ItemAnimTexture::ItemAnimTexture(int cell, Minecraft* mc_, Textures* textures_, const char* sourceName_)
:   super(cell),
    mc(mc_),
    textures(textures_),
    frames(NULL),
    triedLoading(false),
    sourceName(sourceName_)
{
}

void ItemAnimTexture::bindTexture(Textures* tex) {
	tex->loadAndBindTexture("gui/items.png");
}

bool ItemAnimTexture::loadFrames() {
	if (frames) return true;
	if (triedLoading) return false;
	triedLoading = true;
	TextureId id = textures->loadTexture(sourceName);
	if (!Textures::isTextureIdValid(id)) return false;
	const TextureData* td = textures->getTemporaryTextureData(id);
	if (!td || !td->data || td->format != TEXF_UNCOMPRESSED_8888 || !td->transparent || td->w < 16 || td->h < 16) return false;
	frames = td;
	return true;
}

//
// CompassTexture
//
CompassTexture::CompassTexture(Minecraft* mc_, Textures* textures_)
:   ItemAnimTexture(3 * 16 + 6, mc_, textures_, "compass.png"), // cell (6, 3) of items.png
    rot(0),
    rota(0)
{
}

void CompassTexture::tick() {
	if (!loadFrames()) return;
	const int numFrames = frames->h / 16;

	// the needle points to the spawn point, seen from where the player looks (clockwise from straight ahead)
	if (mc && mc->level && mc->player) {
		Pos spawn = mc->level->getSharedSpawnPos();
		const double dx = spawn.x + 0.5 - mc->player->x;
		const double dz = spawn.z + 0.5 - mc->player->z;
		const double yaw = mc->player->yRot * Mth::PI / 180.0;
		const double fwd =  -dx * sin(yaw) + dz * cos(yaw);
		const double right = -(dx * cos(yaw) + dz * sin(yaw));
		double target = atan2(right, fwd);

		double diff = target - rot;
		while (diff < -Mth::PI) diff += 2 * Mth::PI;
		while (diff >= Mth::PI) diff -= 2 * Mth::PI;
		if (diff < -1) diff = -1;
		if (diff > 1) diff = 1;
		rota += diff * 0.1;
		rota *= 0.8;
		rot += rota;
	} else {
		rot += 0.05;
	}

	double turns = rot / (2 * Mth::PI);
	turns -= floor(turns); // 0 .. 1
	int frame = (int) (turns * numFrames + 0.5);
	frame %= numFrames;

	for (int y = 0; y < 16; ++y)
		memcpy(pixels + y * 16 * 4, frames->data + ((frame * 16 + y) * frames->w) * 4, 16 * 4);
}

//
// WatchTexture
//
WatchTexture::WatchTexture(Minecraft* mc_, Textures* textures_)
:   ItemAnimTexture(4 * 16 + 6, mc_, textures_, "watch-atlas.png") // cell (6, 4) of items.png
{
}

void WatchTexture::tick() {
	if (!loadFrames()) return;
	const int cols = frames->w / 16;
	const int rows = frames->h / 16;
	const int numFrames = cols * rows;

	int frame = 0;
	if (mc && mc->level) {
		double td = mc->level->getTimeOfDay(1.0f);
		td -= floor(td); // 0 = noon, 0.5 = midnight
		frame = (int) (td * numFrames) % numFrames;
	}
	const int col = frame / rows;
	const int row = frame % rows;
	for (int y = 0; y < 16; ++y)
		memcpy(pixels + y * 16 * 4, frames->data + (((row * 16 + y) * frames->w) + col * 16) * 4, 16 * 4);
}
