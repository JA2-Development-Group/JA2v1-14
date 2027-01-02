#ifndef ANIMATION_DATA_H_
#define ANIMATION_DATA_H_

#include "JA2Types.h"

#include <string_theory/string>

#include <functional>
#include <vector>

struct DB_STRUCTURE;
struct ETRLEObject;
struct WeaponClassAnimationModel;
struct ZStripInfo;


// DEFINES FOR ANIMATION PROFILES
#define TILE_FLAG_FEET			0x0001
#define TILE_FLAG_MID			0x0002
#define TILE_FLAG_HEAD			0x0004
#define TILE_FLAG_CANMOVE		0x0008
#define TILE_FLAG_NORTH_HALF		0x0010
#define TILE_FLAG_SOUTH_HALF		0x0020
#define TILE_FLAG_WEST_HALF		0x0040
#define TILE_FLAG_EAST_HALF		0x0080
#define TILE_FLAG_TOP_HALF		0x0100
#define TILE_FLAG_BOTTOM_HALF		0x0200

#define ANIM_DATA_FLAG_NOFRAMES	0x01


// BODY TYPES
// RGM = Regular Male
// (RG) = Body desc ( Regular - RG, Short Stocky ( SS ), etc
// (M) = Sex, Male, female
#define IS_MERC_BODY_TYPE(p)		((p)->ubBodyType <= REGFEMALE)
#define IS_CIV_BODY_TYPE(p)		(FATCIV <= (p)->ubBodyType && (p)->ubBodyType <= CRIPPLECIV)

#define NUMSOLDIERBODYTYPES		4

enum SoldierBodyType
{
	BODY_RANDOM = -1,
	REGMALE = 0,
	BIGMALE,
	STOCKYMALE,
	REGFEMALE,
	ADULTFEMALEMONSTER,
	AM_MONSTER,
	YAF_MONSTER,
	YAM_MONSTER,
	LARVAE_MONSTER,
	INFANT_MONSTER,
	QUEENMONSTER,
	FATCIV,
	MANCIV,
	MINICIV,
	DRESSCIV,
	HATKIDCIV,
	KIDCIV,
	CRIPPLECIV,

	COW,
	CROW,
	BLOODCAT,

	ROBOTNOWEAPON,

	HUMVEE,
	TANK_NW,
	TANK_NE,
	ELDORADO,
	ICECREAMTRUCK,
	JEEP,
	HELICOPTERBODY, // Skyrider's helicopter in tactical (anims/vehicles/heli.sti)
	TANK_PLAYER,    // the player's tank (docs/tank-rotating-hull-plan.md); maps store body numbers: append new ones
	CHOPPER_M,      // the chopper motorbike with its male rider (anims/vehicles/chopper_m_rot.png, 32 directions)
	TANK_PLAYER2,   // the player's second tank (docs/four-tanks-plan.md), its look from vehicles.json
	TANK_PLAYER3,   // ... third
	TANK_PLAYER4,   // ... fourth
	HEAVYGUNNER,    // the heavy minigunner (docs/heavy-gunner-engine-plan.md), as a big male but its own pictures
	M1025,          // the M1025, the 3D Hummer beside the classic one (docs/m1025-separate-vehicle-plan.md)
	TANK_PLAYER5,   // the player's fifth tank, the M109A6 howitzer (docs/m109a6-paladin-pipeline-plan.md, E1)
	TANK_PLAYER6,   // ... sixth, the 2S19 Msta-S howitzer (docs/2s19-msta-pipeline-plan.md, E1)
	TIGR_M,         // the AMN 233114 Tigr-M, a 3D car as the M1025 (docs/tigr-m-pipeline-plan.md, E1)
	M923A2,         // the M923A2 cargo truck, a 3D model without a turret (docs/m923a2-pipeline-plan.md, E1)
	URAL4320,       // the Ural-4320 truck, the same kind (docs/ural-4320-pipeline-plan.md, E1)
	AH64D,          // the AH-64D Apache Longbow, a helicopter (docs/ah-64d-apache-pipeline-plan.md, G1)
	MI24V,          // the Mil Mi-24V Hind-E, the same kind (docs/mi-24v-hind-e-pipeline-plan.md, G1)
	MH47E,          // the MH-47E Chinook, the same kind, two main rotors (docs/mh-47e-chinook-pipeline-plan.md, G1)
	MI26,           // the Mil Mi-26 Halo, the same kind, the largest (docs/mi-26-halo-pipeline-plan.md, G1)
	SU24M,          // the Sukhoi Su-24M Fencer-D, an aeroplane (docs/su-24m-fencer-pipeline-plan.md, G1)

	TOTALBODYTYPES
};

// A car drawn from a 3D model with a roof turret: the M1025, the Tigr-M (docs/tigr-m-pipeline-plan.md)
inline bool IsModelCarBody(UINT8 const body)
{
	return body == M1025 || body == TIGR_M;
}

// A truck drawn from a 3D model (docs/ural-4320-pipeline-plan.md)
inline bool IsModelTruckBody(UINT8 const body)
{
	return body == M923A2 || body == URAL4320;
}

// An aeroplane drawn from a 3D model (docs/su-24m-fencer-pipeline-plan.md, Aeroplane.h)
inline bool IsModelAeroplaneBody(UINT8 const body)
{
	return body == SU24M;
}

// An aircraft drawn from a 3D model, with its own engines, rotors and flight height
// (docs/ah-64d-apache-pipeline-plan.md): a helicopter, or an aeroplane, which follows
// the helicopters' rules but where Aeroplane.h says otherwise; Skyrider's
// HELICOPTERBODY is none
inline bool IsModelHelicopterBody(UINT8 const body)
{
	return body == AH64D || body == MI24V || body == MH47E || body == MI26 || IsModelAeroplaneBody(body);
}

// Any vehicle but a tank drawn from a 3D model: the cars, the trucks and the
// helicopters above; a truck has no turret and not the Hummers' roles
// (docs/m923a2-pipeline-plan.md)
inline bool IsModelVehicleBody(UINT8 const body)
{
	return IsModelCarBody(body) || IsModelTruckBody(body) || IsModelHelicopterBody(body);
}

// The classic Hummer's body or one of the 3D cars', which follow its rules
// (docs/m1025-separate-vehicle-plan.md)
inline bool IsHummerBody(UINT8 const body)
{
	return body == HUMVEE || IsModelCarBody(body);
}

// The body of a player's tank (docs/four-tanks-plan.md: each tank its own)
inline bool IsPlayerTankBody(UINT8 const body)
{
	return body == TANK_PLAYER || body == TANK_PLAYER2 || body == TANK_PLAYER3 || body == TANK_PLAYER4 ||
		body == TANK_PLAYER5 || body == TANK_PLAYER6;
}


// This enumeration defines the graphic image file per animation

