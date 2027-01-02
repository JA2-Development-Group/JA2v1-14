#include "Aeroplane_Strike.h"

#include "Aeroplane.h"
#include "Aeroplane_StrikeFlight.h"
#include "Aeroplane_TakeOff.h"
#include "Aeroplane_Travel.h"
#include "Campaign_Types.h"
#include "ContentManager.h"
#include "ExplosiveModel.h"
#include "Explosion_Control.h"
#include "Fade_Screen.h"
#include "Font_Control.h"
#include "GameInstance.h"
#include "GameLoop.h"
#include "GameScreen.h"
#include "Game_Clock.h"
#include "Handle_UI.h"
#include "Input.h"
#include "Helicopter_Travel.h"
#include "Interface.h"
#include "Interface_Control.h"
#include "Interface_Panels.h"
#include "Isometric_Utils.h"
#include "ItemModel.h"
#include "JAScreens.h"
#include "Map_Information.h"
#include "MapScreen.h"
#include "Map_Screen_Helicopter.h"
#include "Map_Screen_Interface_Bottom.h"
#include "Map_Screen_Interface_Map.h"
#include "Meanwhile.h"
#include "Merc_Entering.h"
#include "Message.h"
#include "MessageBoxScreen.h"
#include "Militia_Watch.h"
#include "Overhead.h"
#include "Place_Choice.h"
#include "PreBattle_Interface.h"
#include "Queen_Command.h"
#include "Random.h"
#include "RenderWorld.h"
#include "ScreenIDs.h"
#include "Soldier_Control.h"
#include "Soldier_Macros.h"
#include "Strategic.h"
#include "StrategicMap.h"
#include "Strategic_Movement.h"
#include "Structure_Wrap.h"
#include "Tactical_Placement_GUI.h"
#include "TeamTurns.h"
#include "Timer_Control.h"
#include "Vehicles.h"
#include "VehicleModel.h"

#include <string_theory/format>

#include <algorithm>
#include <array>
#include <vector>


