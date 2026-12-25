#include "Helicopter.h"

#include "Animation_Control.h"
#include "Animation_Data.h"
#include "ContentManager.h"
#include "Font_Control.h"
#include "GameInstance.h"
#include "Interface.h"
#include "Isometric_Utils.h"
#include "LOS.h"
#include "Message.h"
#include "OppList.h"
#include "Overhead.h"
#include "Points.h"
#include "Soldier_Control.h"
#include "Soldier_Macros.h"
#include "Sound_Control.h"
#include "SoundMan.h"
#include "Structure.h"
#include "Structure_Internals.h"
#include "TileDef.h"
#include "Timer_Control.h"
#include "VehicleModel.h"
#include "Vehicles.h"
#include "WorldDef.h"
#include "WorldMan.h"

#include <string_theory/format>

#include <algorithm>
#include <cmath>
#include <iterator>


namespace {

constexpr double HELI_TWO_PI = 2 * 3.14159265358979323846;
// the hover's sway: once up and down, and how long it takes to begin or to end
constexpr double HELI_SWAY_SECONDS      = 2.6;
constexpr double HELI_SWAY_FADE_SECONDS = 0.6;
// the longest step of the clock that counts: nothing jumps after a pause or a load
constexpr UINT32 HELI_LONGEST_STEP_MS   = 100;
// the tail rotor's smeared picture from this share of its full speed on
constexpr double HELI_TAIL_SMEAR_SHARE  = 0.25;

// what only the picture and the sound need, by the soldier's id; not saved
struct HelicopterClock
{
	UINT32 last       = 0; // the clock of the last update
	double sway       = 0; // how much of the sway shows, 0-1
	double sway_time  = 0; // seconds into it
	INT32  storey     = 0; // the storey its crew last looked from
	UINT32 landing_try = 0; // the clock of the last try to land without a Pilot
	UINT32 footprint_try = 0; // the clock its place on the map was last put right
	UINT32 sound      = NO_SAMPLE;
	UINT32 sound_time = 0; // the clock its volume was last set
};
HelicopterClock g_helicopter_clocks[TOTAL_SOLDIERS];


void HelicopterSays(ST::string const& text)
{
	ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_UI_FEEDBACK, text);
}


void StopRotorSound(HelicopterClock& c)
{
	if (c.sound == NO_SAMPLE) return;
	SoundStop(c.sound);
	c.sound = NO_SAMPLE;
}


// the rotor is heard as loud as it turns fast, and as near as it is
void UpdateRotorSound(SOLDIERTYPE const& s, HelicopterLook const& look, HelicopterClock& c, UINT32 const now)
{
	double const share = HelicopterRotorShare(s.helicopter.spin);
	if (share < 0.02 || look.rotor_sound.empty())
	{
		StopRotorSound(c);
		return;
	}
	if (now - c.sound_time < 100) return;
	bool const playing = c.sound != NO_SAMPLE && SoundIsPlaying(c.sound);
	if (!playing && now - c.sound_time < 1000 && c.sound_time != 0) return; // (no sound: tries again now and then)
	c.sound_time = now;
	INT8 const loud = INT8(LOWVOLUME + std::lround((HIGHVOLUME - LOWVOLUME) * share));
	if (playing)
	{
		SoundSetVolume(c.sound, CalculateSoundEffectsVolume(SoundVolume(loud, s.sGridNo)));
	}
	else
	{
		c.sound = PlayLocationJA2Sample(s.sGridNo, look.rotor_sound, loud, LOOPING);
	}
}


// what the crew sees changes with the height
void HelicopterCrewLooks(SOLDIERTYPE const& s)
{
	if (gTacticalStatus.uiFlags & LOADING_SAVED_GAME) return;
	VEHICLETYPE const& v = GetVehicle(s.bVehicleID);
	CFOR_EACH_PASSENGER(v, i)
	{
		SOLDIERTYPE& c = **i;
		if (c.bLife >= OKLIFE && c.bInSector) HandleSight(c, SIGHT_LOOK | SIGHT_RADIO);
	}
}


void ShowHelicopterHeight(SOLDIERTYPE& s, double const height)
{
	s.dHeightAdjustment = FLOAT(std::max(0.0, height));
	s.sHeightAdjustment = INT16(std::lround(s.dHeightAdjustment));
}


