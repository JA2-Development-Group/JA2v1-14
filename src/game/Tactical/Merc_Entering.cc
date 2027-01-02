#include "Directories.h"
#include "Font_Control.h"
#include "Overhead.h"
#include "SoundMan.h"
#include "Timer_Control.h"
#include "Soldier_Control.h"
#include "Interface.h"
#include "WorldDef.h"
#include "Isometric_Utils.h"
#include "Animation_Control.h"
#include "Animation_Data.h"
#include "Game_Clock.h"
#include "Render_Fun.h"
#include "RenderWorld.h"
#include "Tile_Animation.h"
#include "Merc_Entering.h"
#include "Map_Screen_Helicopter.h"
#include "Sound_Control.h"
#include "Strategic.h"
#include "StrategicMap.h"
#include "Handle_UI.h"
#include "Squads.h"
#include "Merc_Hiring.h"
#include "Message.h"
#include "Text.h"
#include "Strategic_Turns.h"
#include "AI.h"
#include "Dialogue_Control.h"
#include "Music_Control.h"
#include "ContentMusic.h"
#include "UILayout.h"
#include "GamePolicy.h"
#include "GameInstance.h"
#include "Helicopter.h"
#include "Vehicles.h"
#include "PathAI.h"
#include "Soldier_Add.h"
#include "ContentManager.h"
#include "WorldMan.h"


#define MAX_MERC_IN_HELI		PLAYER_TEAM_SIZE
#define MAX_HELI_SCRIPT		30
#define ME_SCRIPT_DELAY		100
#define NUM_PER_HELI_RUN		6
#define REPEAT_HELI_MOVEAWAY		( (STD_SCREEN_X) / 7)

enum HeliStateEnums
{
	HELI_APPROACH,
	HELI_MOVETO,
	HELI_BEGINDROP,
	HELI_DROP,
	HELI_ENDDROP,
	HELI_MOVEAWAY,
	HELI_EXIT,
	NUM_HELI_STATES
};

enum HeliCodes
{
	HELI_REST,
	HELI_MOVE_DOWN,
	HELI_MOVE_UP,
	HELI_MOVESMALL_DOWN,
	HELI_MOVESMALL_UP,
	HELI_MOVEY,
	HELI_MOVELARGERY,
	HELI_HANDLE_DROP,
	HELI_SHOW_HELI,

	HELI_GOTO_BEGINDROP,
	HELI_GOTO_DROP,
	HELI_GOTO_EXIT,
	HELI_GOTO_MOVETO,
	HELI_GOTO_MOVEAWAY,
	HELI_DONE
};


static UINT8 const ubHeliScripts[NUM_HELI_STATES][MAX_HELI_SCRIPT] =
{
	{
		// HELI_APPROACH
		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,

		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,

		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,

		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,

		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,

		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_GOTO_MOVETO
	},

	{
		// MOVE TO
		HELI_SHOW_HELI,
		HELI_MOVEY,
		HELI_MOVEY,
		HELI_MOVEY,
		HELI_MOVEY,

		HELI_MOVEY,
		HELI_MOVEY,
		HELI_MOVEY,
		HELI_MOVEY,
		HELI_MOVEY,

		HELI_MOVEY,
		HELI_MOVEY,
		HELI_MOVEY,
		HELI_MOVEY,
		HELI_MOVEY,

		HELI_MOVEY,
		HELI_MOVEY,
		HELI_MOVEY,
		HELI_MOVEY,
		HELI_MOVEY,

		HELI_MOVEY,
		HELI_MOVEY,
		HELI_MOVEY,
		HELI_MOVEY,
		HELI_MOVEY,

		HELI_MOVEY,
		HELI_MOVEY,
		HELI_MOVEY,
		HELI_MOVEY,
		HELI_GOTO_BEGINDROP
	},

	{
		// HELI_BEGIN_DROP
		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,

		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,

		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,

		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,

		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,

		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,
		HELI_MOVE_DOWN,
		HELI_GOTO_DROP
	},

	{
		// Heli Begin Drop
		HELI_MOVESMALL_UP,
		HELI_MOVESMALL_UP,
		HELI_MOVESMALL_UP,
		HELI_MOVESMALL_UP,
		HELI_MOVESMALL_UP,

		HELI_MOVESMALL_DOWN,
		HELI_MOVESMALL_DOWN,
		HELI_MOVESMALL_DOWN,
		HELI_MOVESMALL_DOWN,
		HELI_MOVESMALL_DOWN,

		HELI_MOVESMALL_UP,
		HELI_MOVESMALL_UP,
		HELI_MOVESMALL_UP,
		HELI_MOVESMALL_UP,
		HELI_MOVESMALL_UP,

		HELI_MOVESMALL_DOWN,
		HELI_MOVESMALL_DOWN,
		HELI_MOVESMALL_DOWN,
		HELI_MOVESMALL_DOWN,
		HELI_MOVESMALL_DOWN,

		HELI_MOVESMALL_UP,
		HELI_MOVESMALL_UP,
		HELI_MOVESMALL_UP,
		HELI_MOVESMALL_UP,
		HELI_MOVESMALL_UP,

		HELI_MOVESMALL_DOWN,
		HELI_MOVESMALL_DOWN,
		HELI_MOVESMALL_DOWN,
		HELI_MOVESMALL_DOWN,
		HELI_GOTO_DROP
	},

	{
		// HELI END DROP
		HELI_MOVE_UP,
		HELI_MOVE_UP,
		HELI_MOVE_UP,
		HELI_MOVE_UP,
		HELI_MOVE_UP,

		HELI_MOVE_UP,
		HELI_MOVE_UP,
		HELI_MOVE_UP,
		HELI_MOVE_UP,
		HELI_MOVE_UP,

		HELI_MOVE_UP,
		HELI_MOVE_UP,
		HELI_MOVE_UP,
		HELI_MOVE_UP,
		HELI_MOVE_UP,

		HELI_MOVE_UP,
		HELI_MOVE_UP,
		HELI_MOVE_UP,
		HELI_MOVE_UP,
		HELI_MOVE_UP,

		HELI_MOVE_UP,
		HELI_MOVE_UP,
		HELI_MOVE_UP,
		HELI_MOVE_UP,
		HELI_MOVE_UP,

		HELI_MOVE_UP,
		HELI_MOVE_UP,
		HELI_MOVE_UP,
		HELI_MOVE_UP,
		HELI_GOTO_MOVEAWAY
	},

	{
		// MOVE AWAY
		HELI_MOVELARGERY,
		HELI_MOVELARGERY,
		HELI_MOVELARGERY,
		HELI_MOVELARGERY,
		HELI_MOVELARGERY,

		HELI_MOVELARGERY,
		HELI_MOVELARGERY,
		HELI_MOVELARGERY,
		HELI_MOVELARGERY,
		HELI_MOVELARGERY,

		HELI_MOVELARGERY,
		HELI_MOVELARGERY,
		HELI_MOVELARGERY,
		HELI_MOVELARGERY,
		HELI_MOVELARGERY,

		HELI_MOVELARGERY,
		HELI_MOVELARGERY,
		HELI_MOVELARGERY,
		HELI_MOVELARGERY,
		HELI_MOVELARGERY,

		HELI_MOVELARGERY,
		HELI_MOVELARGERY,
		HELI_MOVELARGERY,
		HELI_MOVELARGERY,
		HELI_MOVELARGERY,

		HELI_MOVELARGERY,
		HELI_MOVELARGERY,
		HELI_MOVELARGERY,
		HELI_MOVELARGERY,
		HELI_GOTO_EXIT
	},

	{
		// HELI EXIT
		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,

		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,

		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,

		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,

		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,

		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_REST,
		HELI_DONE
	}
};


