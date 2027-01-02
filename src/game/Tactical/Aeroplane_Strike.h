#pragma once
// An aeroplane's air strike (docs/su-24m-fencer-pipeline-plan.md, sections 8 and 11h). It has
// reached its target on the strategic map and circles above it, marked AEROPLANE_STRIKES
// (Aeroplane_Travel.cc). Then the target's map is loaded, the player's people there or not; he
// picks the weapon, then the place, and it hits exactly that. One weapon, and the aeroplane flies
// home (its flight over the map: Aeroplane_StrikeFlight.h). From the loading of the map on nothing else happens there, as during a helicopter's drop
// (IsHeliDropGoingOn()), and whoever reaches the sector meanwhile waits outside. A sector without
// any of the player's people is only bombed: nobody wins or loses it. Nothing here knows any one
// type.

#include "JA2Types.h"
#include "Types.h"


// each frame of the tactical and the map screen
void HandleAeroplaneStrike();
// from the loading of the target's map until the player has the game again; in a battle that
// goes on already it begins in his own turn
bool IsAeroplaneStrikeGoingOn();
// the map loaded, or being loaded, is there only to be bombed, with nobody of the player's
// there: no visit of theirs
bool IsAeroplaneStrikeAlone();
// Esc while the place is picked: back to the choice of the weapon. False: nothing is picked
bool AeroplaneStrikeEscapes();
// the tactical screen is left: it begins anew
void AeroplaneStrikeLeavesScreen();

// What is left of the aeroplane's condition after a hit from the ground during its strike
INT8 AeroplaneLifeAfterHit(INT8 life);

// An explosion of this radius affects a tile so far away: as its rays spread (SpreadEffect())
bool IsWithinBlast(INT32 dx, INT32 dy, INT32 radius);