// Somebody able to fly it is in the Pilot's seat, and it is our turn
bool HelicopterObeys(SOLDIERTYPE const& s, bool const explain)
{
	if (s.bLife <= 0 || !s.bInSector || s.sGridNo == NOWHERE) return false;
	if (gTacticalStatus.uiFlags & INCOMBAT &&
		(gTacticalStatus.ubCurrentTeam != OUR_TEAM || !OK_INTERRUPT_MERC(&s))) return false;
	if (CarCanMove(GetVehicle(s.bVehicleID))) return true;
	if (explain) HelicopterSays("The helicopter needs somebody fit to fly in the Pilot's seat.");
	return false;
}


bool PayForHelicopter(SOLDIERTYPE& s, UINT8 const ap)
{
	if (!(gTacticalStatus.uiFlags & INCOMBAT)) return true;
	if (!EnoughPoints(&s, ap, 0, TRUE)) return false;
	DeductPoints(&s, ap, 0);
	return true;
}


// (the list of the heights may be shorter than in the saved game)
void CheckHeightStep(HelicopterState& h, HelicopterLook const& look)
{
	h.height_step = UINT8(std::min<size_t>(h.height_step, look.flight_heights.size() - 1));
}


ST::string FlightHeightText(HelicopterLook const& look, UINT8 const step)
{
	if (look.flight_heights.size() == 1) return ST::format("flight height {} pixels", look.flight_heights[step]);
	return ST::format("flight height {} of {} ({} pixels)", step + 1, look.flight_heights.size(), look.flight_heights[step]);
}

}


double HelicopterRotorShare(double const spin)
{
	double const u = std::clamp(spin, 0.0, 1.0);
	return std::pow(u * u * (3 - 2 * u), 1.3);
}


double HelicopterWantedHeight(HelicopterState const& h, HelicopterLook const& look)
{
	// (on the ground it waits for the full speed)
	if (h.order != HELI_FLYING || (h.spin < 1 && h.height <= 0)) return 0;
	size_t const step = std::min<size_t>(h.height_step, look.flight_heights.size() - 1);
	return look.flight_heights[step];
}


double HelicopterClearHeight(HelicopterLook const& look)
{
	return std::min<double>(WALL_HEIGHT, look.flight_heights.front() / 2.0);
}


void AdvanceHelicopter(HelicopterState& h, HelicopterLook const& look, double seconds)
{
	// to the lowest flight height in climbMs: half of the way it gets faster, half slower
	double const climb_seconds = look.climb_ms / 1000.0;
	double const gain  = 4 * look.flight_heights.front() / (climb_seconds * climb_seconds);
	double const top   = 2 * look.flight_heights.front() / climb_seconds;
	double const pitch = 360.0 / look.blades;
	// always the same short steps: its course does not depend on the frame rate
	while (seconds > 1e-9)
	{
		double const dt = std::min(seconds, 0.005);
		seconds -= dt;

		// (off the ground the engines don't stop)
		if (h.order != HELI_ENGINES_OFF || h.height > 0)
		{
			h.spin = FLOAT(std::min(1.0, h.spin + dt * 1000 / look.spin_up_ms));
			if (h.spin > 0.9999f) h.spin = 1;
		}
		else
		{
			h.spin = FLOAT(std::max(0.0, h.spin - dt * 1000 / look.spin_down_ms));
			if (h.spin < 0.0001f) h.spin = 0;
		}

		double const wanted = HelicopterWantedHeight(h, look);
		double const left   = wanted - h.height;
		// as fast as it can still stop there
		double const speed  = std::copysign(std::min(top, std::sqrt(2 * gain * std::fabs(left))), left);
		h.climb  = FLOAT(h.climb + std::clamp(speed - h.climb, -gain * dt, gain * dt));
		h.height = FLOAT(h.height + h.climb * dt);
		if (std::fabs(wanted - h.height) < 0.1 && std::fabs(h.climb) < 2 * gain * 0.1)
		{
			h.height = FLOAT(wanted);
			h.climb  = 0;
		}
		if (h.height <= 0)
		{
			h.height = 0;
			h.climb  = std::max(h.climb, 0.f);
		}

		double const share = HelicopterRotorShare(h.spin);
		h.rotor = FLOAT(std::fmod(h.rotor + share * look.rotor_speed * dt, pitch));
		h.tail  = FLOAT(std::fmod(h.tail  + share * look.tail_speed  * dt, look.tail_repeat));
	}
}


void CheckHelicopterState(HelicopterState& h)
{
	auto const within = [](FLOAT& f, FLOAT const from, FLOAT const to)
	{
		if (!(f >= from && f <= to)) f = 0; // (also not a number)
	};
	if (h.order >= NUM_HELICOPTER_ORDERS) h.order = HELI_ENGINES_OFF;
	if (h.height_step >= 8) h.height_step = 0;
	within(h.spin,      0,    1);
	within(h.height,    0,  400);
	within(h.climb, -2000, 2000);
	within(h.rotor,     0,  360);
	within(h.tail,      0,  360);
}