namespace {

enum class Phase
{
	NONE,
	ASKS,   // for the weapon: the box comes with the next frames
	LOADS,  // the pictures, one a frame
	PLACE,  // the place is being picked
	FLIES,  // the aeroplane comes, its weapon is on its way
	BLAST,  // it goes off, the aeroplane leaves
	LEAVES  // the interface is being unlocked
};

struct Strike
{
	Phase  phase = Phase::NONE;
	UINT8  group = 0;
	size_t rack  = 0;
	UINT32 since = 0; // of the phase, JA2's clock
	UINT32 quiet = 0; // since when nothing explodes and nobody is being hit
	UINT32 last  = 0; // the clock of the flight
	UINT16 weapon  = NOTHING; // on its way ...
	GridNo target  = NOWHERE; // ... to there
	bool   shot_at = false;   // by enemies in the sector
	bool   locked  = false;   // the game's clock and the interface
};
Strike g_strike;

bool   g_alone       = false; // the target's map is loaded, or being loaded, with nobody of the player's there
UINT8  g_told_group  = 0;     // the one that was said to wait for the end of another battle
UINT32 g_next_try    = 0;     // to get to the target's map

constexpr UINT32 TRY_AGAIN_MS  = 1000;
// the player sees what it did: after the last of the explosion ...
constexpr UINT32 LOOK_MS       = 3000;
// ... which can't take longer than this
constexpr UINT32 LONGEST_MS    = 30000;
constexpr UINT32 KEY_UP_MS     = 100;
constexpr UINT32 LONGEST_STEP_MS = 100;
// enemies in the sector shoot at it: the chance that they hit, and what that costs it
constexpr UINT32 HIT_CHANCE      = 25;
constexpr INT8   HIT_DAMAGE      = 10;


SOLDIERTYPE& PlaneOf(GROUP const& g)
{
	return GetSoldierStructureForVehicle(GetVehicleFromMvtGroup(g));
}


void Enter(Phase const p)
{
	g_strike.phase = p;
	g_strike.since = GetJA2Clock();
}


// The next one to strike, the one above the loaded map first; null: none
GROUP* StrikingGroup()
{
	GROUP* first = nullptr;
	FOR_EACH_PLAYER_GROUP(i)
	{
		GROUP& g = *i;
		if (!AeroplaneIsToStrike(g)) continue;
		if (gfWorldLoaded && g.ubSector == gWorldSector) return &g;
		if (!first) first = &g;
	}
	return first;
}


// somebody of the player's is in this sector, whether its map is loaded or not
bool OursAreIn(SGPSector const& where)
{
	CFOR_EACH_IN_TEAM(s, OUR_TEAM)
	{
		if (s->bLife > 0 && !IsMechanical(*s) && !AM_AN_EPC(s) && s->sSector == where && !s->fBetweenSectors &&
			s->bAssignment < ASSIGNMENT_DEAD && s->bAssignment != ASSIGNMENT_POW && s->bAssignment != IN_TRANSIT &&
			!SoldierHoldsAbove(*s) && !SoldierAboardAirborneHeli(*s)) return true;
	}
	return false;
}


// the player can't act now: it is the others' turn
bool WaitsForPlayersTurn()
{
	return gTacticalStatus.uiFlags & INCOMBAT && (gTacticalStatus.ubCurrentTeam != OUR_TEAM || gfHiddenInterrupt);
}


// The rack's name without the word for a rack: "Kh-29T Kedge"
ST::string WeaponName(SOLDIERTYPE const& plane, size_t const rack)
{
	ST::string const name = GCM->getItem(HelicopterLookOf(plane)->aeroplane->racks[rack].item)->getName();
	return name.ends_with(" Rack") ? name.left(name.size() - 5) : name;
}


void WeaponChosen(MessageBoxReturnValue const answer)
{
	GROUP* const g = GetGroup(g_strike.group);
	if (g_strike.phase != Phase::ASKS || !g || !AeroplaneIsToStrike(*g)) return; // (it begins anew)
	if (answer != MSG_BOX_RETURN_YES && answer != MSG_BOX_RETURN_NO)
	{
		// called off: home, with all its weapons
		Enter(Phase::LEAVES);
		return;
	}
	g_strike.rack = answer == MSG_BOX_RETURN_YES ? 0 : 1;
	Enter(Phase::LOADS);
}


void AsksForWeapon(SOLDIERTYPE const& plane)
{
	gzUserDefinedButton1   = ST::format("MISSILE -\n{}", WeaponName(plane, 0));
	gzUserDefinedButton2   = ST::format("BOMB -\n{}",    WeaponName(plane, 1));
	gubUserDisabledButtons =
		(AeroplaneWeaponsLeft(plane, 0) > 0 ? 0 : MSG_BOX_BUTTON1_DISABLED) |
		(AeroplaneWeaponsLeft(plane, 1) > 0 ? 0 : MSG_BOX_BUTTON2_DISABLED);
	DoScreenIndependantMessageBox("Select Armament for Air Strike", MSG_BOX_FLAG_GENERIC_CANCEL, WeaponChosen, MSG_BOX_BASIC_BIG_BUTTONS);
}


// While it flies the game's clock stands and the interface is locked; the lock stays till all is over
void LockGame()
{
	InterruptTime();
	PauseGame();
	LockPauseState(LOCK_PAUSE_START_HELI);
	guiPendingOverrideEvent = LU_BEGINUILOCK;
	g_strike.locked = true;
}


void UnlockTime()
{
	if (!g_strike.locked) return;
	g_strike.locked = false;
	UnLockPauseState();
	UnPauseGame();
}


// All its explosion reaches, buildings on their roofs
std::vector<std::pair<GridNo, INT8>> BlastArea(GridNo const centre, INT32 const radius)
{
	std::vector<std::pair<GridNo, INT8>> area;
	INT32 const row = centre / WORLD_COLS;
	INT32 const col = centre % WORLD_COLS;
	for (INT32 dy = -radius; dy <= radius; ++dy)
	{
		for (INT32 dx = -radius; dx <= radius; ++dx)
		{
			INT32 const r = row + dy;
			INT32 const c = col + dx;
			if (r < 0 || r >= WORLD_ROWS || c < 0 || c >= WORLD_COLS || !IsWithinBlast(dx, dy, radius)) continue;
			GridNo const g = GridNo(r * WORLD_COLS + c);
			if (GridNoOnVisibleWorldTile(g)) area.emplace_back(g, INT8(FlatRoofAboveGridNo(g) ? SECOND_LEVEL : FIRST_LEVEL));
		}
	}
	return area;
}


INT32 BlastRadius(SOLDIERTYPE const& plane, size_t const rack)
{
	UINT16 const weapon = AeroplaneWeaponOf(plane, rack);
	ExplosiveModel const* const e = weapon != NOTHING ? GCM->getExplosive(weapon) : nullptr;
	return e && e->getBlastEffect() ? e->getBlastEffect()->radius : 0;
}


void PlaceChosen(GridNo const where, INT8)
{
	GROUP* const g = GetGroup(g_strike.group);
	if (g_strike.phase != Phase::PLACE || !g || !GridNoOnVisibleWorldTile(where)) return;
	SOLDIERTYPE& plane = PlaneOf(*g);
	size_t const first  = AeroplaneWeaponsLeft(plane, g_strike.rack) >= 2 ? 0 : 1; // (the left one leaves first)
	UINT16 const weapon = AeroplaneReleasesWeapon(plane, g_strike.rack);
	EndPlaceChoice(false);
	if (gsCurInterfacePanel == SM_PANEL) SetNewPanel(0);
	if (weapon == NOTHING)
	{
		Enter(Phase::LEAVES);
		return;
	}

	// (no other target of its own from before)
	plane.target        = nullptr;
	plane.sTargetGridNo = where;
	g_strike.weapon  = weapon;
	g_strike.target  = where;
	g_strike.shot_at = NumEnemiesInSector(gWorldSector) != 0;
	g_strike.last    = GetJA2Clock();
	LockGame();
	BeginAeroplaneStrikeFlight(plane, g_strike.rack, first, AeroplaneWeaponsShown(plane), where);
	Enter(Phase::FLIES);
}


// The aeroplane flies on, to the edge of the view and beyond
void FliesOn(SOLDIERTYPE& plane)
{
	UINT32 const now    = GetJA2Clock();
	double const passed = std::min(now - g_strike.last, LONGEST_STEP_MS) / 1000.0;
	g_strike.last = now;
	if (AeroplaneStrikeFlightIsOver()) return;
	UpdateAeroplaneStrikeFlight(passed);
	if (!AeroplaneStrikeFlightIsOver() || !g_strike.shot_at) return;

	// it has left
	g_strike.shot_at = false;
	if (PreRandom(100) >= HIT_CHANCE) return;
	plane.bLife              = AeroplaneLifeAfterHit(plane.bLife);
	fTeamPanelDirty          = TRUE;
	fCharacterInfoPanelDirty = TRUE;
	ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, ST::format("{} was hit from the ground on its way out: condition {}.",
		VehicleLongName(GetVehicle(plane.bVehicleID).ubVehicleType), plane.bLife));
}