// RGM = Regular Male
// (RG) = Body desc ( Regular - RG, Short Stocky ( SS ), etc
// (M) = Sex, Male, female
enum AnimationSurfaceTypes
{
	RGMBASICWALKING = 0,
	RGMSTANDING,
	RGMCROUCHING,
	RGMSNEAKING,
	RGMRUNNING,
	RGMPRONE,
	RGMSTANDAIM,
	RGMHITHARD,
	RGMHITSTAND,
	RGMHITHARDBLOOD,
	RGMCROUCHAIM,
	RGMHITFALLBACK,
	RGMROLLOVER,
	RGMCLIMBROOF,
	RGMFALL,
	RGMFALLF,
	RGMHITCROUCH,
	RGMHITPRONE,
	RGMHOPFENCE,
	RGMPUNCH,
	RGMNOTHING_STD,
	RGMNOTHING_WALK,
	RGMNOTHING_RUN,
	RGMNOTHING_SWAT,
	RGMNOTHING_CROUCH,
	RGMHANDGUN_S_SHOT,
	RGMHANDGUN_C_SHOT,
	RGMHANDGUN_PRONE,
	RGMDIE_JFK,
	RGMOPEN,
	RGMPICKUP,
	RGMSTAB,
	RGMSLICE,
	RGMCSTAB,
	RGMMEDIC,
	RGMDODGE,
	RGMSTANDDWALAIM,
	RGMRAISE,
	RGMTHROW,
	RGMLOB,
	RGMKICKDOOR,
	RGMRHIT,
	RGM_SQUISH,
	RGM_LOOK,
	RGM_PULL,
	RGM_SPIT,
	RGMWATER_R_WALK,
	RGMWATER_R_STD,
	RGMWATER_N_WALK,
	RGMWATER_N_STD,
	RGMWATER_DIE,
	RGMWATER_N_AIM,
	RGMWATER_R_AIM,
	RGMWATER_DBLSHT,
	RGMWATER_TRANS,
	RGMDEEPWATER_TRED,
	RGMDEEPWATER_SWIM,
	RGMDEEPWATER_DIE,
	RGMMCLIMB,
	RGMHELIDROP,
	RGMLOWKICK,
	RGMNPUNCH,
	RGMSPINKICK,
	RGMSLEEP,
	RGMSHOOT_LOW,
	RGMCDBLSHOT,
	RGMHURTSTANDINGN,
	RGMHURTSTANDINGR,
	RGMHURTWALKINGN,
	RGMHURTWALKINGR,
	RGMHURTTRANS,
	RGMTHROWKNIFE,
	RGMBREATHKNIFE,
	RGMPISTOLBREATH,
	RGMCOWER,
	RGMROCKET,
	RGMMORTAR,
	RGMSIDESTEP,
	RGMDBLBREATH,
	RGMPUNCHLOW,
	RGMPISTOLSHOOTLOW,
	RGMWATERTHROW,
	RGMRADIO,
	RGMCRRADIO,
	RGMBURN,
	RGMDWPRONE,
	RGMDRUNK,
	RGMPISTOLDRUNK,
	RGMCROWBAR,
	RGMJUMPOVER,

	BGMWALKING,
	BGMSTANDING,
	BGMCROUCHING,
	BGMSNEAKING,
	BGMRUNNING,
	BGMPRONE,
	BGMSTANDAIM,
	BGMHITHARD,
	BGMHITSTAND,
	BGMHITHARDBLOOD,
	BGMCROUCHAIM,
	BGMHITFALLBACK,
	BGMROLLOVER,
	BGMCLIMBROOF,
	BGMFALL,
	BGMFALLF,
	BGMHITCROUCH,
	BGMHITPRONE,
	BGMHOPFENCE,
	BGMPUNCH,
	BGMNOTHING_STD,
	BGMNOTHING_WALK,
	BGMNOTHING_RUN,
	BGMNOTHING_SWAT,
	BGMNOTHING_CROUCH,
	BGMHANDGUN_S_SHOT,
	BGMHANDGUN_C_SHOT,
	BGMHANDGUN_PRONE,
	BGMDIE_JFK,
	BGMOPEN,
	BGMPICKUP,
	BGMSTAB,
	BGMSLICE,
	BGMCSTAB,
	BGMMEDIC,
	BGMDODGE,
	BGMSTANDDWALAIM,
	BGMRAISE,
	BGMTHROW,
	BGMLOB,
	BGMKICKDOOR,
	BGMRHIT,
	BGMSTANDAIM2,
	BGMFLEX,
	BGMSTRECH,
	BGMSHOEDUST,
	BGMHEADTURN,
	BGMWATER_R_WALK,
	BGMWATER_R_STD,
	BGMWATER_N_WALK,
	BGMWATER_N_STD,
	BGMWATER_DIE,
	BGMWATER_N_AIM,
	BGMWATER_R_AIM,
	BGMWATER_DBLSHT,
	BGMWATER_TRANS,
	BGMDEEPWATER_TRED,
	BGMDEEPWATER_SWIM,
	BGMDEEPWATER_DIE,
	BGMHELIDROP,
	BGMSLEEP,
	BGMSHOOT_LOW,
	BGMTHREATENSTAND,
	BGMCDBLSHOT,
	BGMHURTSTANDINGN,
	BGMHURTSTANDINGR,
	BGMHURTWALKINGN,
	BGMHURTWALKINGR,
	BGMHURTTRANS,
	BGMTHROWKNIFE,
	BGMBREATHKNIFE,
	BGMPISTOLBREATH,
	BGMCOWER,
	BGMRAISE2,
	BGMROCKET,
	BGMMORTAR,
	BGMSIDESTEP,
	BGMDBLBREATH,
	BGMPUNCHLOW,
	BGMPISTOLSHOOTLOW,
	BGMWATERTHROW,
	BGMWALK2,
	BGMRUN2,
	BGMIDLENECK,
	BGMCROUCHTRANS,
	BGMRADIO,
	BGMCRRADIO,
	BGMDWPRONE,
	BGMDRUNK,
	BGMPISTOLDRUNK,
	BGMCROWBAR,
	BGMJUMPOVER,


	RGFWALKING,
	RGFSTANDING,
	RGFCROUCHING,
	RGFSNEAKING,
	RGFRUNNING,
	RGFPRONE,
	RGFSTANDAIM,
	RGFHITHARD,
	RGFHITSTAND,
	RGFHITHARDBLOOD,
	RGFCROUCHAIM,
	RGFHITFALLBACK,
	RGFROLLOVER,
	RGFCLIMBROOF,
	RGFFALL,
	RGFFALLF,
	RGFHITCROUCH,
	RGFHITPRONE,
	RGFHOPFENCE,
	RGFPUNCH,
	RGFNOTHING_STD,
	RGFNOTHING_WALK,
	RGFNOTHING_RUN,
	RGFNOTHING_SWAT,
	RGFNOTHING_CROUCH,
	RGFHANDGUN_S_SHOT,
	RGFHANDGUN_C_SHOT,
	RGFHANDGUN_PRONE,
	RGFDIE_JFK,
	RGFOPEN,
	RGFPICKUP,
	RGFSTAB,
	RGFSLICE,
	RGFCSTAB,
	RGFMEDIC,
	RGFDODGE,
	RGFSTANDDWALAIM,
	RGFRAISE,
	RGFTHROW,
	RGFLOB,
	RGFKICKDOOR,
	RGFRHIT,
	RGFCLEAN,
	RGFKICKSN,
	RGFALOOK,
	RGFWIPE,
	RGFWATER_R_WALK,
	RGFWATER_R_STD,
	RGFWATER_N_WALK,
	RGFWATER_N_STD,
	RGFWATER_DIE,
	RGFWATER_N_AIM,
	RGFWATER_R_AIM,
	RGFWATER_DBLSHT,
	RGFWATER_TRANS,
	RGFDEEPWATER_TRED,
	RGFDEEPWATER_SWIM,
	RGFDEEPWATER_DIE,
	RGFHELIDROP,
	RGFSLEEP,
	RGFSHOOT_LOW,
	RGFCDBLSHOT,
	RGFHURTSTANDINGN,
	RGFHURTSTANDINGR,
	RGFHURTWALKINGN,
	RGFHURTWALKINGR,
	RGFHURTTRANS,
	RGFTHROWKNIFE,
	RGFBREATHKNIFE,
	RGFPISTOLBREATH,
	RGFCOWER,
	RGFROCKET,
	RGFMORTAR,
	RGFSIDESTEP,
	RGFDBLBREATH,
	RGFPUNCHLOW,
	RGFPISTOLSHOOTLOW,
	RGFWATERTHROW,
	RGFRADIO,
	RGFCRRADIO,
	RGFSLAP,
	RGFDWPRONE,
	RGFDRUNK,
	RGFPISTOLDRUNK,
	RGFCROWBAR,
	RGFJUMPOVER,

