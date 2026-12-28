#ifndef _MERC_ENTRING_H
#define _MERC_ENTRING_H

#include "JA2Types.h"

void ResetHeliSeats(void);
void AddMercToHeli(SOLDIERTYPE* s);

void StartHelicopterRun( INT16 sGridNoSweetSpot );
// A run that puts its mercs (AddMercToHeli()) into `sector` by
// `insertion_code` -- StartHelicopterRun() is the game's start: its start
// sector, north. INSERTION_CODE_GRIDNO: each at his own
// usStrategicInsertionData. level 1: onto a roof. helicopter: the 3D one they come out
// of, hovering in the sector; it flies there itself and stays. None: Skyrider's shadow.
void StartHelicopterRunAt(INT16 sGridNoSweetSpot, SGPSector const& sector, UINT8 insertion_code, INT8 level = 0, SOLDIERTYPE* helicopter = nullptr);
bool IsHelicopterRunActive();


void HandleHeliDrop(void);


// his rope is up again (the end of the animation HELIDROP): the next one may go
void MercIsDownHisRope(SOLDIERTYPE const&);

#endif