void WeaponHits(SOLDIERTYPE& plane)
{
	UnlockTime();
	Enter(Phase::BLAST);
	// on the ground: it is that the buildings stand on; those on the roofs get it too
	IgniteExplosion(&plane, 0, g_strike.target, g_strike.weapon, FIRST_LEVEL);
	BlastReachesRoofs(&plane, g_strike.target, g_strike.weapon);
}


// The sector is the target's and loaded, the player sees it: it begins
void Begins(GROUP const& g)
{
	g_strike       = Strike{};
	g_strike.group = g.ubGroupID;
	g_told_group   = 0;
	g_alone        = !OursAreIn(gWorldSector);
	if (g_alone) ShowPanelWithoutMercs();
	Enter(Phase::ASKS);
}


// To the target's map. A battle in another sector that is loaded has to be over first
void GetsThere(GROUP const& g)
{
	SGPSector const& target = g.ubSector;
	bool const loaded = gfWorldLoaded && gWorldSector == target;
	if (!loaded && gfWorldLoaded && OursAreIn(gWorldSector) &&
		(gTacticalStatus.uiFlags & INCOMBAT || gTacticalStatus.fEnemyInSector))
	{
		if (g_told_group == g.ubGroupID) return;
		g_told_group = g.ubGroupID;
		ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, ST::format("{} is above {}. Its strike waits until the fight in {} is over.",
			VehicleLongName(GetVehicleFromMvtGroup(g).ubVehicleType), target.AsShortString(), gWorldSector.AsShortString()));
		return;
	}

	StopTimeCompression();
	UINT32 const now = GetJA2Clock();
	if (now < g_next_try && g_next_try - now <= TRY_AGAIN_MS) return;
	g_next_try = now + TRY_AGAIN_MS;

	if (guiCurrentScreen == GAME_SCREEN)
	{
		// (the map is loaded from the strategic one)
		gfEnteringMapScreen = TRUE;
		return;
	}
	if (fLeavingMapScreen || PauseStateLocked()) return;
	if (OursAreIn(target))
	{
		if (sSelMap != target) ChangeSelectedMapSector(target);
		if (loaded)
		{
			if (AllowedToExitFromMapscreenTo(MAP_EXIT_TO_TACTICAL)) RequestTriggerExitFromMapscreen(MAP_EXIT_TO_TACTICAL);
			return;
		}
		gfEnterTacticalPlacementGUI = FALSE;
		SetCurrentWorldSector(target);
		return;
	}
	g_alone = true;
	gfEnterTacticalPlacementGUI = FALSE;
	LoadSectorWithoutMercs(target);
	if (loaded) fLeavingMapScreen = TRUE;
}