	AFMONSTERSTANDING,
	AFMONSTERWALKING,
	AFMONSTERATTACK,
	AFMONSTERCLOSEATTACK,
	AFMONSTERSPITATTACK,
	AFMONSTEREATING,
	AFMONSTERDIE,
	AFMUP,
	AFMJUMP,
	AFMMELT,

	LVBREATH,
	LVDIE,
	LVWALK,

	IBREATH,
	IWALK,
	IDIE,
	IEAT,
	IATTACK,

	QUEENMONSTERSTANDING,
	QUEENMONSTERREADY,
	QUEENMONSTERSPIT_SW,
	QUEENMONSTERSPIT_E,
	QUEENMONSTERSPIT_NE,
	QUEENMONSTERSPIT_S,
	QUEENMONSTERSPIT_SE,
	QUEENMONSTERDEATH,
	QUEENMONSTERSWIPE,

	FATMANSTANDING,
	FATMANWALKING,
	FATMANRUNNING,
	FATMANDIE,
	FATMANASS,
	FATMANACT,
	FATMANCOWER,
	FATMANDIE2,
	FATMANCOWERHIT,

	MANCIVSTANDING,
	MANCIVWALKING,
	MANCIVRUNNING,
	MANCIVDIE,
	MANCIVACT,
	MANCIVCOWER,
	MANCIVDIE2,
	MANCIVSMACKED,
	MANCIVPUNCH,
	MANCIVCOWERHIT,

	MINICIVSTANDING,
	MINICIVWALKING,
	MINICIVRUNNING,
	MINICIVDIE,
	MINISTOCKING,
	MINIACT,
	MINICOWER,
	MINIDIE2,
	MINICOWERHIT,

	DRESSCIVSTANDING,
	DRESSCIVWALKING,
	DRESSCIVRUNNING,
	DRESSCIVDIE,
	DRESSCIVACT,
	DRESSCIVCOWER,
	DRESSCIVDIE2,
	DRESSCIVCOWERHIT,

	HATKIDCIVSTANDING,
	HATKIDCIVWALKING,
	HATKIDCIVRUNNING,
	HATKIDCIVDIE,
	HATKIDCIVJFK,
	HATKIDCIVYOYO,
	HATKIDCIVACT,
	HATKIDCIVCOWER,
	HATKIDCIVDIE2,
	HATKIDCIVCOWERHIT,
	HATKIDCIVSKIP,

	KIDCIVSTANDING,
	KIDCIVWALKING,
	KIDCIVRUNNING,
	KIDCIVDIE,
	KIDCIVJFK,
	KIDCIVARMPIT,
	KIDCIVACT,
	KIDCIVCOWER,
	KIDCIVDIE2,
	KIDCIVCOWERHIT,
	KIDCIVSKIP,

	CRIPCIVSTANDING,
	CRIPCIVWALKING,
	CRIPCIVRUNNING,
	CRIPCIVBEG,
	CRIPCIVDIE,
	CRIPCIVDIE2,
	CRIPCIVKICK,

	COWSTANDING,
	COWWALKING,
	COWDIE,
	COWEAT,

	CROWWALKING,
	CROWFLYING,
	CROWEATING,
	CROWDYING,

	CATBREATH,
	CATWALK,
	CATRUN,
	CATREADY,
	CATHIT,
	CATDIE,
	CATSWIPE,
	CATBITE,

	ROBOTNWBREATH,
	ROBOTNWWALK,
	ROBOTNWHIT,
	ROBOTNWDIE,
	ROBOTNWSHOOT,

	HUMVEE_BASIC,
	HUMVEE_DIE,

	TANKNW_READY,
	TANKNW_SHOOT,
	TANKNW_DIE,

	TANKNE_READY,
	TANKNE_SHOOT,
	TANKNE_DIE,

	ELDORADO_BASIC,
	ELDORADO_DIE,

	ICECREAMTRUCK_BASIC,
	ICECREAMTRUCK_DIE,

	JEEP_BASIC,
	JEEP_DIE,

	BODYEXPLODE,

	// Added for the Infobox.sti merc preview picture (Interface_Items.cc,
	// gMercPreviewFrames) -- female "short weapon" pose, not previously
	// registered under any name. Appended at the very end (rather than
	// alongside the other RGF* entries) so no existing animation surface
	// index shifts.
	RGFHANDGUN_1H,

	// Skyrider's helicopter standing in tactical (8 directions, no frames)
	HELICOPTER_BASIC,

	// Throw and rocket launcher from the crouched position, first aid in the
	// prone position (docs/additional-animations-plan.md)
	RGMCROUCHTHROW,
	RGMCROUCHROCKET,
	RGMPRONEMEDIC,
	BGMCROUCHTHROW,
	BGMCROUCHROCKET,
	BGMPRONEMEDIC,
	RGFCROUCHTHROW,
	RGFCROUCHROCKET,
	RGFPRONEMEDIC,