static BOOLEAN      gfHandleHeli = FALSE;
static SOLDIERTYPE* gHeliSeats[MAX_MERC_IN_HELI];
static INT8         gbNumHeliSeatsOccupied = 0;

static BOOLEAN gfFirstGuyDown = FALSE;

static UINT32 uiSoundSample;
static UINT32 uiSoundVolume;

static GridNo  gsGridNoSweetSpot;
static INT16  gsHeliXPos;
static INT16  gsHeliYPos;
static FLOAT  gdHeliZPos;
static INT16  gsHeliScript;
static UINT8  gubHeliState;
static UINT32 guiHeliLastUpdate;
static INT8   gbCurDrop;
static INT8   gbExitCount;
static INT8   gbHeliRound;
static UINT8  gubMoveAwayRepeated = 0;

static BOOLEAN fFadingHeliIn = FALSE;
static BOOLEAN fFadingHeliOut = FALSE;

// those on their ropes now: one, or out of a 3D helicopter as many as it has ropes
static std::vector<SOLDIERTYPE const*> gHeliOnRopes;

static ANITILE* gpHeli;
BOOLEAN gfFirstHeliRun;

// where the run's mercs are put: the sector and its entry point
static SGPSector gHeliDropSector;
static UINT8     gubHeliDropInsertionCode = INSERTION_CODE_NORTH;
static INT8      gbHeliDropLevel          = 0;

// ESC was already down when the run started (e.g. the map screen left with
// it, its key up lost on the way): only a new press skips the run
static BOOLEAN gfHeliEscHeldAtStart = FALSE;

// the 3D helicopter the run's mercs come out of; none: Skyrider's shadow
static SOLDIERTYPE* gpHeliDropFrom = nullptr;
// it has not come over the next one's spot since then: they get out without it
static UINT32       guiHeliDropWaitsSince = 0;
constexpr UINT32    HELI_DROP_LONGEST_WAIT_MS = 45000;
// out of one with several ropes (docs/mh-47e-chinook-pipeline-plan.md, G3): the spots of the
// next ones, a rope each, in the order they go; NOWHERE: that rope isn't used
static std::vector<GridNo> gHeliRound;
static size_t              gHeliRoundNext  = 0;     // the next rope of them
static bool                gfHeliRoundGoes = false; // they go down now
static GridNo              gHeliRoundLast  = NOWHERE; // the spot below the first rope the last time
static UINT32              guiHeliLastSent = 0;
constexpr UINT32           HELI_ROPES_APART_MS = 220; // each a little after the one before him
constexpr UINT32           HELI_WALK_OFF_MS    = 2500; // so long it waits for the ones before to walk off
// over its ramp (G4): where it stands for that, and those who walk on it now, by their files
static bool                gfHeliOverRamp    = false;
static HelicopterRampPlace gHeliRampPlace;
static UINT32              guiHeliRampLooked = 0;
struct HeliRampFile
{
	std::vector<SOLDIERTYPE*> walkers; // the first one is the farthest
	UINT32                    waits_since = 0; // the clock since when he stands at its end; 0: he doesn't
};
static HeliRampFile        gHeliRampFiles[2];
static size_t              gHeliRampNextFile = 0;
constexpr UINT32           HELI_RAMP_LOOK_MS  = 500;
constexpr UINT32           HELI_RAMP_APART_MS = 650;  // each so long after the one before him
constexpr UINT32           HELI_RAMP_STUCK_MS = 3000; // his tile isn't free: then he gets out beside it
constexpr INT32            HELI_RAMP_FAR_TILES = 12;  // so far from its end those are put who can't walk out, ...
constexpr INT32            HELI_RAMP_FARTHEST_TILES = 48; // ... or, with no room there, so far
constexpr INT32            HELI_RAMP_OFF_TILES = 5;   // they walk so far off its end, more than 40 of them farther