// The player has the game again, or the map
void IsOver()
{
	GROUP* const g = GetGroup(g_strike.group);
	FreeAeroplaneStrikePictures();
	g_strike = Strike{};
	g_alone  = false;
	if (g && AeroplaneIsToStrike(*g)) AeroplaneHasStruck(*g);
	if (!gfWorldLoaded) return;

	bool const ours = OursAreIn(gWorldSector);
	SightIsBackAfterTakeOff(ours);
	if (ours)
	{
		CheckForEndOfBattle(FALSE); // (it may have killed the last of them)
		return;
	}
	if (gTacticalStatus.ubCurrentTeam != OUR_TEAM) EndAllAITurns();
	if (!CheckAndHandleUnloadingOfCurrentWorld())
	{
		// (where the world stays loaded, as in the first sector of a game)
		EndWatchedMilitiaBattle();
		gfEnteringMapScreen = TRUE;
	}
}


bool ScreenIsBusy()
{
	return gfInMsgBox || gfPreBattleInterfaceActive || gfTacticalPlacementGUIActive || gfEnteringMapScreen || ARE_IN_FADE_IN() ||
		gfFadeOut || AreInMeanwhile() || IsHelicopterRunActive() || AeroplaneOnRunwayGoesOn() ||
		IsHeliLandingSelectionActive() || gTacticalStatus.fAutoBandageMode || gTacticalStatus.uiFlags & ENGAGED_IN_CONV;
}

}


bool IsWithinBlast(INT32 dx, INT32 dy, INT32 const radius)
{
	dx = std::abs(dx);
	dy = std::abs(dy);
	INT32 const slanting = std::min(dx, dy);
	return 2 * (std::max(dx, dy) - slanting) + 3 * slanting <= 2 * radius;
}


INT8 AeroplaneLifeAfterHit(INT8 const life)
{
	return INT8(std::max<INT32>(std::min<INT32>(life, OKLIFE), life - HIT_DAMAGE));
}


bool IsAeroplaneStrikeAlone()
{
	return g_alone;
}


bool IsAeroplaneStrikeGoingOn()
{
	if (g_strike.phase != Phase::NONE) return true;
	if (!gfWorldLoaded || gWorldSector.z != 0 || WaitsForPlayersTurn()) return false;
	GROUP const* const g = StrikingGroup();
	return g && g->ubSector == gWorldSector;
}


bool AeroplaneStrikeEscapes()
{
	if (g_strike.phase != Phase::PLACE) return false; // (the pictures stay for the same choice again)
	EndPlaceChoice(false);
	Enter(Phase::ASKS);
	return true;
}


void AeroplaneStrikeLeavesScreen()
{
	if (g_strike.phase == Phase::NONE) return;
	EndPlaceChoice(false);
	UnlockTime();
	FreeAeroplaneStrikePictures();
	// (a weapon that is gone is gone: it flies home)
	if (g_strike.phase == Phase::FLIES || g_strike.phase == Phase::BLAST || g_strike.phase == Phase::LEAVES)
	{
		GROUP* const g = GetGroup(g_strike.group);
		if (g && AeroplaneIsToStrike(*g)) AeroplaneHasStruck(*g);
		SightIsBackAfterTakeOff(false);
	}
	g_strike = Strike{};
	g_alone  = false;
}