UINT16 MainRotorPhase(double const degrees, UINT8 const blades, UINT8 const hull_frame)
{
	// frame 0 is the hull turned by 45 degrees (docs, section 5), each next one 11.25
	// degrees clockwise; the pictures count anticlockwise from the world's x axis
	INT32 const own = INT32(std::lround(degrees * blades / 360 * HELI_ROTOR_PHASES));
	INT32 const eighth = HELI_ROTOR_PHASES / 8 * blades; // 45 degrees
	INT32 const p = (own + 3 * eighth - eighth / 4 * hull_frame) % HELI_ROTOR_PHASES;
	return UINT16(p < 0 ? p + HELI_ROTOR_PHASES : p);
}


RotorPicture MainRotorPicture(HelicopterState const& h, HelicopterLook const& look, UINT8 const hull_frame, UINT16 const smear_levels)
{
	UINT16 const phase = MainRotorPhase(h.rotor, look.blades, hull_frame);
	// the last level smears half the angle between two blades, each one before it
	// half as much
	double const arc = look.rotor_smear * HelicopterRotorShare(h.spin);
	double level_arc = 180.0 / look.blades;
	for (UINT16 level = smear_levels; level != 0; level_arc /= 2)
	{
		--level;
		if (arc * std::sqrt(2.0) < level_arc) continue;
		constexpr UINT16 PER_SMEAR = HELI_ROTOR_PHASES / HELI_SMEAR_PHASES;
		return { true, UINT16(level * HELI_SMEAR_PHASES + (phase + PER_SMEAR / 2) / PER_SMEAR % HELI_SMEAR_PHASES) };
	}
	return { false, phase };
}


RotorPicture TailRotorPicture(HelicopterState const& h, HelicopterLook const& look, UINT8 const hull_frame, UINT16 const phases)
{
	INT32 const phase = INT32(std::lround(h.tail / look.tail_repeat * phases)) % std::max<INT32>(phases, 1);
	return { HelicopterRotorShare(h.spin) >= HELI_TAIL_SMEAR_SHARE, UINT16(hull_frame * phases + phase) };
}


HelicopterLook const* HelicopterLookOf(SOLDIERTYPE const& s)
{
	if (!IsModelHelicopterBody(s.ubBodyType) || !(s.uiStatusFlags & SOLDIER_VEHICLE)) return NULL;
	if (s.bVehicleID < 0 || s.bVehicleID >= INT32(pVehicleList.size())) return NULL;
	VEHICLETYPE const& v = pVehicleList[s.bVehicleID];
	if (!v.fValid) return NULL;
	auto const& look = GCM->getVehicle(v.ubVehicleType)->helicopter_look;
	return look ? &*look : NULL;
}


bool HelicopterIsParked(SOLDIERTYPE const& s)
{
	return !IsModelHelicopterBody(s.ubBodyType) ||
		(s.helicopter.order == HELI_ENGINES_OFF && s.helicopter.spin <= 0 && s.helicopter.height <= 0);
}


bool HelicopterOnGround(SOLDIERTYPE const& s)
{
	return !IsModelHelicopterBody(s.ubBodyType) || s.helicopter.height <= 0;
}


bool HelicopterDrawnInAir(SOLDIERTYPE const& s)
{
	if (s.helicopter.height <= 0) return false;
	HelicopterLook const* const look = HelicopterLookOf(s);
	return look && s.helicopter.height >= HelicopterClearHeight(*look);
}


bool HasGroundFootprint(SOLDIERTYPE const& s)
{
	return s.helicopter.order != HELI_FLYING || !HelicopterDrawnInAir(s);
}


bool HelicopterMayTurn(SOLDIERTYPE const& s)
{
	return HelicopterIsParked(s) || !HasGroundFootprint(s);
}


FLOAT HelicopterHeightUnits(SOLDIERTYPE const& s)
{
	return IsModelHelicopterBody(s.ubBodyType) ? FLOAT(CONVERT_PIXELS_TO_HEIGHTUNITS(s.helicopter.height)) : 0.f;
}


double HelicopterRotorShareOf(SOLDIERTYPE const& s)
{
	return IsModelHelicopterBody(s.ubBodyType) ? HelicopterRotorShare(s.helicopter.spin) : 0;
}