	// The player's tank (docs/tank-rotating-hull-plan.md, stage 1: still the
	// TNK2_* files)
	TANKPL_READY,
	TANKPL_SHOOT,
	TANKPL_DIE,
	// its turret, drawn over the hull (docs/tank-hull-and-turret-layers-plan.md)
	TANKPL_TURRET,
	// the player's Hummer's roof turret over HUMVEE_BASIC, if the file exists
	// (docs/hummer-turret-plan.md)
	HUMVEE_TURRET,
	// the classic player's tank with its hull on the world's east-west axis
	// (the TANK_NW files, docs/tank-two-axis-driving-plan.md)
	TANKPL_READY_NW,
	TANKPL_SHOOT_NW,
	TANKPL_DIE_NW,
	// the chopper motorbike with its male rider: 32 directions, turns while
	// driving like the player's tank
	CHOPPER_M_BASIC,
	// the throw from the prone position (docs/additional-animations-plan.md,
	// stage 5): a full colour PNG with a colour mask, made in Blender
	RGMPRONETHROW,
	// the player's second tank (docs/four-tanks-plan.md): as TANKPL_*, its
	// hull and turret files from vehicles.json, or the classic ones
	TANKPL2_READY,
	TANKPL2_SHOOT,
	TANKPL2_DIE,
	TANKPL2_TURRET,
	TANKPL2_READY_NW,
	TANKPL2_SHOOT_NW,
	TANKPL2_DIE_NW,
	// the third and fourth tanks, the same
	TANKPL3_READY,
	TANKPL3_SHOOT,
	TANKPL3_DIE,
	TANKPL3_TURRET,
	TANKPL3_READY_NW,
	TANKPL3_SHOOT_NW,
	TANKPL3_DIE_NW,
	TANKPL4_READY,
	TANKPL4_SHOOT,
	TANKPL4_DIE,
	TANKPL4_TURRET,
	TANKPL4_READY_NW,
	TANKPL4_SHOOT_NW,
	TANKPL4_DIE_NW,
	// the heavy minigunner (docs/heavy-gunner-engine-plan.md): standing, walking,
	// firing; the size folder from game.json heavy_gunner "graphics"
	HG_IDLE,
	HG_WALK,
	HG_FIRE,
	// the M1025, the 3D Hummer (docs/m1025-separate-vehicle-plan.md): its hull
	// and roof turret (32 directions, layers as the tanks'), its burnt wreck while
	// it dies (8 directions, the corpse M1025_DEAD's picture,
	// docs/hummer-wreck-plan.md)
	M1025_BASIC,
	M1025_TURRET,
	M1025_DIE,
	// the new tanks' burnt wrecks while they die (8 directions, their corpses'
	// pictures from vehicles.json tank "wreck", docs/tank-wrecks-plan.md)
	T55_DIE,
	M1A2_DIE,
	T90_DIE,
	M109_DIE,
	MSTA_DIE,
	// the player's fifth tank, the M109A6 (docs/m109a6-paladin-pipeline-plan.md, E1)
	TANKPL5_READY,
	TANKPL5_SHOOT,
	TANKPL5_DIE,
	TANKPL5_TURRET,
	TANKPL5_READY_NW,
	TANKPL5_SHOOT_NW,
	TANKPL5_DIE_NW,
	// ... sixth, the 2S19 Msta-S (docs/2s19-msta-pipeline-plan.md, E1)
	TANKPL6_READY,
	TANKPL6_SHOOT,
	TANKPL6_DIE,
	TANKPL6_TURRET,
	TANKPL6_READY_NW,
	TANKPL6_SHOOT_NW,
	TANKPL6_DIE_NW,
	// the Tigr-M's hull and roof turret (32 directions, docs/tigr-m-pipeline-plan.md, E1)
	TIGR_BASIC,
	TIGR_TURRET,
	TIGR_DIE, // its burnt wreck while it dies (8 directions, the corpse TIGR_DEAD's picture, E2)
	// the M923A2 truck's hull (32 directions, no turret; docs/m923a2-pipeline-plan.md, E1)
	M923_BASIC,
	M923_DIE, // its burnt wreck while it dies (8 directions, the corpse M923_DEAD's picture, E3)
	// the Ural-4320's hull (the same; docs/ural-4320-pipeline-plan.md, E1)
	URAL_BASIC,
	URAL_DIE, // its burnt wreck while it dies (8 directions, the corpse URAL_DEAD's picture, E2)
	// the AH-64D's hull and the gun under its nose, drawn below the hull (32
	// directions; its rotors and missiles by the hull's file name;
	// docs/ah-64d-apache-pipeline-plan.md, G1)
	AH64_BASIC,
	AH64_GUN,
	AH64_DIE, // its burnt wreck while it dies (8 directions, the corpse AH64_DEAD's picture, G8)
	// the Mi-24V's, the same (docs/mi-24v-hind-e-pipeline-plan.md, G1)
	MI24_BASIC,
	MI24_GUN,
	MI24_DIE,
	// the MH-47E's: no gun under its nose, two in its side windows (docs/mh-47e-chinook-pipeline-plan.md, G1)
	MH47_BASIC,
	MH47_GUN_L,
	MH47_GUN_R,
	MH47_DIE,
	// the Mi-26's: unarmed (docs/mi-26-halo-pipeline-plan.md, G1)
	MI26_BASIC,
	MI26_DIE,
	// the Su-24M's (docs/su-24m-fencer-pipeline-plan.md, G1)
	SU24_BASIC,
	SU24_DIE,

	NUMANIMATIONSURFACETYPES
};

// The animation files of the weapon classes (weapon-class-animations.json,
// docs/weapon-class-animations-plan.md) are additional surfaces after the
// built-in ones: NUMANIMATIONSURFACETYPES .. NUM_ANIMATION_SURFACES - 1.
#define MAX_WEAPON_CLASS_ANIMATION_SURFACES 512
#define NUM_ANIMATION_SURFACES (NUMANIMATIONSURFACETYPES + MAX_WEAPON_CLASS_ANIMATION_SURFACES)

// Enumerations for struct data
enum
{
	S_STRUCT,
	C_STRUCT,
	P_STRUCT,
	F_STRUCT,
	FB_STRUCT,
	DEFAULT_STRUCT,
	NUM_STRUCT_IDS,
	NO_STRUCT = 120,
};

// Struct for animation 'surface' information
// (not const: the weapon class surfaces are copies of their base surfaces with
// another file, made at start)
struct AnimationSurfaceType
{
	UINT16       ubName;
	char         Filename[50];
	CHAR8        bStructDataType;
	UINT8        ubFlags;
	UINT32       uiNumDirections; // a vehicle's: from the file, once loaded
	UINT32       uiNumFramesPerDir;
	HVOBJECT     hVideoObject;
	INT16        bUsageCount; // soldiers holding the surface (was INT8: up to 127)
	INT8         bProfile;
};


extern AnimationSurfaceType gAnimSurfaceDatabase[NUM_ANIMATION_SURFACES];

// docs/weapon-class-animations-plan.md, stage 1: makes the surfaces of the class
// files, a copy of the base surface (structure data, flags, directions,
// profile) with the class file, for every built-in surface of the base file.
// isUsable(base surface, class file, extra frames): the class file exists, loads
// and has the frames of the base file (A8) plus the extra frames per direction
// (docs/dual-burst-simultaneous-plan.md, D2); a file that isn't is logged and
// not used (A5).
void InitWeaponClassAnimationSurfaces(std::vector<WeaponClassAnimationModel> const& classes,
	std::function<bool(UINT16 base_surface, char const* file, UINT8 extra_frames)> const& isUsable);
// The surface for a character holding a weapon of this type (GUN_*): the class
// file of the surface, or the surface itself.
UINT16 WeaponClassAnimationSurface(UINT16 surface, UINT8 weapon_type);
// The built-in surface a weapon class surface replaces, or the surface itself:
// what the special cases of the built-in surfaces are keyed by.
UINT16 BaseAnimationSurface(UINT16 surface);
// The number of weapon class surfaces made by InitWeaponClassAnimationSurfaces().
UINT16 NumWeaponClassAnimationSurfaces();
// The frames per direction a weapon class surface has after its base file's
// ones (the pair frames of a dual burst), 0 for any other surface.
UINT8 AnimationSurfaceExtraFrames(UINT16 surface);

// docs/bullet-muzzle-start-plan.md: where the bullet leaves the weapon drawn in
// a frame, in screen pixels relative to the frame's anchor (as the frame offsets).
struct MuzzlePoint
{
	INT16 x;
	INT16 y;
	bool  valid; // false: no weapon in the frame
};
// <name>.muzzle.json of an animation file with frames_per_dir frames in each of
// its directions, frames in all: one point per frame (null: none). A
// std::runtime_error if the file doesn't fit.
std::vector<MuzzlePoint> ParseMuzzlePoints(char const* json, UINT32 frames_per_dir, UINT32 frames);
// <name>.muzzle.json for the animation file <name>.sti
ST::string MuzzleFileName(char const* animation_file);
// The muzzle of frame (the frame index in the file, as usAniFrame) of a loaded
// surface; false if it has none (no muzzle file, a frame without a weapon, or
// game.json bullet_from_muzzle 0 when the surface was loaded).
bool GetAnimationMuzzle(UINT16 surface, UINT16 frame, INT16& x, INT16& y);

