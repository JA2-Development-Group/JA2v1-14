#ifndef LOADSAVETACTICALSTATUSTYPE_H
#define LOADSAVETACTICALSTATUSTYPE_H

#include "Types.h"


#define TACTICAL_STATUS_TYPE_SIZE               (332)
#define TACTICAL_STATUS_TYPE_SIZE_STRAC_LINUX   (376)


void ExtractTacticalStatusTypeFromFile(HWFILE, bool stracLinuxFormat);
void InjectTacticalStatusTypeIntoFile(HWFILE);

#endif