INT32 HighestHelicopter()
{
	INT32 highest = -1;
	for (VEHICLETYPE const& v : pVehicleList)
	{
		if (!v.fValid || !IsModelHelicopter(v)) continue;
		SOLDIERTYPE const& s = GetSoldierStructureForVehicle(v);
		if (s.bInSector) highest = std::max<INT32>(highest, s.sHeightAdjustment);
	}
	return highest;
}


bool HelicopterMayLandHere(SOLDIERTYPE const& s)
{
	UINT16 const surface = GetSoldierAnimationSurface(&s);
	if (surface == INVALID_ANIMATION_SURFACE) return false;
	STRUCTURE_FILE_REF const* const file = GetAnimationStructureRef(&s, surface, s.usAnimState);
	if (!file) return !Water(s.sGridNo);
	DB_STRUCTURE_REF const& footprint = file->pDBStructureRef[OneCDirection(s.bDirection)];
	for (UINT8 i = 0; i != footprint.pDBStructure->ubNumberOfTiles; ++i)
	{
		GridNo const g = GridNo(s.sGridNo + footprint.ppTile[i]->sPosRelToBase);
		if (g < 0 || WORLD_MAX <= g || Water(g)) return false;
	}
	// (nothing and nobody there, and all of it on one level)
	return OkayToAddStructureToWorld(s.sGridNo, 0, &footprint, GetStructureID(&s));
}


bool HelicopterCanGoUp(SOLDIERTYPE const& s)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	if (!look || !HelicopterObeys(s, false)) return false;
	return s.helicopter.order != HELI_FLYING || s.helicopter.height_step + 1u < look->flight_heights.size();
}


bool HelicopterCanGoDown(SOLDIERTYPE const& s)
{
	return HelicopterLookOf(s) && HelicopterObeys(s, false) &&
		(s.helicopter.order == HELI_FLYING || (s.helicopter.order == HELI_ENGINES_ON && s.helicopter.height <= 0));
}


void HelicopterUp(SOLDIERTYPE& s)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	if (!look || !HelicopterObeys(s, true)) return;
	HelicopterState& h = s.helicopter;
	CheckHeightStep(h, *look);
	if (h.order == HELI_FLYING && h.height_step + 1u >= look->flight_heights.size())
	{
		HelicopterSays("The helicopter flies at its greatest height.");
		return;
	}
	if (s.sBreathRed <= 0)
	{
		HelicopterSays("The helicopter has no fuel.");
		return;
	}
	switch (h.order)
	{
		case HELI_ENGINES_OFF:
			if (IsVehicleMoving(s))
			{
				HelicopterSays("The helicopter must stand still before its engines start.");
				return;
			}
			if (!PayForHelicopter(s, look->engine_ap)) return;
			// the rest of a way it had no AP for is given up: it doesn't drive any more
			if (s.fNoAPToFinishMove) SoldierGotoStationaryStance(&s);
			h.order = HELI_ENGINES_ON;
			HelicopterSays("Helicopter: engines on.");
			break;

		case HELI_ENGINES_ON:
			// (it rises when the rotors are at full speed; again, if it was landing)
			if (!PayForHelicopter(s, look->take_off_ap)) return;
			h.order       = HELI_FLYING;
			h.height_step = 0;
			UpdateMercStructureInfo(&s);
			HelicopterSays(ST::format("Helicopter: take-off, {}.", FlightHeightText(*look, 0)));
			break;

		default:
			if (!PayForHelicopter(s, look->take_off_ap)) return;
			++h.height_step;
			HelicopterSays(ST::format("Helicopter: {}.", FlightHeightText(*look, h.height_step)));
			break;
	}
	fInterfacePanelDirty = DIRTYLEVEL2;
}


void HelicopterDown(SOLDIERTYPE& s)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	if (!look || !HelicopterObeys(s, true)) return;
	HelicopterState& h = s.helicopter;
	CheckHeightStep(h, *look);
	switch (h.order)
	{
		case HELI_FLYING:
			if (h.height <= 0) // not off the ground yet
			{
				h.order = HELI_ENGINES_ON;
				HelicopterSays("Helicopter: stays on the ground.");
			}
			else if (h.height_step != 0)
			{
				if (!PayForHelicopter(s, look->landing_ap)) return;
				--h.height_step;
				HelicopterSays(ST::format("Helicopter: {}.", FlightHeightText(*look, h.height_step)));
			}
			else
			{
				if (!HasGroundFootprint(s) && !HelicopterMayLandHere(s))
				{
					HelicopterSays("The helicopter can't land here: the ground must be free, level and dry.");
					return;
				}
				if (!PayForHelicopter(s, look->landing_ap)) return;
				h.order = HELI_ENGINES_ON;
				UpdateMercStructureInfo(&s); // nobody walks under it any more
				HelicopterSays("Helicopter: landing.");
			}
			break;

		case HELI_ENGINES_ON:
			if (h.height > 0) return; // it lands already
			if (!PayForHelicopter(s, look->engine_ap)) return;
			h.order = HELI_ENGINES_OFF;
			HelicopterSays("Helicopter: engines off.");
			break;

		default:
			return;
	}
	fInterfacePanelDirty = DIRTYLEVEL2;
}