// docs/tank-hull-and-turret-layers-plan.md: a tank drawn as two layers, the
// hull (the body's own surfaces) and a turret over it, 32 directions each.
struct TurretOffset
{
	INT16 x;
	INT16 y;
};
// The turret surface drawn over a hull surface, INVALID_ANIMATION_SURFACE if it
// has none (a tank's shot and wreck are still whole pictures).
UINT16 TankTurretSurface(UINT16 hull_surface);
// A hull with layers of its own (shadow, running gear, lamps) but no turret:
// the 3D trucks' (docs/m923a2-pipeline-plan.md, E1; docs/ural-4320-pipeline-plan.md).
bool IsTurretlessHull(UINT16 hull_surface);
// The turret surface drawn over this soldier's hull surface: the tank's for the
// player's tank, the Hummer's roof turret for the player's Hummer
// (docs/hummer-turret-plan.md, H5), a helicopter's gun under its nose (drawn
// below the hull, docs/ah-64d-apache-pipeline-plan.md, G1);
// INVALID_ANIMATION_SURFACE for others.
UINT16 VehicleTurretSurface(SOLDIERTYPE const&, UINT16 hull_surface);

// docs/tank-two-axis-driving-plan.md: the classic player's tank (vehicles.json
// tank graphics "classic") drives only along the world's straight directions, its
// hull lying north-south (the TANK_NE pictures) or east-west (TANK_NW's)
enum { TANK_HULL_NS = 0, TANK_HULL_EW = 1, TANK_HULL_NONE = 255 };
bool IsTwoAxisTank(SOLDIERTYPE const&);
// the hull axis of a step in this direction (TANK_HULL_NONE: a diagonal)
UINT8 TankHullAxisOf(UINT8 direction);
// the surface for the tank's hull axis
UINT16 TankHullAxisSurface(SOLDIERTYPE const&, UINT16 surface);
// the structure (footprint) of a hull axis of the classic tank with this body
STRUCTURE_FILE_REF const* TankHullAxisStructure(UINT8 body, UINT8 axis);
// The direction the turret is drawn in: its own (HasVehicleTurret()), else
// the hull's.
UINT8 VehicleTurretDirection(SOLDIERTYPE const&);
// The turret frame for a direction in 32 steps (ubHiResDirection), in the order
// of the 32 direction vehicle files (as ExtOneCDirection()).
UINT16 TankTurretFrame(UINT8 hires_direction);
// <name>.offsets.json for the turret file <name>.sti
ST::string TurretOffsetsFileName(char const* turret_file);
// The turret's offset per hull frame, { "offsets": [ [x, y], ... ] }, in
// screen pixels added to the turret frame's own offsets; std::runtime_error if
// the file doesn't fit.
std::vector<TurretOffset> ParseTurretOffsets(char const* json, UINT32 hull_frames);
// The barrel's end from the tank's middle in world units, the optional
// "muzzle_reach" of the same file (art drawn bigger than the game's size,
// docs/blender-render-settings.md, section 8); TANK_MUZZLE_REACH without it,
// std::runtime_error if out of range.
INT16 ParseTurretMuzzleReach(char const* json);
// The turret's video object, loaded at the first call (with its offsets) and
// kept until the animation system shuts down; NULL if it can't be loaded.
SGPVObject* GetTankTurretObject(UINT16 turret_surface);
// The turret's offset for a hull frame; 0, 0 without an offsets file.
void GetTankTurretOffset(UINT16 turret_surface, UINT16 hull_frame, INT16& x, INT16& y);
// docs/tank-night-darkening.md: whether an hour (0-23) lies in the night from
// from_hour to to_hour (to_hour itself not; across midnight when from_hour >
// to_hour; never when they are equal).
bool IsNightHour(UINT32 hour, UINT8 from_hour, UINT8 to_hour);
// How bright the player's layered tank is drawn now, to its pictures'
// original colours: game.json tank_brightness night in tank_night_darkening's
// clock night, else its day (with the mode "light" the ground's light on top);
// 1 for anything else.
double TankBrightness(SOLDIERTYPE const&, UINT16 hull_surface);
// the brightness at that hour of the clock's night rule: a vehicle's own day /
// night value, 0 for game.json tank_brightness's
double VehicleBrightnessAt(UINT32 hour, double day, double night);

// A vehicle but a tank drawn from a 3D model: the M1025 (docs/m1025-separate-vehicle-plan.md,
// docs/hummer-3d-pipeline-plan.md), the Tigr-M (docs/tigr-m-pipeline-plan.md) or the M923A2
// truck (docs/m923a2-pipeline-plan.md), drawn as the layered tanks by day and night; its wreck's brightness by the hour as the live one's (1 for any
// other corpse, docs/hummer-wreck-plan.md).
bool IsModelVehicle(SOLDIERTYPE const&);
double CorpseBrightness(UINT8 corpse_type);

// docs/tank-wrecks-plan.md: the new tank's wreck while it dies (INVALID_ANIMATION_SURFACE:
// none), and its vehicles.json "wreck" set for that body (the classic wreck without one)
UINT16 TankWreckDieSurface(UINT8 body);
struct TankLook;
void SetTankWreck(UINT8 body, TankLook const* look);
// Whether the player's layered tank takes its tile's light as the ground does
// (game.json tank_night_darkening mode "light"), not the characters' rule
// (always lighter than the scene).
bool TankShadedByMapLight(SOLDIERTYPE const&, UINT16 hull_surface);
// A character's shade level from its tile's (the low 4 bits the light, the
// rest flags): as the tile's when shaded by the map's light, else 2 lighter,
// never darker than DEFAULT_SHADE_LEVEL (the game's rule for characters).
UINT8 CharacterShadeLevel(UINT8 tile_shade_level, bool map_light);
// The barrel's end of the turret from the tank's middle in world units: the
// offsets file's "muzzle_reach", else TANK_MUZZLE_REACH (also for a turret
// not loaded or INVALID_ANIMATION_SURFACE).
INT16 GetTankMuzzleReach(UINT16 turret_surface);
// <name>_fla.sti (the cannon) or <name>_mgf.sti (the machine gun) for the
// turret file <name>.sti: the muzzle flash, 32 directions x N frames on the
// turret's canvas
ST::string TurretFlashFileName(char const* turret_file, bool machine_gun);
// how long each frame of a flash shows, unless the flash PNG gives its own
// durations (docs/tank-flash-frame-durations-plan.md)
constexpr UINT32 TURRET_FLASH_CANNON_MS = 60;
// the barrel's end of the player's tank: about 47 world units from its middle
// in every direction (fitted to the 32 frames of TNK2_ROT / TANK_ROT); its
// shell's smoke trail starts there (docs/tank-firing-while-moving-plan.md);
// a turret drawn bigger gives its own in its offsets file (muzzle_reach)
constexpr INT16 TANK_MUZZLE_REACH = 47;
// the widest frame of a turret layer (flash, recoil, rotor): 63 z-strips of 20 pixels
// (ZStripInfo), one left for a frame not starting on a strip's edge
constexpr UINT16 MAX_TANK_LAYER_FRAME_WIDTH = 63 * 20 - 20;

