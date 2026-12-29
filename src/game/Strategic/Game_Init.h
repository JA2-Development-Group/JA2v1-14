#ifndef __GAME_INIT_H
#define __GAME_INIT_H
#include "Types.h"

// TEMPORARY FOR TESTING: a new game begins with this many A.I.M. mercs hired, for two weeks,
// free of charge and with their equipment, and Expert is chosen in its options (0 before a
// merge). The vehicles share the team's 100 places with them: 90 leave room for ten
#define MERCS_HIRED_FOR_TESTING 90

void InitNewGame();
BOOLEAN AnyMercsHired(void);

void InitStrategicLayer(void);
void ShutdownStrategicLayer(void);

void ReStartingGame(void);

void InitBloodCatSectors(void);


#endif