void UpdateHelicopter(SOLDIERTYPE& s)
{
	HelicopterLook const* const look = HelicopterLookOf(s);
	if (!look || s.sGridNo == NOWHERE) return;
	HelicopterClock& c = g_helicopter_clocks[s.ubID];
	UINT32 const now    = GetJA2Clock();
	double const passed = std::min(now - c.last, HELI_LONGEST_STEP_MS) / 1000.0;
	c.last = now;

	HelicopterState& h = s.helicopter;
	if (s.bLife <= 0)
	{
		// (its fall comes with stage G8)
		h = HelicopterState{};
		ShowHelicopterHeight(s, 0);
		StopRotorSound(c);
		return;
	}

	// nobody able to fly it any more: it goes down where it is, as soon as it can
	if (h.order == HELI_FLYING && now - c.landing_try >= 1000 && !CarCanMove(GetVehicle(s.bVehicleID)))
	{
		c.landing_try = now;
		if (HasGroundFootprint(s) || HelicopterMayLandHere(s))
		{
			h.order = HELI_ENGINES_ON;
			UpdateMercStructureInfo(&s);
			HelicopterSays("Nobody flies the helicopter: it lands.");
		}
	}

	bool const in_the_way = HasGroundFootprint(s);
	bool const on_ground  = HelicopterOnGround(s);
	bool const parked     = HelicopterIsParked(s);
	AdvanceHelicopter(h, *look, passed);
	// its place on the map comes and goes with the height; now and then also when it is
	// not as it should be: after a load, or somebody stood in the way
	bool const footprint = HasGroundFootprint(s);
	if (footprint != in_the_way || (s.pLevelNode && footprint != (s.pLevelNode->pStructureData != NULL) && now - c.footprint_try >= 1000))
	{
		c.footprint_try = now;
		UpdateMercStructureInfo(&s);
	}
	if (HelicopterOnGround(s) != on_ground || HelicopterIsParked(s) != parked) fInterfacePanelDirty = DIRTYLEVEL2;

	// at rest in the air it sways a little
	bool const hovers = h.height > 0 && h.climb == 0;
	double const fade = passed / HELI_SWAY_FADE_SECONDS;
	c.sway      = std::clamp(c.sway + (hovers ? fade : -fade), 0.0, 1.0);
	c.sway_time = c.sway > 0 ? std::fmod(c.sway_time + passed, HELI_SWAY_SECONDS) : 0;
	ShowHelicopterHeight(s, h.height + look->hover_sway * c.sway * std::sin(c.sway_time * HELI_TWO_PI / HELI_SWAY_SECONDS));

	INT32 const storey = INT32(HelicopterHeightUnits(s) / WALL_HEIGHT_UNITS);
	if (storey != c.storey)
	{
		c.storey = storey;
		HelicopterCrewLooks(s);
	}
	UpdateRotorSound(s, *look, c, now);
}


void ResetHelicopter(SOLDIERTYPE& s)
{
	if (!IsModelHelicopterBody(s.ubBodyType)) return;
	bool const in_the_way = HasGroundFootprint(s);
	s.helicopter = HelicopterState{};
	ShowHelicopterHeight(s, 0);
	StopRotorSound(g_helicopter_clocks[s.ubID]);
	g_helicopter_clocks[s.ubID] = HelicopterClock{};
	if (!in_the_way) UpdateMercStructureInfo(&s);
}