static GridNo NearestFreeHeliSpot(SOLDIERTYPE const&, GridNo wanted);


// one of the run's mercs onto the map
static void PutHeliDropMercInSector(SOLDIERTYPE& s)
{
	// too many of them for the roof: the others go to the ground beside it
	if (gfHeliOverRamp && gbHeliDropLevel == SECOND_LEVEL && !HeliDropSpotIsFree(s, s.usStrategicInsertionData, SECOND_LEVEL))
	{
		gbHeliDropLevel = FIRST_LEVEL;
		s.usStrategicInsertionData = NearestFreeHeliSpot(s, s.usStrategicInsertionData);
		PutHeliDropMercInSector(s);
		gbHeliDropLevel = SECOND_LEVEL;
		return;
	}
	// INSERTION_CODE_GRIDNO: his own spot is already in usStrategicInsertionData
	s.ubStrategicInsertionCode = gubHeliDropInsertionCode;
	// onto a roof: on its level before the spot is looked for
	if (gbHeliDropLevel == SECOND_LEVEL) SetSoldierHeight(&s, ROOF_LEVEL_HEIGHT);
	UpdateMercInSector(s, gHeliDropSector);
}


void ResetHeliSeats( )
{
	gbNumHeliSeatsOccupied = 0;
}

void AddMercToHeli(SOLDIERTYPE* const s)
{
	INT32 cnt;

	if ( gbNumHeliSeatsOccupied < MAX_MERC_IN_HELI )
	{
		// Check if it already exists!
		for ( cnt = 0; cnt < gbNumHeliSeatsOccupied; cnt++ )
		{
			if (gHeliSeats[cnt] == s) return;
		}

		gHeliSeats[gbNumHeliSeatsOccupied++] = s;
	}
}


void StartHelicopterRun( GridNo sGridNoSweetSpot )
{
	StartHelicopterRunAt(sGridNoSweetSpot, SGPSector(gamepolicy(start_sector)), INSERTION_CODE_NORTH);
}


bool IsHelicopterRunActive()
{
	return gfHandleHeli;
}


void StartHelicopterRunAt(GridNo const sGridNoSweetSpot, SGPSector const& sector, UINT8 const insertion_code, INT8 const level, SOLDIERTYPE* const helicopter, bool const over_ramp)
{
	INT16 sX, sY;

	gsGridNoSweetSpot        = sGridNoSweetSpot;
	gHeliDropSector          = sector;
	gubHeliDropInsertionCode = insertion_code;
	gbHeliDropLevel          = level;

	if ( gbNumHeliSeatsOccupied == 0 )
	{
		return;
	}

	InterruptTime();
	PauseGame();
	LockPauseState(LOCK_PAUSE_START_HELI);

	ConvertGridNoToCenterCellXY( sGridNoSweetSpot, &sX, &sY );

	gsHeliXPos = sX - ( 2 * CELL_X_SIZE );
	gsHeliYPos = sY - ( 10 * CELL_Y_SIZE );
	//gsHeliXPos = sX - ( 3 * CELL_X_SIZE );
	//gsHeliYPos = sY + ( 4 * CELL_Y_SIZE );
	gdHeliZPos = 0;
	gsHeliScript = 0;
	gbCurDrop = 0;
	gbExitCount = 0;
	gbHeliRound = 1;

	gubHeliState = HELI_APPROACH;
	guiHeliLastUpdate = GetJA2Clock( );
	gpHeli = NULL;

	gpHeliDropFrom        = helicopter;
	guiHeliDropWaitsSince = guiHeliLastUpdate;

	// Start sound (a 3D one is heard anyway)
	uiSoundVolume  = 0;
	uiSoundSample  = helicopter ? NO_SAMPLE : PlayJA2Sample(HELI_1, uiSoundVolume, 10000, MIDDLEPAN);
	fFadingHeliIn  = !helicopter;
	fFadingHeliOut = FALSE;

	gHeliOnRopes.clear();
	gHeliRound.clear();
	gfHeliRoundGoes = false;
	gHeliRoundLast  = NOWHERE;
	gfHeliOverRamp    = helicopter && over_ramp;
	gHeliRampPlace    = HelicopterRampPlace{};
	guiHeliRampLooked = 0;
	gHeliRampNextFile = 0;
	for (HeliRampFile& f : gHeliRampFiles) f = HeliRampFile{};
	gfHandleHeli = TRUE;
	gfHeliEscHeldAtStart = _KeyDown(SDLK_ESCAPE);

	gfFirstGuyDown = TRUE;

	guiPendingOverrideEvent = LU_BEGINUILOCK;
}


static void HandleFirstHeliDropOfGame(void);


static void HeliDropMercHasArrived(SOLDIERTYPE& s)
{
	// IF the first guy down, set squad!
	if ( gfFirstGuyDown )
	{
		gfFirstGuyDown = FALSE;
		SetCurrentSquad(s.bAssignment, TRUE );
	}
	ScreenMsg(FONT_MCOLOR_WHITE, MSG_INTERFACE, st_format_printf(TacticalStr[MERC_HAS_ARRIVED_STR], s.name));
}


