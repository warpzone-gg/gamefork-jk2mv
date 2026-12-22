// Warpzone edition helpers (JK2 Warpzone fork of JK2MV).
#pragma once

// Directory that holds base/assets0.pk3 (the "GameData" folder of a JK2
// installation): WARPZONE_DATA_JK2 from the Warpzone launcher, else the usual
// Steam/GOG locations. NULL if nothing was found.
const char *Sys_WarpzoneAssetsPath(void);

// Sends crash logs of earlier runs to the report endpoint (fire and forget).
void Sys_WarpzoneReportCrashes(void);

// Files a fault of this game (not a player's mistake) with the report endpoint,
// fire and forget, at most a few per run. No personal data in title or detail.
void Sys_WarpzoneReport(const char *title, const char *detail);
