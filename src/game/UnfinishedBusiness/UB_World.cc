#include "UB_World.h"

#include "UB_GameStart.h"

SGPSector UB::LoadingScreenSector(SGPSector const& sector, bool const visited_h8)
{
	return visited_h8 && sector == CRASH_SITE_SECTOR ? SGPSector(8, 8) : sector;
}