// The next one onto his rope
static void SendNextMercDownRope()
{
	SOLDIERTYPE& s = *gHeliSeats[gbCurDrop];
	// one who crouched when he got aboard would only stand up now, never
	// come down the rope, and the run would wait for him forever
	if (gAnimControl[s.usAnimState].ubEndHeight != ANIM_STAND)
	{
		EVENT_InitNewSoldierAnim(&s, STANDING, 0, TRUE);
	}
	EVENT_InitNewSoldierAnim(&s, HELIDROP, 0 , FALSE);

	// Change insertion code
	PutHeliDropMercInSector(s);
	HeliDropMercHasArrived(s);

	gbCurDrop++;

	gHeliOnRopes.push_back(&s);
}


void MercIsDownHisRope(SOLDIERTYPE const& s)
{
	gHeliOnRopes.erase(std::remove(gHeliOnRopes.begin(), gHeliOnRopes.end(), &s), gHeliOnRopes.end());
}


// All are down: the player has the game again
static void EndHelicopterRun(SOLDIERTYPE* const select = nullptr)
{
	if (gpHeliDropFrom) HelicopterEndsDrop(*gpHeliDropFrom);
	gpHeliDropFrom = nullptr;

	gfHandleHeli = FALSE;
	gfIgnoreScrolling = FALSE;
	gbNumHeliSeatsOccupied = 0;
	UnLockPauseState();
	UnPauseGame();

	RebuildCurrentSquad( );
	if (select) SelectSoldier(select, SELSOLDIER_FORCE_RESELECT);
	guiPendingOverrideEvent = LU_ENDUILOCK; // (the selection has its own event)

	HandleFirstHeliDropOfGame( );
	HelicopterRunFinished();
}


// They walk to a square behind the ramp, so far on each side of its middle: three tiles there
// for each of them
static INT32 HeliRampOffTiles()
{
	return std::max(HELI_RAMP_OFF_TILES, INT32(std::ceil((std::sqrt(3.0 * gbNumHeliSeatsOccupied) - 1) / 2)));
}


// He leaves the ramp for the map, on this tile or beside it, and walks on
static void StepOffHeliRamp(SOLDIERTYPE& s, GridNo const tile, bool const walks_on)
{
	// (one who crouched when he got aboard)
	if (gAnimControl[s.usAnimState].ubEndHeight != ANIM_STAND) EVENT_InitNewSoldierAnim(&s, STANDING, 0, TRUE);
	UINT8 const code = gubHeliDropInsertionCode;
	gubHeliDropInsertionCode   = INSERTION_CODE_GRIDNO;
	s.usStrategicInsertionData = tile;
	PutHeliDropMercInSector(s);
	gubHeliDropInsertionCode   = code;
	HeliDropMercHasArrived(s);
	HandleMercArrivesQuotes(s);
	if (!walks_on || s.sGridNo == NOWHERE) return;

	UINT8 const away = OppositeDirection(HelicopterGameDirection(gHeliRampPlace.hull));
	EVENT_SetSoldierDirection(&s, away);
	EVENT_SetSoldierDesiredDirection(&s, away);

	// to a free tile some way behind the ramp, never right before its end
	GridNo const middle = WORLD_COLS / 2 * WORLD_COLS + WORLD_COLS / 2;
	INT32  const beside = middle + DirectionInc(away);
	INT32  const ax     = beside % WORLD_COLS - WORLD_COLS / 2;
	INT32  const ay     = beside / WORLD_COLS - WORLD_COLS / 2;
	INT32  const ox     = tile % WORLD_COLS;
	INT32  const oy     = tile / WORLD_COLS;
	INT32  const off    = HeliRampOffTiles();
	std::vector<std::pair<double, GridNo>> to;
	for (INT32 r = -off; r <= off; ++r)
	{
		for (INT32 c = -off; c <= off; ++c)
		{
			INT32 const x = ox + off * ax + c;
			INT32 const y = oy + off * ay + r;
			if (x < 0 || WORLD_COLS <= x || y < 0 || WORLD_ROWS <= y) continue;
			INT32 const ahead = (x - ox) * ax + (y - oy) * ay;
			INT32 const aside = std::abs((x - ox) * ay - (y - oy) * ax);
			if (ahead < 1 || (ahead <= 3 && aside <= 2)) continue;
			GridNo const g = GridNo(y * WORLD_COLS + x);
			if (HeliDropSpotIsFree(s, g, gbHeliDropLevel)) to.emplace_back(std::hypot(c, r), g);
		}
	}
	std::stable_sort(to.begin(), to.end(), [](auto const& a, auto const& b) { return a.first < b.first; });
	for (size_t i = 0; i != std::min<size_t>(to.size(), 40); ++i)
	{
		if (FindBestPath(&s, to[i].second, gbHeliDropLevel, WALKING, NO_COPYROUTE, 0) == 0) continue;
		EVENT_GetNewSoldierPath(&s, to[i].second, WALKING);
		return;
	}
}


// Where he is put at once: the free tile nearest to this one, out of doors if there is any; the
// tile itself if there is none (the game's own search ends 7 tiles from it, and puts all the
// others on one tile)
static GridNo NearestFreeHeliSpot(SOLDIERTYPE const& s, GridNo const wanted)
{
	for (INT32 i = 0; i != 4; ++i)
	{
		bool  const indoors = i % 2 != 0;
		INT32 const far     = i < 2 ? HELI_RAMP_FAR_TILES : HELI_RAMP_FARTHEST_TILES;
		// (never to a roof far away)
		if (i >= 2 && gbHeliDropLevel == SECOND_LEVEL) break;
		GridNo best      = NOWHERE;
		double best_away = 1e9;
		for (INT32 dy = -far; dy <= far; ++dy)
		{
			for (INT32 dx = -far; dx <= far; ++dx)
			{
				INT32 const x = wanted % WORLD_COLS + dx, y = wanted / WORLD_COLS + dy;
				if (x < 0 || WORLD_COLS <= x || y < 0 || WORLD_ROWS <= y || std::hypot(dx, dy) >= best_away) continue;
				GridNo const g = GridNo(y * WORLD_COLS + x);
				if (!indoors && gbHeliDropLevel == FIRST_LEVEL && GetRoom(g) != NO_ROOM) continue;
				if (!HeliDropSpotIsFree(s, g, gbHeliDropLevel)) continue;
				best      = g;
				best_away = std::hypot(dx, dy);
			}
		}
		if (best != NOWHERE) return best;
	}
	return wanted;
}