// An aeroplane's films of its take-off (docs/su-24m-fencer-pipeline-plan.md, stage G2), <hull>_swp_hul
// and so on: 4 directions (north, east, south, west) x the film's steps, the weapons and their
// shadows x 4 weapons. Only drawn over everything: they have no z-strips.
enum class TakeOffFilm : UINT8
{
	SWEEP_HULL, SWEEP_PARTS, SWEEP_WEAPONS, SWEEP_HULL_SHADOW, SWEEP_PARTS_SHADOW, SWEEP_WEAPONS_SHADOW,
	RUN_WHEELS,
	NOSE_PARTS, NOSE_WEAPONS, NOSE_PARTS_SHADOW, NOSE_WEAPONS_SHADOW, NOSE_LAMPS,
	GEAR_HULL, GEAR_PARTS, GEAR_WEAPONS, GEAR_HULL_SHADOW, GEAR_PARTS_SHADOW, GEAR_WEAPONS_SHADOW,
	FLAME_IGNITES, FLAME_BURNS, FLAME_NOSE, FLAME_CLIMBS,
	OF_TAKE_OFF,
	// the landing (G6) shows them backwards, without the afterburners but with the small flame
	FLAME_IDLE_NOSE = OF_TAKE_OFF, FLAME_IDLE_CLIMB,
	NUM
};
// A film drawn only over everything, without z-strips: exactly so many frames. NULL (the log says
// why): it can't be used. For the hull of this surface, <hull><suffix>; or this very file
SGPVObject* LoadVehicleFilm(UINT16 hull_surface, char const* suffix, UINT32 frames);
SGPVObject* LoadVehicleFilm(ST::string const& file, UINT32 frames);
void        LoadTakeOffFilm(UINT16 hull_surface, TakeOffFilm);
SGPVObject* GetTakeOffFilm(TakeOffFilm); // NULL: not loaded
void        UnloadTakeOffFilms();
constexpr UINT32 TURRET_FLASH_MG_MS     = 40;
// The flash frame shown ms after the shot: of the per_dir frames from first,
// the one whose time span holds ms, each frame lasting duration(frame); -1
// when ms is past the last one (the flash is over).
INT32 TankTurretFlashFrame(UINT32 first, UINT16 per_dir, UINT32 ms, std::function<UINT32(UINT32)> const& duration);
// The z-strips of a turret or flash frame for the hull's structure z_index,
// made from that frame's own offset and width (flash frames cropped to the
// flash differ from frame to frame). dx: the layer drawn this many pixels right
// of the hull's anchor (the turret's offset): the strips are counted from the
// hull's anchor as the hull's own, so that they line up with the hull's on the
// screen (else the turret falls behind the hull in narrow bands, drawn
// pixelated when the tank is obscured).
// under_hull: the layer lies under the hull (a helicopter's gun): then also a frame
// wholly to one side of the vehicle's middle is as far away as the hull there
// (FillZStripsAtDistance()), else it would come out through it. The layers over the
// hull begin with the middle's own depth, as the game always did. slot: the frame that
// keeps the strips, when a layer has fewer frames than the hull (a ramp's); -1: z_index.
void SetTankLayerZStrips(SGPVObject* vo, UINT16 frame, INT16 z_index, INT16 dx = 0, bool under_hull = false, INT16 slot = -1);
void FillZStripsAtDistance(DB_STRUCTURE const&, ETRLEObject const&, ZStripInfo&);
// docs/tank-recoil-plan.md: the share (0-1) of the layered tank's recoil ms
// after a cannon shot: out to 1 in back ms (eased out), held hold ms, back to
// 0 in ret ms (eased in and out); then (docs/m1a2-abrams-pipeline-plan.md,
// G2) past the rest place down to -bounce % and back in ret / 2 ms; 0 after.
double TankRecoilShare(UINT32 ms, UINT32 back, UINT32 hold, UINT32 ret, UINT32 bounce = 0);
// How far (px) the tank is pushed back: distance x TankRecoilShare.
double TankRecoilDistance(UINT32 ms, UINT32 distance, UINT32 back, UINT32 hold, UINT32 ret, UINT32 bounce = 0);
// The screen offset of a recoil of distance px for the turret's hi-res
// direction (0-31, north = 0): away from the barrel, rounded.
void TankRecoilScreenOffset(UINT8 hires_direction, double distance, INT16& dx, INT16& dy);
// The turret's flash and its frames per direction, loaded with the turret; NULL
// without the file.
SGPVObject* GetTankTurretFlash(UINT16 turret_surface, bool machine_gun, UINT16& frames_per_dir);
// docs/tank-recoil-plan.md stage 2: <name>_rcl.sti for the turret file
// <name>.sti, the turret with its barrel recoiling, 32 directions x N frames,
// drawn instead of the turret after a cannon shot while its frames last
// (each TURRET_RECOIL_MS, or the PNG's durations); NULL without the file.
ST::string TurretRecoilFileName(char const* turret_file);
// <name>_stg.sti for the turret file <name>.sti: the T-90's Shtora glow
ST::string TurretShtoraFileName(char const* turret_file);
// <hull>_trk: the hull's running gear (docs/m1a2-abrams-pipeline-plan.md, G3)
ST::string HullTracksFileName(char const* hull_file);
// <hull>_str: its steering front wheels
ST::string HullSteerFileName(char const* hull_file);
// <hull>_lgt: the hull's lamps' glow (G4.2)
ST::string HullLightsFileName(char const* hull_file);
// docs/vehicle-code-shadow-plan.md: <name>_shd.png for the picture <name>.sti /
// .png, its shadow (tools/blender/pack_shadows.py)
ST::string VehicleShadowFileName(char const* picture_file);
// The shadow picture of a hull surface (one frame per hull frame, every pixel a
// shadow), loaded when first wanted; NULL without the file, for a hull without a
// turret layer, before the hull is loaded or with game.json vehicle_code_shadow
// false.
SGPVObject* GetVehicleHullShadow(UINT16 hull_surface);
// The turret's shadow picture (<turret>_shd, 32 frames, one per turret frame),
// loaded with the turret; NULL without it or with vehicle_code_shadow false.
SGPVObject* GetVehicleTurretShadow(UINT16 turret_surface);
// A tank's elevating gun, a layer of its own over the turret (vehicles.json tank
// "gun", docs/m109a6-paladin-pipeline-plan.md, E2): 32 turret directions x
// elevation steps, loaded with the turret; NULL without one.
SGPVObject* GetTankGunObject(UINT16 turret_surface);
// how many elevation steps it has; 0 without a gun layer
UINT16 GetTankGunSteps(UINT16 turret_surface);
// its frame for a turret frame and a step (a step too high: the highest)
UINT16 TankGunFrame(UINT16 turret_surface, UINT16 turret_frame, UINT8 step);
// The frame of a vehicle's turret surface: its direction's; of a helicopter's gun,
// which is the turret itself, that of its direction and its angle below the horizon
UINT16 VehicleTurretFrame(SOLDIERTYPE const&, UINT16 turret_surface);
// a step's elevation in degrees, and the step nearest to an elevation
double GetTankGunElevation(UINT16 turret_surface, UINT8 step);
UINT8  GetTankGunStepAt(UINT16 turret_surface, double degrees);
UINT8  NearestGunStep(std::vector<double> const& elevations, double degrees);
// its shadow (<gun>_shd, a frame per gun frame), as the turret's
SGPVObject* GetTankGunShadow(UINT16 turret_surface);
// the highest pixel (y from the anchor, without the turret's offset) of a gun
// frame within half_width pixels of the anchor's column; 32767 without one
INT16 GetTankGunTop(UINT16 turret_surface, UINT16 gun_frame);
// Its shot (docs/m109a6-paladin-pipeline-plan.md, E4). The elevations it fires
// at: those with recoil frames ("recoilElevations" of <gun>.muzzle.json), all
// without them; the step of the one nearest to an elevation.
UINT8 GetTankGunFireStepAt(UINT16 turret_surface, double degrees);
// <gun>_rcl, the tube sliding back: 32 directions x firing elevations x
// frames; the first frame for a turret frame and step and how many follow. NULL
// without the file or at an elevation without recoil frames.
SGPVObject* GetTankGunRecoil(UINT16 turret_surface, UINT8 step, UINT16 turret_frame, UINT32& first, UINT16& frames);
// how long it lasts (ms); 0 without one
UINT32 GetTankGunRecoilMs(UINT16 turret_surface);
// <gun>_fla_EE, the flash at a step's elevation of EE degrees, 32 directions x N
// frames. These sheets are big: loaded when wanted (as the gun is aimed), only
// the last TANK_GUN_FLASHES_KEPT stay (a helicopter's gun's are small, all of them
// do). NULL without the file.
SGPVObject* GetTankGunFlash(UINT16 turret_surface, UINT8 step, UINT16& frames_per_dir);
constexpr size_t TANK_GUN_FLASHES_KEPT = 2;
ST::string TankGunFlashFileName(char const* gun_file, double degrees);
// the muzzle at a step's elevation: from the turret's axis along the barrel
// (world units) and above the anchor (pixels); false without its points
bool GetTankGunMuzzle(UINT16 turret_surface, UINT8 step, double& reach, double& up);
// per elevation step its row of recoil frames, -1 for none; empty without
// "recoilElevations"; std::runtime_error if one is no elevation of the gun
std::vector<INT16> ParseGunRecoilRows(char const* json, std::vector<double> const& elevations);
// the elevation for a target's distance: [tiles, degrees] rising by the tiles,
// straight between them, the ends' beyond them (vehicles.json tank "gunAim")
double GunElevationForDistance(std::vector<std::pair<double, double>> const& aim, double tiles);
constexpr INT16 GUN_TOP_HALF_WIDTH = 40; // the name's box above the vehicle
// "elevations" of <gun>.muzzle.json, one a step, rising, in degrees (a helicopter's
// "angles": below the horizon); std::runtime_error if they don't fit
std::vector<double> ParseGunElevations(char const* json, UINT32 steps, char const* key = "elevations");
// the turret surface of a body's layered pictures, INVALID_ANIMATION_SURFACE if none
UINT16 BodyTurretSurface(UINT8 body);
// A shadow as one bitmap: w x h bytes (not 0: shadow), its top left x, y from
// the vehicle's anchor
struct VehicleShadowMask
{
	INT16  x = 0;
	INT16  y = 0;
	UINT16 w = 0;
	UINT16 h = 0;
	std::vector<UINT8> px;
};
// An ETRLE frame (the STI's compressed pixels: 0 ends a row, 0x80 | n skips n
// transparent pixels, n is followed by n pixels) as a w x h bitmap, 1 where a
// pixel is; std::runtime_error if the data doesn't fit w x h.
std::vector<UINT8> DecodeShadowFrame(UINT8 const* data, UINT32 size, UINT16 w, UINT16 h);
// The union of two shadows, b moved by bdx, bdy (the turret's offset on the
// hull): one bitmap, so that where they overlap the ground is darkened once
// (docs/vehicle-code-shadow-plan.md stage 3). An empty one gives the other.
VehicleShadowMask JoinShadowMasks(VehicleShadowMask const& a, VehicleShadowMask const& b, INT16 bdx, INT16 bdy);
// The vehicle's shadow for a hull frame and turret frame (the turret drawn at
// turret_dx, turret_dy): the hull's and the turret's shadows joined, made at
// the first use and kept (per hull surface, hull frame and turret frame);
// NULL when the hull has no shadow picture. turret_surface may be
// INVALID_ANIMATION_SURFACE (the hull's shadow alone). gun_frame: the elevating
// gun's frame, its shadow joined too (0xFFFF: none). wheels_up: a helicopter's hull
// with its wheels folded (HelicopterLayer::WHEELS_UP).
VehicleShadowMask const* GetVehicleShadowMask(UINT16 hull_surface, UINT16 hull_frame,
	UINT16 turret_surface, UINT16 turret_frame, INT16 turret_dx, INT16 turret_dy, UINT16 gun_frame = 0xFFFF, bool wheels_up = false);
