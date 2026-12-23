#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__RailTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__RailTile_H__

#include "../../../util/Random.h"
#include "../material/Material.h"
#include "../Level.h"
#include "../../entity/Entity.h"
#include "../../entity/EntityTypes.h"
#include "../../phys/AABB.h"
#include "Tile.h"

// Rails: data 0 = N-S, 1 = E-W, 2..5 = ascending east/west/north/south, 6..9 = curves (SE, SW, NW, NE)
class RailTile: public Tile
{
	typedef Tile super;
public:
	static const int TYPE_RAIL = 0;
	static const int TYPE_POWERED = 1;
	static const int TYPE_DETECTOR = 2;

	RailTile(int id, int tex, int railType)
	:	super(id, tex, Material::decoration),
		railType(railType)
	{
		setShape(0, 0, 0, 1, 2 / 16.0f, 1);
	}

	static bool isRail(int t) {
		return t == 66 || t == 27 || t == 28;
	}
	static bool isRail(Level* level, int x, int y, int z) {
		return isRail(level->getTile(x, y, z));
	}
	static bool isAscending(int shape) { return shape >= 2 && shape <= 5; }

	AABB* getAABB(Level* level, int x, int y, int z) { return NULL; }

	AABB getTileAABB(Level* level, int x, int y, int z) {
		updateShape(level, x, y, z);
		return super::getTileAABB(level, x, y, z);
	}

	void updateShape(LevelSource* level, int x, int y, int z) {
		int shape = level->getData(x, y, z) & 7;
		if (isAscending(shape)) setShape(0, 0, 0, 1, 0.5f, 1);
		else setShape(0, 0, 0, 1, 2 / 16.0f, 1);
	}

	bool blocksLight() { return false; }
	bool isSolidRender() { return false; }
	bool isCubeShaped() { return false; }
	int getRenderShape() { return Tile::SHAPE_RAIL; }
	int getRenderLayer() { return Tile::RENDERLAYER_ALPHATEST; }
	int getResourceCount(Random* random) { return 1; }

	int getTexture(int face, int data) {
		if (railType == TYPE_POWERED) return (data & 8) ? 16 * 11 + 3 : 16 * 10 + 3; // 179 powered / 163 off
		if (railType == TYPE_DETECTOR) return 16 * 12 + 3;  // 195
		if ((data & 7) >= 6) return 16 * 7;                 // 112, curve
		return 16 * 8;                                      // 128
	}

	bool mayPlace(Level* level, int x, int y, int z, unsigned char face) {
		return level->isSolidBlockingTile(x, y - 1, z);
	}
	bool mayPlace(Level* level, int x, int y, int z) {
		return level->isSolidBlockingTile(x, y - 1, z);
	}

	// ---- track connections ----------------------------------------------------------------
	// The same rules as in the original game: every rail has at most two connections. A rail that
	// is already connected on both sides keeps them, a free end (or a new rail) can join another
	// rail, and two connections at a right angle make a curve.
	class Logic
	{
	public:
		struct Pos { int x, y, z; };

		Logic(): level(NULL), x(0), y(0), z(0), powered(false), count(0) {}

		void init(Level* l, int px, int py, int pz) {
			level = l; x = px; y = py; z = pz;
			Tile* t = Tile::tiles[level->getTile(x, y, z)];
			powered = (t != NULL && ((RailTile*) t)->railType != TYPE_RAIL); // powered and detector rails do not curve
			int data = level->getData(x, y, z);
			if (powered) data &= 7;
			setConnections(data);
		}

		// finds the rail at this position or one block above / below (slopes)
		static bool find(Level* level, int x, int y, int z, Logic* out) {
			if (isRail(level, x, y, z)) out->init(level, x, y, z);
			else if (isRail(level, x, y + 1, z)) out->init(level, x, y + 1, z);
			else if (isRail(level, x, y - 1, z)) out->init(level, x, y - 1, z);
			else return false;
			return true;
		}

		void setConnections(int shape) {
			count = 2;
			switch (shape) {
			case 1:  set(0, x - 1, y, z);     set(1, x + 1, y, z);     break;
			case 2:  set(0, x - 1, y, z);     set(1, x + 1, y + 1, z); break;
			case 3:  set(0, x - 1, y + 1, z); set(1, x + 1, y, z);     break;
			case 4:  set(0, x, y + 1, z - 1); set(1, x, y, z + 1);     break;
			case 5:  set(0, x, y, z - 1);     set(1, x, y + 1, z + 1); break;
			case 6:  set(0, x + 1, y, z);     set(1, x, y, z + 1);     break;
			case 7:  set(0, x - 1, y, z);     set(1, x, y, z + 1);     break;
			case 8:  set(0, x - 1, y, z);     set(1, x, y, z - 1);     break;
			case 9:  set(0, x + 1, y, z);     set(1, x, y, z - 1);     break;
			default: set(0, x, y, z - 1);     set(1, x, y, z + 1);     break;
			}
		}