// Those not yet on the ground are put there at once
static void EndHelicopterRunAtOnce()
{
	// one still on its way, or on its way down, doesn't come after them: it is there first
	// (while they get out of it, it hangs or stands there already)
	if (gpHeliDropFrom && (gbCurDrop == 0 || HelicopterIsOnItsWay(*gpHeliDropFrom)))
	{
		HelicopterIsThereAtOnce(*gpHeliDropFrom, gbHeliDropLevel);
	}

	if (gfHeliOverRamp)
	{
		// (their spots may be under it now, or taken by those before: each the free one nearest
		// to the ramp's end; on a roof only there, for the game looks for others on the ground)
		GridNo const end = gHeliRampPlace.files[gHeliRampPlace.files[0] == NOWHERE ? 1 : 0];
		auto const spot = [end](SOLDIERTYPE const& s) { return NearestFreeHeliSpot(s, end); };
		// those who are on it
		for (HeliRampFile& f : gHeliRampFiles)
		{
			for (SOLDIERTYPE* const s : f.walkers) StepOffHeliRamp(*s, end == NOWHERE ? gsGridNoSweetSpot : spot(*s), false);
			f.walkers.clear();
		}
		for (; end != NOWHERE && gbCurDrop < gbNumHeliSeatsOccupied; gbCurDrop++)
		{
			SOLDIERTYPE& s = *gHeliSeats[gbCurDrop];
			StepOffHeliRamp(s, spot(s), false);
		}
	}

	// Loop through all mercs not yet placed
	for (INT32 cnt = gbCurDrop; cnt < gbNumHeliSeatsOccupied; cnt++)
	{
		// Add merc to sector
		SOLDIERTYPE& s = *gHeliSeats[cnt];
		if (gpHeliDropFrom)
		{
			// (there may be many of them, and its wreck may lie on their spot)
			s.usStrategicInsertionData = NearestFreeHeliSpot(s, gsGridNoSweetSpot);
			gubHeliDropInsertionCode   = INSERTION_CODE_GRIDNO;
		}
		PutHeliDropMercInSector(s);

		// Check for merc arrives quotes...
		HandleMercArrivesQuotes(s);

		ScreenMsg(FONT_MCOLOR_WHITE, MSG_INTERFACE, st_format_printf(TacticalStr[MERC_HAS_ARRIVED_STR], s.name));
	}

	// Remove heli
	if (gpHeli) DeleteAniTile( gpHeli );
	gpHeli = NULL;

	// Remove sound
	if( uiSoundSample!=NO_SAMPLE )
	{
		SoundStop( uiSoundSample );
	}

	// Select our first guy
	EndHelicopterRun(gHeliSeats[0]);
}


// the next one out of the 3D helicopter, down this of its ropes to his own spot
static void SendNextMercDownModelRope(SOLDIERTYPE& heli, size_t const rope)
{
	SOLDIERTYPE const& s = *gHeliSeats[gbCurDrop];
	UINT8 const code = gubHeliDropInsertionCode;
	gubHeliDropInsertionCode = INSERTION_CODE_GRIDNO;
	SendNextMercDownRope();
	HelicopterSendsDown(heli, s, rope);
	gubHeliDropInsertionCode = code;
}


bool HeliDropSpotIsFree(SOLDIERTYPE const& s, GridNo const g, INT8 const level)
{
	if (g < 0 || WORLD_MAX <= g) return false;
	if (level == SECOND_LEVEL ? !FlatRoofAboveGridNo(g) : DeepWater(g)) return false;
	if (!NewOKDestination(&s, g, TRUE, level)) return false;
	CFOR_EACH_IN_TEAM(o, OUR_TEAM)
	{
		if (o == &s || !o->bInSector || o->sGridNo == NOWHERE || o->sGridNo == o->sFinalDestination) continue;
		// (neither the end of his way nor the step he is taking: he would come to stand on it, too)
		if (o->sFinalDestination == g || o->sDestination == g) return false;
	}
	return true;
}


