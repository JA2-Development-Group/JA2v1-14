#include "Vehicle_Particles.h"

#include "Font_Control.h"
#include "Isometric_Utils.h"
#include "Logger.h"
#include "Message.h"
#include "Tile_Animation.h"
#include "WorldDef.h"

#include <exception>


char const* VehicleParticleName(VehicleParticle const kind)
{
	switch (kind)
	{
		case VehicleParticle::DIESEL:       return "diesel";
		case VehicleParticle::TURBINE:      return "turbine";
		case VehicleParticle::DUST:         return "dust";
		case VehicleParticle::SHOT_DUST:    return "shot_dust";
		case VehicleParticle::MUZZLE_SMOKE: return "muzzle_smoke";
		default:                            return "";
	}
}


char const* VehicleParticleFile(VehicleParticle const kind)
{
	switch (kind)
	{
		case VehicleParticle::DIESEL:       return "tilecache/vp_diesel.png";
		case VehicleParticle::TURBINE:      return "tilecache/vp_turbine.png";
		case VehicleParticle::DUST:         return "tilecache/vp_dust.png";
		case VehicleParticle::SHOT_DUST:    return "tilecache/vp_shot_dust.png";
		case VehicleParticle::MUZZLE_SMOKE: return "tilecache/vp_muzzle_smoke.png";
		default:                            return NULL;
	}
}


bool SpawnVehicleParticle(VehicleParticle const kind, INT16 const world_x, INT16 const world_y, INT16 const height)
{
	char const* const file = VehicleParticleFile(kind);
	if (!file || world_x < 0 || world_y < 0) return false;
	UINT16 const grid = MAPROWCOLTOPOS(world_y / CELL_Y_SIZE, world_x / CELL_X_SIZE);
	if (grid == 0xffff || !GridNoOnVisibleWorldTile(grid)) return false;

	ANITILE_PARAMS p{};
	p.uiFlags     = ANITILE_FORWARD | ANITILE_LIT;
	p.ubLevelID   = ANI_STRUCT_LEVEL;
	p.sDelay      = 80; // frames without a duration in the PNG
	p.sGridNo     = grid;
	p.sX          = world_x;
	p.sY          = world_y;
	p.sZ          = height;
	p.zCachedFile = file;
	try
	{
		CreateAnimationTile(&p);
	}
	catch (std::exception const& e)
	{
		SLOGW("vehicle particle {}: {}", file, e.what());
		return false;
	}
	return true;
}


void SpawnTestVehicleParticle(INT16 const grid_no)
{
	static UINT8 next = 0;
	if (grid_no == NOWHERE) return;
	VehicleParticle const kind = VehicleParticle(next);
	next = UINT8((next + 1) % UINT8(VehicleParticle::COUNT));
	INT16 x, y;
	ConvertGridNoToCenterCellXY(grid_no, &x, &y);
	bool const ok = SpawnVehicleParticle(kind, x, y, 20);
	ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, ST::format("Vehicle particle {}{}", VehicleParticleName(kind), ok ? "" : ": failed"));
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"

TEST(VehicleParticles, files)
{
	for (UINT8 i = 0; i != UINT8(VehicleParticle::COUNT); ++i)
	{
		VehicleParticle const k = VehicleParticle(i);
		ST::string const name = VehicleParticleName(k);
		EXPECT_FALSE(name.empty());
		EXPECT_EQ(ST::string(VehicleParticleFile(k)), "tilecache/vp_" + name + ".png");
	}
	EXPECT_EQ(VehicleParticleFile(VehicleParticle::COUNT), nullptr);
}

TEST(VehicleParticles, offTheMap)
{
	EXPECT_FALSE(SpawnVehicleParticle(VehicleParticle::DIESEL, -5, 10, 0));
	EXPECT_FALSE(SpawnVehicleParticle(VehicleParticle::COUNT, 10, 10, 0));
}
#endif