		bool connectsTo(const Logic& o) const {
			for (int i = 0; i < count; ++i)
				if (c[i].x == o.x && c[i].z == o.z) return true;
			return false;
		}
		bool canConnectTo(const Logic& o) const { return connectsTo(o) || count != 2; }

		// drops the connections to places where no rail points back at this one
		void removeSoftConnections() {
			Pos keep[3];
			int n = 0;
			for (int i = 0; i < count; ++i) {
				Logic r;
				if (find(level, c[i].x, c[i].y, c[i].z, &r) && r.connectsTo(*this)) {
					keep[n].x = r.x; keep[n].y = r.y; keep[n].z = r.z;
					++n;
				}
			}
			for (int i = 0; i < n; ++i) c[i] = keep[i];
			count = n;
		}

		bool hasNeighborRail(int nx, int ny, int nz) {
			Logic r;
			if (!find(level, nx, ny, nz, &r)) return false;
			r.removeSoftConnections();
			return r.canConnectTo(*this);
		}

		bool connectedTo(int tx, int tz) const {
			for (int i = 0; i < count; ++i)
				if (c[i].x == tx && c[i].z == tz) return true;
			return false;
		}

		// another rail joins this one: look at where the connections lead and set the shape
		void connectTo(const Logic& o) {
			if (count < 3) { c[count].x = o.x; c[count].y = o.y; c[count].z = o.z; ++count; }
			const bool n = connectedTo(x, z - 1), s = connectedTo(x, z + 1);
			const bool w = connectedTo(x - 1, z), e = connectedTo(x + 1, z);
			int shape = -1;
			if (n || s) shape = 0;
			if (w || e) shape = 1;
			if (!powered) {
				if (s && e && !n && !w) shape = 6;
				if (s && w && !n && !e) shape = 7;
				if (n && w && !s && !e) shape = 8;
				if (n && e && !s && !w) shape = 9;
			}
			shape = slope(shape);
			store(shape);
		}

		// this rail was placed or changed: find its neighbours, choose the shape, tell the neighbours
		void place(bool power, bool first) {
			const bool n = hasNeighborRail(x, y, z - 1), s = hasNeighborRail(x, y, z + 1);
			const bool w = hasNeighborRail(x - 1, y, z), e = hasNeighborRail(x + 1, y, z);
			int shape = -1;
			if ((n || s) && !w && !e) shape = 0;
			if ((w || e) && !n && !s) shape = 1;
			if (!powered) {
				if (s && e && !n && !w) shape = 6;
				if (s && w && !n && !e) shape = 7;
				if (n && w && !s && !e) shape = 8;
				if (n && e && !s && !w) shape = 9;
			}
			if (shape == -1) {
				// three or four neighbours: pick a direction
				if (n || s) shape = 0;
				if (w || e) shape = 1;
				if (!powered) {
					if (power) {
						if (s && e) shape = 6;
						if (w && s) shape = 7;
						if (e && n) shape = 9;
						if (n && w) shape = 8;
					} else {
						if (n && w) shape = 8;
						if (e && n) shape = 9;
						if (w && s) shape = 7;
						if (s && e) shape = 6;
					}
				}
			}
			shape = slope(shape);
			setConnections(shape);
			const int meta = metaFor(shape);
			if (first || level->getData(x, y, z) != meta) {
				level->setData(x, y, z, meta);
				for (int i = 0; i < count; ++i) {
					Logic r;
					if (find(level, c[i].x, c[i].y, c[i].z, &r)) {
						r.removeSoftConnections();
						if (r.canConnectTo(*this)) r.connectTo(*this);
					}
				}
			}
		}

		Level* level;
		int x, y, z;
		bool powered;
		int count;
		Pos c[3];

	private:
		void set(int i, int px, int py, int pz) { c[i].x = px; c[i].y = py; c[i].z = pz; }
		int slope(int shape) const {
			if (shape == 0) {
				if (isRail(level, x, y + 1, z - 1)) shape = 4;
				if (isRail(level, x, y + 1, z + 1)) shape = 5;
			}
			if (shape == 1) {
				if (isRail(level, x + 1, y + 1, z)) shape = 2;
				if (isRail(level, x - 1, y + 1, z)) shape = 3;
			}
			return shape < 0 ? 0 : shape;
		}
		int metaFor(int shape) const { return powered ? ((level->getData(x, y, z) & 8) | shape) : shape; }
		void store(int shape) { level->setData(x, y, z, metaFor(shape)); }
	};