// Out of one with several ropes as many at once: it hovers where most of them can go
// straight down, and the next ones follow when all ropes are up again
static void HandleSeveralRopes(SOLDIERTYPE& heli)
{
	if (gfHeliRoundGoes)
	{
		if (GetJA2Clock() - guiHeliLastSent < HELI_ROPES_APART_MS) return;
		while (gHeliRoundNext != gHeliRound.size() && gHeliRound[gHeliRoundNext] == NOWHERE) ++gHeliRoundNext;
		if (gHeliRoundNext == gHeliRound.size() || gbCurDrop >= gbNumHeliSeatsOccupied)
		{
			gfHeliRoundGoes = false;
			gHeliRound.clear();
			return;
		}
		gHeliSeats[gbCurDrop]->usStrategicInsertionData = gHeliRound[gHeliRoundNext];
		SendNextMercDownModelRope(heli, gHeliRoundNext++);
		guiHeliLastSent = GetJA2Clock();
		return;
	}

	// (its height is for the tallest of the next ones)
	SOLDIERTYPE const* tall = gHeliSeats[gbCurDrop];
	for (size_t i = gbCurDrop; i != std::min<size_t>(gbCurDrop + HelicopterRopes(heli), gbNumHeliSeatsOccupied); ++i)
	{
		if (tall->ubBodyType == REGFEMALE) tall = gHeliSeats[i];
	}
	SOLDIERTYPE const& s = *tall;
	auto const free = [&s](GridNo const g) { return HeliDropSpotIsFree(s, g, gbHeliDropLevel); };
	GridNo const wanted = gsGridNoSweetSpot;
	if (gHeliRound.empty() || !free(gHeliRound[0]))
	{
		if (gHeliRoundLast == NOWHERE)
		{
			// (over the wanted spot it decides which way its hull points)
			HelicopterHoversForDrop(heli, s, wanted, gbHeliDropLevel);
		}
		else if (GetJA2Clock() - guiHeliDropWaitsSince < HELI_WALK_OFF_MS && !free(gHeliRoundLast))
		{
			return;
		}
		GridNo const centre = HelicopterDropCentre(heli, wanted, free);
		gHeliRound.assign(1, centre != NOWHERE ? centre : wanted);
		gHeliRoundLast = gHeliRound[0];
	}
	if (!HelicopterHoversForDrop(heli, s, gHeliRound[0], gbHeliDropLevel)) return;

	// (somebody may have walked there meanwhile)
	gHeliRound      = HelicopterDropSpots(heli, gHeliRound[0], free);
	gHeliRoundNext  = 0;
	gfHeliRoundGoes = true;
	guiHeliLastSent = GetJA2Clock() - HELI_ROPES_APART_MS;
}


// There is no place for its ramp any more, and it has no ropes: all aboard again
static void HeliRampRunIsOff(SOLDIERTYPE& heli)
{
	std::vector<SOLDIERTYPE*> const men(&gHeliSeats[gbCurDrop], &gHeliSeats[gbNumHeliSeatsOccupied]);
	EndHelicopterRun(&heli);
	for (SOLDIERTYPE* const s : men)
	{
		if (!PutSoldierInVehicle(*s, GetVehicle(heli.bVehicleID))) continue;
		UpdateMercInSector(*s, gHeliDropSector);
	}
	ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, pHeliLandingZoneStrings[8]);
}


// Out of one with a ramp (docs/mh-47e-chinook-pipeline-plan.md, G4): it lands, or hovers at
// the roof's edge, and they walk out in two files. True: all are out.
static bool HandleHeliRamp(SOLDIERTYPE& heli)
{
	UINT32 const now = GetJA2Clock();
	SOLDIERTYPE const& first = *gHeliSeats[std::min<INT32>(gbCurDrop, gbNumHeliSeatsOccupied - 1)];
	auto const free = [&first](GridNo const g) { return HeliDropSpotIsFree(first, g, gbHeliDropLevel); };
	if (gbCurDrop < gbNumHeliSeatsOccupied && !HelicopterRampIsDecided(heli) && (guiHeliRampLooked == 0 || now - guiHeliRampLooked >= HELI_RAMP_LOOK_MS))
	{
		// (somebody may have walked there meanwhile)
		guiHeliRampLooked = now;
		if (!HelicopterRampPlaceIsFree(heli, gHeliRampPlace, gbHeliDropLevel, free))
		{
			bool const ropes = HelicopterRopes(heli) != 0;
			gHeliRampPlace = ropes ? HelicopterRampPlaceNear(heli, gsGridNoSweetSpot, gbHeliDropLevel, free) :
				HelicopterRampPlaceAnywhere(heli, gsGridNoSweetSpot, gbHeliDropLevel, free);
			if (gHeliRampPlace.grid == NOWHERE && !ropes)
			{
				HeliRampRunIsOff(heli);
				return false;
			}
			if (gHeliRampPlace.grid == NOWHERE)
			{
				// no room any more: down the ropes
				gfHeliOverRamp = false;
				HelicopterEndsDrop(heli);
				return false;
			}
		}
	}

	bool walking = false;
	for (size_t i = 0; i != std::size(gHeliRampFiles); ++i)
	{
		HeliRampFile& f = gHeliRampFiles[i];
		if (f.walkers.empty()) continue;
		walking = true;
		SOLDIERTYPE& s = *f.walkers.front();
		if (HelicopterRampEnds(heli, i) != &s) continue;
		GridNo const tile = gHeliRampPlace.files[i];
		if (!HeliDropSpotIsFree(s, tile, gbHeliDropLevel))
		{
			if (f.waits_since == 0) f.waits_since = now;
			if (now - f.waits_since < HELI_RAMP_STUCK_MS) continue;
		}
		f.waits_since = 0;
		f.walkers.erase(f.walkers.begin());
		// (many of them on a small roof: another free tile up there)
		bool const free_tile = HeliDropSpotIsFree(s, tile, gbHeliDropLevel);
		StepOffHeliRamp(s, free_tile ? tile : NearestFreeHeliSpot(s, tile), free_tile);
		HelicopterRampIsLeft(heli, s);
		guiHeliDropWaitsSince = now;
	}

	if (gbCurDrop >= gbNumHeliSeatsOccupied) return !walking;
	if (!HelicopterOpensRamp(heli, gHeliRampPlace, gbHeliDropLevel)) return false;
	if (now - guiHeliLastSent < HELI_RAMP_APART_MS) return false;
	size_t file = gHeliRampNextFile;
	if (gHeliRampPlace.files[file] == NOWHERE) file = 1 - file;
	// (never more in one file than have room on the ramp)
	if (gHeliRampFiles[file].walkers.size() >= HelicopterRampRoom(heli)) return false;
	SOLDIERTYPE& s = *gHeliSeats[gbCurDrop++];
	gHeliRampFiles[file].walkers.push_back(&s);
	HelicopterSendsOverRamp(heli, s, file);
	gHeliRampNextFile     = 1 - file;
	guiHeliLastSent       = now;
	guiHeliDropWaitsSince = now;
	return false;
}