constexpr UINT32 TURRET_RECOIL_MS = 40;
SGPVObject* GetTankTurretRecoil(UINT16 turret_surface, UINT16& frames_per_dir);
// The T-90's Shtora jammers' red glow over its turret: <turret>_stg (STI or
// PNG), one frame a turret direction, full colour, drawn unshaded; NULL
// without the file or when game.json tank_shtora_glow is false
// (docs/t90-pipeline-plan.md).
SGPVObject* GetTankTurretShtora(UINT16 turret_surface);
// A layered tank's running gear over its hull: <hull>_trk (STI or PNG), 32
// hull directions x the track's phases (frames_per_dir), loaded when first
// wanted with the hull's z-strips; NULL without the file
// (docs/m1a2-abrams-pipeline-plan.md, stage G3).
SGPVObject* GetTankHullTracks(UINT16 hull_surface, UINT16& frames_per_dir);
// Steering front wheels over the hull: <hull>_str, 32 hull directions x their
// positions (left to right) x the running gear's phases, as <hull>_trk; NULL
// without the file (docs/m923a2-pipeline-plan.md, section 3)
SGPVObject* GetVehicleHullSteer(UINT16 hull_surface, UINT16& frames_per_dir);
// A layered tank's lamps' glow: <hull>_lgt (STI or PNG), one frame a hull
// direction, full colour, drawn unshaded while its headlights burn; NULL
// without the file (docs/m1a2-abrams-pipeline-plan.md, stage G4.2). The
// classic tank's: one frame a frame of its picture (TNK2_ROT / TANK_ROT,
// tools/tank_placeholders/classic_lamp_glow.py, docs/classic-tank-effects-plan.md).
SGPVObject* GetTankHullLights(UINT16 hull_surface);
// A howitzer's travel lock on its hull: <hull>_lck (STI or PNG), 32 hull
// directions x GUN_LOCK_PHASES, phase 0 locked ... the last one folded; NULL
// without the file (docs/m109a6-paladin-pipeline-plan.md, B4, E3)
constexpr UINT8 GUN_LOCK_PHASES = 8;
constexpr UINT8 GUN_LOCK_FOLDED = GUN_LOCK_PHASES - 1;
ST::string HullLockFileName(char const* hull_file);
SGPVObject* GetTankHullLock(UINT16 hull_surface);
// A helicopter's further layers by its hull's file name (docs/ah-64d-apache-pipeline-plan.md,
// section 3; tools/blender/pack_helicopter.py), STI or PNG, loaded when first
// wanted; NULL without the file or with a wrong number of frames.
enum class HelicopterLayer
{
	// <hull>_mro, the main rotor, sharp: HELI_ROTOR_PHASES frames over the pitch
	// between two of its blades, from the world's right anticlockwise (seen from
	// above), the anchor at its hub: the same for every direction of the hull
	ROTOR,
	// <hull>_mrs, the main rotor smeared by its speed, full colour with real
	// alpha: levels x HELI_SMEAR_PHASES frames; the last level smears half a
	// pitch, each one before it half as much
	ROTOR_SMEARED,
	// <hull>_tro, the tail rotor, sharp, on the hull's canvas: 32 hull directions
	// x its phases over "repeatsAfter" degrees
	TAIL_ROTOR,
	// <hull>_trs, the same smeared, full colour with real alpha
	TAIL_ROTOR_SMEARED,
	// <hull>_msl, the missiles on its rails: 32 hull directions x how many are
	// left (one ... all)
	MISSILES,
	// <hull>_air, the hull with its wheels folded, 32 directions, drawn in place of the
	// hull and its wheels from HELI_WHEELS_UP_HEIGHT on, with its own shadow <hull>_air_shd;
	// without the file (fixed wheels, as the AH-64D's) always the hull
	// (docs/mi-24v-hind-e-pipeline-plan.md, M3)
	WHEELS_UP,
	// <hull>_dor, its sliding doors open while soldiers go down ropes, over the hull: the
	// door, the cabin behind it and the winch, "dropDirections" x HELI_DOOR_PHASES; without
	// the file the doors stay shut (docs/mi-24v-sliding-doors-plan.md)
	DOORS,
	// <hull>_pyl, what of the hull stands over the main rotor (the pylon of a second one),
	// 32 directions, drawn again over that rotor (docs/mh-47e-chinook-pipeline-plan.md, G1)
	PYLON,
	// <hull>_rro, <hull>_rrs: the second main rotor ("rearRotor" of vehicles.json), as _mro and _mrs
	REAR_ROTOR,
	REAR_ROTOR_SMEARED,
	// A ramp in its tail instead of doors (docs/mh-47e-chinook-pipeline-plan.md, B5, G3), all for the
	// "dropDirections" only. <hull>_rmp: the ramp, its upper door and the hold, x HELI_DOOR_PHASES;
	// without the file it has no ramp
	RAMP,
	// <hull>_rmh: the hull without what vanishes when the ramp opens, in place of the hull till it is shut
	RAMP_HULL,
	// <hull>_rop: the operators and the hooks of the ropes, on the open ramp while soldiers go down
	RAMP_CREW,
	// <hull>_rmx: its extensions, which unfold from the open ramp down to the ground,
	// x HELI_RAMP_EXTENSION_PHASES; one without them has a ramp that reaches the ground
	RAMP_EXTENSIONS,
	// <hull>_cld, <hull>_cln: two clamshell doors behind the ramp (docs/mi-26-halo-pipeline-plan.md, B4),
	// the far one and the near one, x HELI_DOOR_PHASES: they open before the ramp goes down and shut
	// after it. The extensions' pictures show the ramp, too, then
	RAMP_DOOR_FAR,
	RAMP_DOOR_NEAR,
	// An aeroplane's (docs/su-24m-fencer-pipeline-plan.md, B2 and B4; Aeroplane.h).
	// <hull>_wpn: its hanging weapons, 32 hull directions x AEROPLANE_WEAPONS
	WEAPONS,
	// <hull>_wps: their shadow, 32 x each set of them (a bit each); with <hull>_shd the whole shadow
	WEAPON_SHADOWS,
	// <hull>_noz: the small flames in its nozzles, 32 x AEROPLANE_NOZZLE_PHASES, full colour with alpha
	NOZZLES,
	NUM
};
constexpr UINT16 HELI_ROTOR_PHASES = 64;
constexpr UINT16 HELI_SMEAR_PHASES = 16;
constexpr UINT16 HELI_RAMP_EXTENSION_PHASES = 8;
SGPVObject* GetHelicopterLayer(UINT16 hull_surface, HelicopterLayer layer);
// The guns in its side windows (vehicles.json "sideGuns"), each a surface like the gun under a
// nose: 32 directions x angles, its offsets, muzzle, flashes and shadow by its file's name;
// INVALID_ANIMATION_SURFACE for a hull without
UINT16 HelicopterSideGunSurface(UINT16 hull_surface, bool right);
// The flash of its missiles' launch (vehicles.json "rockets" "flash"), its anchor on the
// missile's rail: for each of the 32 directions one from the left wing, then one from
// the right, frames_per_side pictures each
SGPVObject* GetHelicopterLaunchFlash(UINT16 hull_surface, ST::string const& file, UINT16& frames_per_side);
// How dark a rotor's frame makes the ground below it: w x h shares (0-255) of the
// full shadow, their top left x, y from the picture's anchor. A sharp picture's
// pixels give 255, a smeared one's their alpha. Only the last asked for is kept:
// not valid after the next call. NULL if the frame doesn't exist.
struct RotorShadowMask
{
	INT16  x = 0;
	INT16  y = 0;
	UINT16 w = 0;
	UINT16 h = 0;
	std::vector<UINT8> share;
};
RotorShadowMask const* GetRotorShadowMask(SGPVObject const* vo, UINT16 frame);
// the hull surface of a body's layered pictures, INVALID_ANIMATION_SURFACE if none
UINT16 BodyHullSurface(UINT8 body);
// The machine gun's muzzle on a turret frame (<name>.muzzle.json of the turret,
// 32 points, relative to the anchor without the turret's offset); false without.
bool GetTankTurretMuzzle(UINT16 turret_surface, UINT16 turret_frame, INT16& x, INT16& y);


