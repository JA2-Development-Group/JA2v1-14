#pragma once
// Vehicles' particles: exhaust, track dust, shot dust and smoke as short full
// colour animations in the world, shaded by the ground's light, purely visual
// and not saved (docs/vehicle-particles-plan.md).

#include "Types.h"

enum class VehicleParticle : UINT8
{
	DIESEL,
	TURBINE,
	DUST,
	SHOT_DUST,
	MUZZLE_SMOKE,
	COUNT
};

// The particle's picture: tilecache/vp_<kind>.png (tools/vehicle_particles/make_puffs.py)
char const* VehicleParticleFile(VehicleParticle);
char const* VehicleParticleName(VehicleParticle);

// A particle at the world position (world units, as a character's dXPos /
// dYPos) height pixels above the ground, on the ground floor; false when the
// place is off the map or its picture is missing.
bool SpawnVehicleParticle(VehicleParticle, INT16 world_x, INT16 world_y, INT16 height);

// Cheat (ALT+9 in cheat mode): the next kind of particle in the middle of the
// grid number, 20 px above the ground, named in a message.
void SpawnTestVehicleParticle(INT16 grid_no);