// The run out of a 3D helicopter (docs/mi-24v-hind-e-pipeline-plan.md, stage G3): it
// hovers over the spot of each of them, one after another, and stays when all are down
static void HandleModelHelicopterDrop()
{
	gfIgnoreScrolling = TRUE;
	SOLDIERTYPE& heli = *gpHeliDropFrom;
	if (gfHeliOverRamp && HelicopterMayDrop(heli) && GetJA2Clock() - guiHeliDropWaitsSince <= HELI_DROP_LONGEST_WAIT_MS &&
		!HandleHeliRamp(heli)) return;
	if (gfHeliOverRamp && std::any_of(std::begin(gHeliRampFiles), std::end(gHeliRampFiles), [](HeliRampFile const& f) { return !f.walkers.empty(); }))
	{
		EndHelicopterRunAtOnce(); // (it was hit)
		return;
	}
	if (!gHeliOnRopes.empty()) // (Soldier_Ani.cc says when the rope is up again)
	{
		guiHeliDropWaitsSince = GetJA2Clock();
		if (gfHeliRoundGoes) HandleSeveralRopes(heli);
		return;
	}

	if (gbCurDrop >= gbNumHeliSeatsOccupied)
	{
		if (HelicopterMayDrop(heli) && !HelicopterShutsDoor(heli) &&
			GetJA2Clock() - guiHeliDropWaitsSince <= HELI_DROP_LONGEST_WAIT_MS) return;
		EndHelicopterRun(gHeliSeats[0]);
		return;
	}
	if (!HelicopterMayDrop(heli) || GetJA2Clock() - guiHeliDropWaitsSince > HELI_DROP_LONGEST_WAIT_MS)
	{
		EndHelicopterRunAtOnce();
		return;
	}

	if (HelicopterRopes(heli) > 1)
	{
		HandleSeveralRopes(heli);
		return;
	}

	// his spot is known before he is there: the one before him may stand on the entry point
	SOLDIERTYPE& s = *gHeliSeats[gbCurDrop];
	if (gubHeliDropInsertionCode != INSERTION_CODE_GRIDNO)
	{
		GridNo spot = gsGridNoSweetSpot;
		if (!NewOKDestination(&s, spot, TRUE, FIRST_LEVEL))
		{
			GridNo const near_it = FindGridNoFromSweetSpot(&s, spot, 6);
			if (near_it != NOWHERE) spot = near_it;
		}
		s.usStrategicInsertionData = spot;
	}
	if (!HelicopterHoversForDrop(heli, s, s.usStrategicInsertionData, gbHeliDropLevel)) return;

	SendNextMercDownModelRope(heli, 0);
}