void HandleAeroplaneStrike()
{
	if (guiCurrentScreen != MAP_SCREEN && guiCurrentScreen != GAME_SCREEN) return;

	Strike& s = g_strike;
	if (s.phase == Phase::NONE)
	{
		GROUP const* const g = StrikingGroup();
		if (!g) g_alone = false;
		if (!g || ScreenIsBusy()) return;
		if (guiCurrentScreen != GAME_SCREEN || !gfWorldLoaded || gWorldSector != g->ubSector) GetsThere(*g);
		else if (!WaitsForPlayersTurn() && gTacticalStatus.ubAttackBusyCount == 0)            Begins(*g);
		return;
	}

	GROUP* const g = GetGroup(s.group);
	UINT32 const passed = GetJA2Clock() - s.since;
	if (guiCurrentScreen != GAME_SCREEN || !gfWorldLoaded || !g || !AeroplaneIsToStrike(*g) || g->ubSector != gWorldSector)
	{
		AeroplaneStrikeLeavesScreen();
		return;
	}
	SOLDIERTYPE& plane = PlaneOf(*g);
	switch (s.phase)
	{
		case Phase::ASKS:
			// (the Esc that has brought it here must not close the box)
			if (_KeyDown(SDLK_ESCAPE)) s.since = GetJA2Clock();
			else if (passed >= KEY_UP_MS && !ScreenIsBusy()) AsksForWeapon(plane);
			break;

		case Phase::LOADS:
			if (!LoadAeroplaneStrikePictures(plane, s.rack)) Enter(Phase::PLACE);
			break;

		case Phase::PLACE:
			if (WaitsForPlayersTurn())
			{
				// (the turn has been ended meanwhile: again in the next one)
				EndPlaceChoice(false);
				FreeAeroplaneStrikePictures();
				s = Strike{};
			}
			else if (IsPlaceChoiceGoingOn())
			{
				UpdatePlaceChoice();
			}
			else
			{
				INT32 const radius = BlastRadius(plane, s.rack);
				BeginPlaceChoice({ [radius](GridNo const where, INT8) { return BlastArea(where, radius); }, PlaceChosen });
				ScreenMsg(FONT_MCOLOR_LTYELLOW, MSG_INTERFACE, "Click the target of the air strike. Esc: another weapon.");
			}
			break;

		case Phase::FLIES:
			FliesOn(plane);
			if (AeroplaneStrikeWeaponHits()) WeaponHits(plane);
			break;

		case Phase::BLAST:
			FliesOn(plane);
			if (!AeroplaneStrikeFlightIsOver()) s.quiet = GetJA2Clock();
			if ((gTacticalStatus.ubAttackBusyCount != 0 || gubElementsOnExplosionQueue != 0) && passed < LONGEST_MS) s.quiet = GetJA2Clock();
			if (GetJA2Clock() - std::max(s.quiet, s.since) < LOOK_MS) break;
			gTacticalStatus.ubAttackBusyCount = 0;
			guiPendingOverrideEvent = LU_ENDUILOCK;
			Enter(Phase::LEAVES);
			break;

		case Phase::LEAVES:
			// (the lock ends with an event of its own)
			if (gCurrentUIMode == LOCKUI_MODE && passed < 2000) break;
			IsOver();
			break;

		case Phase::NONE: break;
	}
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"

TEST(AeroplaneStrike, HitFromTheGround)
{
	EXPECT_EQ(AeroplaneLifeAfterHit(100), 90);
	EXPECT_EQ(AeroplaneLifeAfterHit(20), OKLIFE);
	EXPECT_EQ(AeroplaneLifeAfterHit(OKLIFE), OKLIFE);
	EXPECT_EQ(AeroplaneLifeAfterHit(7), 7);
}


TEST(AeroplaneStrike, BlastArea)
{
	EXPECT_TRUE( IsWithinBlast( 0,  0, 0));
	EXPECT_FALSE(IsWithinBlast( 1,  0, 0));
	EXPECT_TRUE( IsWithinBlast(-8,  0, 8));
	EXPECT_FALSE(IsWithinBlast( 0,  9, 8));
	// a slanting step counts for one and a half
	EXPECT_TRUE( IsWithinBlast( 5,  5, 8));
	EXPECT_FALSE(IsWithinBlast( 6, -6, 8));
	EXPECT_TRUE( IsWithinBlast(-6,  4, 8));
	EXPECT_FALSE(IsWithinBlast( 6,  5, 8));
}

#endif