void StopHelicopterSounds()
{
	for (HelicopterClock& c : g_helicopter_clocks) StopRotorSound(c);
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"

namespace {

HelicopterLook TestHelicopter()
{
	HelicopterLook look;
	look.flight_heights = { 100, 130, 160, 200 };
	return look;
}

// seconds later, asked at a frame rate
void FlyFor(HelicopterState& h, HelicopterLook const& look, double const seconds, double const per_second = 40)
{
	for (INT32 i = 0; i != INT32(std::lround(seconds * per_second)); ++i) AdvanceHelicopter(h, look, 1 / per_second);
}

}


TEST(Helicopter, EnginesAndHeight)
{
	HelicopterLook const look = TestHelicopter();
	HelicopterState h;
	FlyFor(h, look, 3);
	EXPECT_EQ(h.spin, 0);
	EXPECT_EQ(h.rotor, 0);
	EXPECT_EQ(h.height, 0);

	// the engines run up in their time; ordered to fly it waits for them on the ground
	h.order = HELI_FLYING;
	FlyFor(h, look, 4.4);
	EXPECT_LT(h.spin, 1);
	EXPECT_EQ(h.height, 0);
	EXPECT_EQ(HelicopterWantedHeight(h, look), 0);
	FlyFor(h, look, 0.2);
	EXPECT_EQ(h.spin, 1);

	// up softly: in its time, never past the height, at rest there
	double highest = 0, fastest = 0;
	for (INT32 i = 0; i != 100; ++i)
	{
		double const before = h.height;
		AdvanceHelicopter(h, look, 0.025);
		highest = std::max<double>(highest, h.height);
		fastest = std::max<double>(fastest, h.height - before);
		EXPECT_GE(h.height, before);
	}
	EXPECT_GT(h.height, 95);
	FlyFor(h, look, 0.5);
	EXPECT_EQ(h.height, 100);
	EXPECT_EQ(h.climb, 0);
	EXPECT_LE(highest, 100.001);
	EXPECT_LT(fastest, 2.1); // (pixels in 25 ms: it doesn't jump)

	// each next height
	for (UINT8 step = 1; step != 4; ++step)
	{
		h.height_step = step;
		FlyFor(h, look, 4);
		EXPECT_EQ(h.height, look.flight_heights[step]);
	}

	// off the ground the engines don't stop
	h.order = HELI_ENGINES_OFF;
	FlyFor(h, look, 1);
	EXPECT_EQ(h.spin, 1);
	EXPECT_GT(h.height, 0);
	FlyFor(h, look, 6);
	EXPECT_EQ(h.height, 0);
	FlyFor(h, look, 5);
	EXPECT_EQ(h.spin, 0);
	FLOAT const rest = h.rotor;
	FlyFor(h, look, 1);
	EXPECT_EQ(h.rotor, rest);
}


TEST(Helicopter, OneFlightHeight)
{
	HelicopterLook look = TestHelicopter();
	EXPECT_EQ(HelicopterClearHeight(look), 50);

	// chosen in the game: the highest one alone, at the speed the four were climbed at
	look.flight_heights = { 200 };
	look.climb_ms       = 5200;
	EXPECT_EQ(HelicopterClearHeight(look), 50); // still a storey: over the roofs from there on
	HelicopterState h;
	h.order       = HELI_FLYING;
	h.height_step = 3; // (saved when there were four)
	h.spin        = 1;
	EXPECT_EQ(HelicopterWantedHeight(h, look), 200);
	double fastest = 0;
	for (INT32 i = 0; i != 200; ++i)
	{
		AdvanceHelicopter(h, look, 0.025);
		fastest = std::max<double>(fastest, h.climb);
	}
	EXPECT_GT(h.height, 190);
	EXPECT_LT(h.height, 200);
	EXPECT_NEAR(fastest, 2 * 100 / 2.6, 2);
	FlyFor(h, look, 1);
	EXPECT_EQ(h.height, 200);
	EXPECT_EQ(h.climb, 0);

	look.flight_heights = { 60 };
	EXPECT_EQ(HelicopterClearHeight(look), 30);
}


TEST(Helicopter, CourseDoesNotDependOnFrameRate)
{
	HelicopterLook const look = TestHelicopter();
	HelicopterState a, b;
	a.order = b.order = HELI_FLYING;
	FlyFor(a, look, 6, 20);
	FlyFor(b, look, 6, 100);
	EXPECT_NEAR(a.height, b.height, 0.5);
	EXPECT_NEAR(a.spin, b.spin, 0.001);

	// turned back on its way down it doesn't touch the ground
	FlyFor(a, look, 3, 40);
	a.order = HELI_ENGINES_ON;
	FlyFor(a, look, 1.2, 40);
	EXPECT_LT(a.height, 80);
	EXPECT_LT(a.climb, 0);
	a.order = HELI_FLYING;
	double lowest = a.height;
	for (INT32 i = 0; i != 160; ++i) { AdvanceHelicopter(a, look, 0.025); lowest = std::min<double>(lowest, a.height); }
	EXPECT_GT(lowest, 0);
	EXPECT_EQ(a.height, 100);
}


TEST(Helicopter, RotorPictures)
{
	HelicopterLook look = TestHelicopter();
	// one step of the hull (11.25 degrees clockwise) takes the standing blades along
	EXPECT_EQ(MainRotorPhase(0, 4, 0), 32);
	EXPECT_EQ(MainRotorPhase(0, 4, 1), 24);
	EXPECT_EQ(MainRotorPhase(0, 4, 4), 0);
	EXPECT_EQ(MainRotorPhase(0, 4, 5), 56);
	EXPECT_EQ(MainRotorPhase(0, 4, 8), 32); // (a quarter of a circle: the next blade)
	EXPECT_EQ(MainRotorPhase(45, 4, 4), 32);
	EXPECT_EQ(MainRotorPhase(89.9, 4, 4), 0);
	EXPECT_EQ(MainRotorPhase(0, 2, 16), MainRotorPhase(0, 2, 0));
	for (UINT8 blades = 2; blades <= 8; ++blades)
	{
		for (UINT8 k = 0; k != 32; ++k) EXPECT_LT(MainRotorPhase(359.0 / blades, blades, k), HELI_ROTOR_PHASES);
	}

	// sharp while it stands or turns slowly, 22 and 45 degrees at full speed
	HelicopterState h;
	EXPECT_FALSE(MainRotorPicture(h, look, 0, 4).smeared);
	h.spin = 0.2f;
	EXPECT_FALSE(MainRotorPicture(h, look, 0, 4).smeared);
	h.spin = 1;
	RotorPicture p = MainRotorPicture(h, look, 4, 4);
	EXPECT_TRUE(p.smeared);
	EXPECT_EQ(p.frame, 2 * HELI_SMEAR_PHASES);
	look.rotor_smear = 45;
	EXPECT_EQ(MainRotorPicture(h, look, 4, 4).frame, 3 * HELI_SMEAR_PHASES);
	look.rotor_smear = 0;
	EXPECT_FALSE(MainRotorPicture(h, look, 4, 4).smeared);
	look.rotor_smear = 22;
	EXPECT_FALSE(MainRotorPicture(h, look, 4, 0).smeared); // (no such file)
	// the smear grows with the speed, one level after the other
	INT32 last = -1;
	for (INT32 i = 0; i <= 100; ++i)
	{
		h.spin = FLOAT(i / 100.0);
		p = MainRotorPicture(h, look, 4, 4);
		INT32 const level = p.smeared ? p.frame / HELI_SMEAR_PHASES : -1;
		EXPECT_GE(level, last);
		EXPECT_LE(level, last + 1);
		last = level;
	}
	EXPECT_EQ(last, 2);

	h.tail = 90;
	h.spin = 1;
	EXPECT_TRUE(TailRotorPicture(h, look, 3, 16).smeared);
	EXPECT_EQ(TailRotorPicture(h, look, 3, 16).frame, 3 * 16 + 8);
	h.tail = 179.9f;
	EXPECT_EQ(TailRotorPicture(h, look, 3, 16).frame, 3 * 16);
	h.spin = 0.1f;
	EXPECT_FALSE(TailRotorPicture(h, look, 3, 16).smeared);
}


TEST(Helicopter, DataIsChecked)
{
	auto const parse = [](ST::string const& rest, ST::string const& rotor = R"("blades": 4, "hub": [2, 0, 3.7])")
	{
		return ParseHelicopterLook(JsonValue::deserialize("{\"rotor\": {" + rotor + "}, " + rest + "}").toObject());
	};
	ST::string const least = R"("tailRotor": {}, "flightHeights": [100])";
	HelicopterLook const h = parse(least);
	EXPECT_EQ(h.blades, 4);
	EXPECT_DOUBLE_EQ(h.hub.up, 3.7);
	EXPECT_DOUBLE_EQ(h.rotor_radius, 0); // no dust
	EXPECT_DOUBLE_EQ(h.rotor_speed, 760);
	EXPECT_DOUBLE_EQ(h.rotor_smear, 22);
	EXPECT_DOUBLE_EQ(h.tail_repeat, 180);
	EXPECT_EQ(h.climb_ms, 2600);
	EXPECT_EQ(h.engine_ap, 10);
	EXPECT_TRUE(h.rotor_sound.empty());
	ASSERT_EQ(h.flight_heights.size(), 1u);
	EXPECT_EQ(h.flight_heights[0], 100);

	// the speed and the blur of the picture
	HelicopterLook const r = parse(least, R"("blades": 4, "hub": [2, 0, 3.7], "degreesPerSecond": 420.5, "smear": 45, "radius": 6.6)");
	EXPECT_DOUBLE_EQ(r.rotor_speed, 420.5);
	EXPECT_DOUBLE_EQ(r.rotor_smear, 45);
	EXPECT_DOUBLE_EQ(r.rotor_radius, 6.6);
	EXPECT_ANY_THROW(parse(least, R"("blades": 4, "hub": [2, 0, 3.7], "smear": 46)")); // half of the pitch at most
	EXPECT_NO_THROW(parse(least, R"("blades": 2, "hub": [2, 0, 3.7], "smear": 90)"));
	EXPECT_ANY_THROW(parse(least, R"("blades": 4, "hub": [2, 0, 3.7], "degreesPerSecond": 0)"));
	EXPECT_ANY_THROW(parse(least, R"("blades": 1, "hub": [2, 0, 3.7])"));
	EXPECT_ANY_THROW(parse(least, R"("blades": 4, "hub": [2, 0])"));
	EXPECT_ANY_THROW(parse(least, R"("blades": 4, "hub": [2, 0, -1])"));
	EXPECT_ANY_THROW(parse(least, R"("hub": [2, 0, 3.7])"));

	// one to eight rising heights over a storey
	EXPECT_EQ(parse(R"("tailRotor": {}, "flightHeights": [100, 130, 160, 200])").flight_heights.size(), 4u);
	EXPECT_ANY_THROW(parse(R"("tailRotor": {}, "flightHeights": [])"));
	EXPECT_ANY_THROW(parse(R"("tailRotor": {}, "flightHeights": [100, 100])"));
	EXPECT_ANY_THROW(parse(R"("tailRotor": {}, "flightHeights": [130, 100])"));
	EXPECT_ANY_THROW(parse(R"("tailRotor": {}, "flightHeights": [59])"));
	EXPECT_ANY_THROW(parse(R"("tailRotor": {}, "flightHeights": [401])"));
	EXPECT_ANY_THROW(parse(R"("tailRotor": {}, "flightHeights": [100, 110, 120, 130, 140, 150, 160, 170, 180])"));
	EXPECT_ANY_THROW(parse(R"("tailRotor": {})"));
	EXPECT_ANY_THROW(parse(R"("flightHeights": [100])"));

	EXPECT_ANY_THROW(parse(least + R"(, "spinUpMs": 99)"));
	EXPECT_ANY_THROW(parse(least + R"(, "climbMs": 60001)"));
	EXPECT_ANY_THROW(parse(least + R"(, "engineAp": 101)"));
	EXPECT_ANY_THROW(parse(least + R"(, "hoverSway": 11)"));
	EXPECT_EQ(parse(least + R"(, "takeOffAp": 0)").take_off_ap, 0);
}


TEST(Helicopter, SavedStateIsChecked)
{
	HelicopterState h;
	h.order       = 77;
	h.height_step = 200;
	h.spin        = std::nanf("");
	h.height      = -5;
	h.climb       = 1e9f;
	h.rotor       = 400;
	CheckHelicopterState(h);
	EXPECT_EQ(h.order, HELI_ENGINES_OFF);
	EXPECT_EQ(h.height_step, 0);
	EXPECT_EQ(h.spin, 0);
	EXPECT_EQ(h.height, 0);
	EXPECT_EQ(h.climb, 0);
	EXPECT_EQ(h.rotor, 0);
	h.order  = HELI_FLYING;
	h.height = 130;
	h.climb  = -30;
	CheckHelicopterState(h);
	EXPECT_EQ(h.height, 130);
	EXPECT_EQ(h.climb, -30);
}


TEST(Helicopter, OthersAreOnTheGround)
{
	SOLDIERTYPE s{};
	s.ubBodyType = REGMALE;
	EXPECT_TRUE(HelicopterIsParked(s));
	EXPECT_TRUE(HelicopterOnGround(s));
	EXPECT_TRUE(HasGroundFootprint(s));
	EXPECT_TRUE(HelicopterMayTurn(s));
	EXPECT_FALSE(HelicopterDrawnInAir(s));
	EXPECT_EQ(HelicopterHeightUnits(s), 0);
	s.ubBodyType = AH64D;
	EXPECT_TRUE(HelicopterIsParked(s));
	s.helicopter.order = HELI_ENGINES_ON;
	EXPECT_FALSE(HelicopterIsParked(s));
	EXPECT_TRUE(HelicopterOnGround(s));
	s.helicopter.height = 100;
	EXPECT_FALSE(HelicopterOnGround(s));
	EXPECT_NEAR(HelicopterHeightUnits(s), 512, 1); // 50 pixels a storey of 256 units
}

#endif