	// ---- power -------------------------------------------------------------------------
	static bool powerAt(Level* level, int x, int y, int z) {
		return level->hasNeighborSignal(x, y, z) || level->hasNeighborSignal(x, y + 1, z);
	}
	bool isPowerNearby(Level* level, int x, int y, int z, int shape) {
		if (powerAt(level, x, y, z)) return true;
		bool xAxis = (shape == 1 || shape == 2 || shape == 3);
		for (int sign = -1; sign <= 1; sign += 2) {
			for (int k = 1; k <= 8; ++k) {
				int xx = x + (xAxis ? sign * k : 0);
				int zz = z + (xAxis ? 0 : sign * k);
				int yy = y;
				if (level->getTile(xx, yy, zz) != 27) {
					if (level->getTile(xx, y + 1, zz) == 27) yy = y + 1;
					else if (level->getTile(xx, y - 1, zz) == 27) yy = y - 1;
					else break;
				}
				if (powerAt(level, xx, yy, zz)) return true;
			}
		}
		return false;
	}
	void updatePower(Level* level, int x, int y, int z) {
		if (railType != TYPE_POWERED) return;
		int data = level->getData(x, y, z);
		bool p = isPowerNearby(level, x, y, z, data & 7);
		if (p != ((data & 8) != 0)) {
			level->setData(x, y, z, p ? (data | 8) : (data & 7));
			level->updateNeighborsAt(x, y, z, id);
			level->updateNeighborsAt(x, y - 1, z, id);
		}
	}

	bool isSignalSource() { return railType == TYPE_DETECTOR; }
	bool getSignal(LevelSource* level, int x, int y, int z, int dir) {
		return railType == TYPE_DETECTOR && (level->getData(x, y, z) & 8) != 0;
	}
	bool getDirectSignal(Level* level, int x, int y, int z, int dir) {
		return railType == TYPE_DETECTOR && dir == 1 && (level->getData(x, y, z) & 8) != 0;
	}

	void entityInside(Level* level, int x, int y, int z, Entity* e) {
		if (railType != TYPE_DETECTOR || level->isClientSide) return;
		if (e->getEntityTypeId() != EntityTypes::IdMinecart) return;
		int data = level->getData(x, y, z);
		if (data & 8) return;
		level->setData(x, y, z, data | 8);
		level->updateNeighborsAt(x, y, z, id);
		level->updateNeighborsAt(x, y - 1, z, id);
		level->addToTickNextTick(x, y, z, id, 20);
	}
	void tick(Level* level, int x, int y, int z, Random* random) {
		if (railType != TYPE_DETECTOR || level->isClientSide) return;
		int data = level->getData(x, y, z);
		if (!(data & 8)) return;
		AABB box(x + 0.125f, (float)y, z + 0.125f, x + 0.875f, y + 0.5f, z + 0.875f);
		EntityList& list = level->getEntities(NULL, box);
		for (unsigned int i = 0; i < list.size(); ++i)
			if (list[i]->getEntityTypeId() == EntityTypes::IdMinecart) { level->addToTickNextTick(x, y, z, id, 20); return; }
		level->setData(x, y, z, data & 7);
		level->updateNeighborsAt(x, y, z, id);
		level->updateNeighborsAt(x, y - 1, z, id);
	}

	void onPlace(Level* level, int x, int y, int z) {
		super::onPlace(level, x, y, z);
		if (level->isClientSide) return;
		Logic logic;
		logic.init(level, x, y, z);
		logic.place(false, true);
		updatePower(level, x, y, z);
	}

	void neighborChanged(Level* level, int x, int y, int z, int type) {
		if (level->isClientSide) return;
		bool ok = level->isSolidBlockingTile(x, y - 1, z);
		int shape = level->getData(x, y, z) & 7;
		if (ok && isAscending(shape)) {
			ok = (shape == 2 && level->isSolidBlockingTile(x + 1, y, z)) ||
			     (shape == 3 && level->isSolidBlockingTile(x - 1, y, z)) ||
			     (shape == 4 && level->isSolidBlockingTile(x, y, z - 1)) ||
			     (shape == 5 && level->isSolidBlockingTile(x, y, z + 1)) ||
			     true; // keep sloped rails even when the support is odd
		}
		if (!ok) {
			popResource(level, x, y, z, ItemInstance(Tile::tiles[id]));
			level->setTile(x, y, z, 0);
		}
		if (ok) updatePower(level, x, y, z);
		super::neighborChanged(level, x, y, z, type);
	}

	int railType;
};

#endif