void HandleHeliDrop( )
{
	UINT8 ubScriptCode;
	UINT32 uiClock;
	ANITILE_PARAMS	AniParams;


	if ( gfHandleHeli )
	{
		if ( gCurrentUIMode != LOCKUI_MODE )
		{
			guiPendingOverrideEvent = LU_BEGINUILOCK;
		}

		BOOLEAN const esc = _KeyDown(SDLK_ESCAPE);
		if (!esc) gfHeliEscHeldAtStart = FALSE;
		if (esc && !gfHeliEscHeldAtStart)
		{
			// (pressed at the very start: first it has to know where it goes; without room
			// for its ramp it is asked again, for the ropes)
			for (INT32 i = 0; i != 2 && gpHeliDropFrom && HelicopterMayDrop(*gpHeliDropFrom) && !HelicopterKnowsDropPlace(*gpHeliDropFrom); ++i)
			{
				HandleModelHelicopterDrop();
			}
			if (!gfHandleHeli) return;
			EndHelicopterRunAtOnce();
			return;
		}

		if (gpHeliDropFrom)
		{
			HandleModelHelicopterDrop();
			return;
		}

		gfIgnoreScrolling = TRUE;

		uiClock = GetJA2Clock( );

		if ( ( uiClock - guiHeliLastUpdate ) >  ME_SCRIPT_DELAY )
		{
			guiHeliLastUpdate = uiClock;

			if(fFadingHeliIn)
			{
				if( uiSoundSample!=NO_SAMPLE )
				{
					uiSoundVolume = std::min(UINT32(HIGHVOLUME), uiSoundVolume + 5);
					SoundSetVolume(uiSoundSample, CalculateSoundEffectsVolume(uiSoundVolume));
					if(uiSoundVolume == HIGHVOLUME)
							fFadingHeliIn=FALSE;
				}
				else
				{
					fFadingHeliIn=FALSE;
				}
			}
			else if(fFadingHeliOut)
			{
				if( uiSoundSample!=NO_SAMPLE )
				{
					uiSoundVolume = std::max(0, INT32(uiSoundVolume) - 5);
					SoundSetVolume(uiSoundSample, CalculateSoundEffectsVolume(uiSoundVolume));
					if(uiSoundVolume == 0)
					{
						// Stop sound
						SoundStop( uiSoundSample );
						fFadingHeliOut=FALSE;
						EndHelicopterRun();
					}
				}
				else
				{
					fFadingHeliOut=FALSE;
					EndHelicopterRun();
				}
			}

			if ( gsHeliScript == MAX_HELI_SCRIPT )
			{
				return;
			}

			ubScriptCode = ubHeliScripts[ gubHeliState ][ gsHeliScript ];

			// Switch on mode...
			if ( gubHeliState == HELI_DROP )
			{
				if ( gHeliOnRopes.empty() )
				{
					INT8 bEndVal;

					bEndVal = ( gbHeliRound * NUM_PER_HELI_RUN );

					if ( bEndVal > gbNumHeliSeatsOccupied )
					{
						bEndVal = gbNumHeliSeatsOccupied;
					}

					// OK, Check if we have anybody left to send!
					if ( gbCurDrop < bEndVal )
					{
						SendNextMercDownRope();
					}
					else
					{
						if( gbExitCount == 0 )
						{
							gbExitCount = 2;
						}
						else
						{
							gbExitCount--;

							if ( gbExitCount == 1 )
							{
								// Goto leave
								gsHeliScript = -1;
								gubHeliState = HELI_ENDDROP;

							}
						}
					}
				}
			}

			switch( ubScriptCode )
			{
				case HELI_REST:

					break;

				case HELI_MOVE_DOWN:

					gdHeliZPos -= 1;
					gpHeli->pLevelNode->sRelativeZ = ( INT16 )gdHeliZPos;
					break;

				case HELI_MOVE_UP:

					gdHeliZPos += 1;
					gpHeli->pLevelNode->sRelativeZ = ( INT16 )gdHeliZPos;
					break;

				case HELI_MOVESMALL_DOWN:

					gdHeliZPos -= 0.25;
					gpHeli->pLevelNode->sRelativeZ = ( INT16 )gdHeliZPos;
					break;

				case HELI_MOVESMALL_UP:

					gdHeliZPos += 0.25;
					gpHeli->pLevelNode->sRelativeZ = ( INT16 )gdHeliZPos;
					break;


				case HELI_MOVEY:

					gpHeli->sRelativeY += 4;
					break;

				case HELI_MOVELARGERY:
					// Repeat some frames on higher resolutions to avoid the heli shadow from disappearing mid screen
					if (gubMoveAwayRepeated < REPEAT_HELI_MOVEAWAY)
					{
						gubMoveAwayRepeated++;
						gsHeliScript--;
					}
					gpHeli->sRelativeY += 6;
					break;

				case HELI_GOTO_BEGINDROP:

					gsHeliScript = -1;
					gubHeliState = HELI_BEGINDROP;
					break;

				case HELI_SHOW_HELI:

					// Start animation
					AniParams = ANITILE_PARAMS{};
					AniParams.sGridNo = gsGridNoSweetSpot;
					AniParams.ubLevelID = ANI_SHADOW_LEVEL;
					AniParams.sDelay = 90;
					AniParams.sStartFrame = 0;
					AniParams.uiFlags = ANITILE_FORWARD | ANITILE_LOOPING;
					AniParams.sX = gsHeliXPos;
					AniParams.sY = gsHeliYPos;
					AniParams.sZ = (INT16)gdHeliZPos;
					AniParams.zCachedFile = TILECACHEDIR "/heli_sh.sti";
					gpHeli = CreateAnimationTile( &AniParams );
					break;

				case HELI_GOTO_DROP:

					// Goto drop animation
					gdHeliZPos -= 0.25;
					gpHeli->pLevelNode->sRelativeZ = ( INT16 )gdHeliZPos;
					gsHeliScript = -1;
					gubHeliState = HELI_DROP;
					break;

				case HELI_GOTO_MOVETO:

					// Goto drop animation
					gsHeliScript = -1;
					gubHeliState = HELI_MOVETO;
					break;

				case HELI_GOTO_MOVEAWAY:

					// Goto drop animation
					gsHeliScript = -1;
					gubHeliState = HELI_MOVEAWAY;
					break;

				case HELI_GOTO_EXIT:

					if ( gbCurDrop < gbNumHeliSeatsOccupied )
					{
						// Start another run......
						INT16 sX, sY;

						ConvertGridNoToCenterCellXY( gsGridNoSweetSpot, &sX, &sY );

						gsHeliXPos = sX - ( 2 * CELL_X_SIZE );
						gsHeliYPos = sY - ( 10 * CELL_Y_SIZE );
						gdHeliZPos = 0;
						gsHeliScript = 0;
						gbExitCount = 0;
						gubHeliState = HELI_APPROACH;
						gbHeliRound++;

						// Ahh, but still delete the heli!
						DeleteAniTile( gpHeli );
						gpHeli = NULL;
					}
					else
					{
						// Goto drop animation
						gsHeliScript = -1;
						gubHeliState = HELI_EXIT;

						// Delete helicopter image!
						DeleteAniTile( gpHeli );
						gpHeli = NULL;
						gfIgnoreScrolling = FALSE;

						// Select our first guy
						SelectSoldier(gHeliSeats[0], SELSOLDIER_FORCE_RESELECT);
					}
					break;

				case HELI_DONE:

					// End
					fFadingHeliOut = TRUE;
					break;
			}

			gsHeliScript++;

		}
	}
}


static void HandleFirstHeliDropOfGame(void)
{
	// Are we in the first heli drop?
	if ( gfFirstHeliRun )
	{
		SyncStrategicTurnTimes();

		// Call people to area
		CallAvailableEnemiesTo( gsGridNoSweetSpot );

		if (NumEnemyInSector() > 0)
		{
			// Say quote.....
			SayQuoteFromAnyBodyInSector(QUOTE_ENEMY_PRESENCE);
		}

		// Start music
		SetMusicMode( MUSIC_TACTICAL_ENEMYPRESENT );

		gfFirstHeliRun = FALSE;

	}

	// Send message to turn on ai again....
	DialogueEvent::Add(new DialogueEventCallback<UnPauseAI>());
}