void InitAnimationSystem(void);
void DeInitAnimationSystem(void);
void LoadAnimationSurface(UINT16 usSoldierID, UINT16 usSurfaceIndex, UINT16 usAnimState);
class AnimationSurfaceCacheType;
// releasing: the animation cache giving the surface back (its soldier doesn't
// count as still using it), NULL for anything else
void UnLoadAnimationSurface(UINT16 usSoldierID, UINT16 usSurfaceIndex, AnimationSurfaceCacheType const* releasing = NULL);
// The soldier holds a usage of this surface (his animation cache or a preview)
bool AnimationSurfaceLockedBySoldier(UINT16 usSoldierID, UINT16 usSurfaceIndex);

// Whether a full colour PNG may replace the animation (docs/png-images.md).
enum class AnimationColours
{
	Palette,    // palettised only: creatures whose colours come from .COL files
	FullColour, // also full colour: no palette colour changes (animals, robot,
	            // vehicles, the queen, infant and larva creatures)
	ColourMask  // also full colour with a colour mask: people, whose clothing,
	            // hair and skin colours change
};
AnimationColours GetAnimationSurfaceColours(UINT16 usSurfaceIndex);

// The palette of a loaded animation surface. A full colour PNG has none: then
// the palette of the image it replaces.
void GetAnimationSurfacePalette(UINT16 usSurfaceIndex, SGPPaletteEntry pal[256]);
void ClearAnimationSurfacesUsageHistory( UINT16 usSoldierID );


STRUCTURE_FILE_REF* GetAnimationStructureRef(const SOLDIERTYPE* s, UINT16 usSurfaceIndex, UINT16 usAnimState);

// Profile data
extern ANIM_PROF* gpAnimProfiles;

void ZeroAnimSurfaceCounts(void);

#endif
