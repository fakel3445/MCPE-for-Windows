#ifndef NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__DynamicTexture_H__
#define NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__DynamicTexture_H__

#include <vector>

class Textures;
class Minecraft;
struct TextureData;

class DynamicTexture
{
public:
    int tex;
	int replicate;
	bool isWater;	// stands still when the option "animated water" is off
    unsigned char pixels[16*16*4];

    DynamicTexture(int tex_);
	virtual ~DynamicTexture() {}

	virtual void tick() = 0;
    virtual void bindTexture(Textures* tex);
};

class WaterTexture: public DynamicTexture
{
    typedef DynamicTexture super;
    int _tick;
	int _frame;

	float* current;
	float* next;
	float* heat;
	float* heata;

public:
    WaterTexture();
	~WaterTexture();

    void tick();
};

class WaterSideTexture: public DynamicTexture
{
	typedef DynamicTexture super;
	int _tick;
	int _frame;
	int _tickCount;

	float* current;
	float* next;
	float* heat;
	float* heata;

public:
	WaterSideTexture();
	~WaterSideTexture();

	void tick();
};

// The swirling purple surface of a Nether portal (32 precalculated frames).
class PortalTexture: public DynamicTexture
{
    typedef DynamicTexture super;
    int _time;
    unsigned char frames[32][16*16*4];

public:
    PortalTexture();

    void tick();
};

// The flames of the fire block. layer 0 uses the terrain slot of Tile::fire, layer 1 the slot below it.
// This is the classic "rising heat" automaton: a 16 x 20 grid of heat values, the bottom row is fed
// with random sparks, every tick the heat is blurred and moved one row up.
class FireTexture: public DynamicTexture
{
    typedef DynamicTexture super;
    float current[16*20];
    float next[16*20];

public:
    FireTexture(int layer);

    void tick();
};

// The animated icons of the compass and the clock. They are painted over their cells in gui/items.png.
// compass.png: 32 frames below each other (the needle turns clockwise, frame 0 = straight ahead).
// watch-atlas.png: 64 frames of 16 x 16 in a 128 x 128 sheet, column after column (frame 0 = noon).
class ItemAnimTexture: public DynamicTexture
{
    typedef DynamicTexture super;
protected:
    Minecraft* mc;
    Textures* textures;
    const TextureData* frames;
    bool triedLoading;
    const char* sourceName;

    ItemAnimTexture(int cell, Minecraft* mc, Textures* textures, const char* sourceName);
    bool loadFrames();
public:
    void bindTexture(Textures* tex);
};

class CompassTexture: public ItemAnimTexture
{
    double rot;
    double rota;
public:
    CompassTexture(Minecraft* mc, Textures* textures);
    void tick();
};

class WatchTexture: public ItemAnimTexture
{
public:
    WatchTexture(Minecraft* mc, Textures* textures);
    void tick();
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__DynamicTexture_H__*/
