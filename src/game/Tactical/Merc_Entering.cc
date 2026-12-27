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
#include "Game_Clock.h"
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
#include "Soldier_Add.h"
#include "ContentManager.h"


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

static INT16  gsGridNoSweetSpot;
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

BOOLEAN gfIngagedInDrop = FALSE;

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


// one of the run's mercs onto the map
static void PutHeliDropMercInSector(SOLDIERTYPE& s)
{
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


void StartHelicopterRun( INT16 sGridNoSweetSpot )
{
	StartHelicopterRunAt(sGridNoSweetSpot, SGPSector(gamepolicy(start_sector)), INSERTION_CODE_NORTH);
}


bool IsHelicopterRunActive()
{
	return gfHandleHeli;
}


void StartHelicopterRunAt(INT16 const sGridNoSweetSpot, SGPSector const& sector, UINT8 const insertion_code, INT8 const level, SOLDIERTYPE* const helicopter)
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

	gfIngagedInDrop = FALSE;
	gfHandleHeli = TRUE;
	gfHeliEscHeldAtStart = _KeyDown(SDLK_ESCAPE);

	gfFirstGuyDown = TRUE;

	guiPendingOverrideEvent = LU_BEGINUILOCK;
}


static void HandleFirstHeliDropOfGame(void);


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

	// IF the first guy down, set squad!
	if ( gfFirstGuyDown )
	{
		gfFirstGuyDown = FALSE;
		SetCurrentSquad(s.bAssignment, TRUE );
	}
	ScreenMsg(FONT_MCOLOR_WHITE, MSG_INTERFACE, st_format_printf(TacticalStr[MERC_HAS_ARRIVED_STR], s.name));

	gbCurDrop++;

	gfIngagedInDrop = TRUE;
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


// Those not yet on the ground are put there at once
static void EndHelicopterRunAtOnce()
{
	// Loop through all mercs not yet placed
	for (INT32 cnt = gbCurDrop; cnt < gbNumHeliSeatsOccupied; cnt++)
	{
		// Add merc to sector
		SOLDIERTYPE& s = *gHeliSeats[cnt];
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


// The run out of a 3D helicopter (docs/mi-24v-hind-e-pipeline-plan.md, stage G3): it
// hovers over the spot of each of them, one after another, and stays when all are down
static void HandleModelHelicopterDrop()
{
	gfIgnoreScrolling = TRUE;
	if (gfIngagedInDrop) // (Soldier_Ani.cc says when the rope is up again)
	{
		guiHeliDropWaitsSince = GetJA2Clock();
		return;
	}

	SOLDIERTYPE& heli = *gpHeliDropFrom;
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

	UINT8 const code = gubHeliDropInsertionCode;
	gubHeliDropInsertionCode = INSERTION_CODE_GRIDNO;
	SendNextMercDownRope();
	HelicopterSendsDown(heli, s);
	gubHeliDropInsertionCode = code;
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
				if ( !gfIngagedInDrop )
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
