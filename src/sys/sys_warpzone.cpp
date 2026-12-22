// Warpzone edition helpers (JK2 Warpzone fork of JK2MV). GPLv2, like JK2MV.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sys_warpzone.h"
#include "../qcommon/q_shared.h"

static int WZ_FileExists(const char *path) {
	FILE *f = fopen(path, "rb");
	if (!f) return 0;
	fclose(f);
	return 1;
}

// Accepts the GameData folder itself, its base/ folder or the game's root
// folder (the one Steam installs, which holds GameData/).
static int WZ_TryAssets(const char *dir, char *out, size_t outSize) {
	char test[MAX_OSPATH];
	if (!dir || !dir[0]) return 0;

	Com_sprintf(test, sizeof(test), "%s/base/assets0.pk3", dir);
	if (WZ_FileExists(test)) {
		Q_strncpyz(out, dir, (int)outSize);
		return 1;
	}
	Com_sprintf(test, sizeof(test), "%s/GameData/base/assets0.pk3", dir);
	if (WZ_FileExists(test)) {
		Com_sprintf(out, (int)outSize, "%s/GameData", dir);
		return 1;
	}
	Com_sprintf(test, sizeof(test), "%s/assets0.pk3", dir);
	if (WZ_FileExists(test)) {
		// dir is base/: its parent is GameData
		char parent[MAX_OSPATH];
		char *slash;
		Q_strncpyz(parent, dir, sizeof(parent));
		while (strlen(parent) > 1 && (parent[strlen(parent) - 1] == '/' || parent[strlen(parent) - 1] == '\\'))
			parent[strlen(parent) - 1] = 0;
		slash = strrchr(parent, '/');
		{
			char *bs = strrchr(parent, '\\');
			if (bs > slash) slash = bs;
		}
		if (slash) {
			*slash = 0;
			Q_strncpyz(out, parent, (int)outSize);
			return 1;
		}
	}
	return 0;
}

const char *Sys_WarpzoneAssetsPath(void) {
	static char found[MAX_OSPATH];
	const char *env;
	char guess[MAX_OSPATH];

	env = getenv("WARPZONE_DATA_JK2");
	if (WZ_TryAssets(env, found, sizeof(found))) return found;
	env = getenv("JK2_GAMEDATA");
	if (WZ_TryAssets(env, found, sizeof(found))) return found;

#ifdef _WIN32
	{
		static const char *roots[] = {
			"C:\\Program Files (x86)\\Steam\\steamapps\\common\\Jedi Outcast",
			"C:\\Program Files\\Steam\\steamapps\\common\\Jedi Outcast",
			"C:\\GOG Games\\Star Wars Jedi Knight II",
			"C:\\Program Files (x86)\\GOG Galaxy\\Games\\Star Wars Jedi Knight II",
			NULL
		};
		for (int i = 0; roots[i]; i++)
			if (WZ_TryAssets(roots[i], found, sizeof(found))) return found;
	}
#else
	{
		const char *home = getenv("HOME");
		static const char *rel[] = {
			".local/share/Steam/steamapps/common/Jedi Outcast",
			".steam/steam/steamapps/common/Jedi Outcast",
			".steam/debian-installation/steamapps/common/Jedi Outcast",
			".var/app/com.valvesoftware.Steam/.local/share/Steam/steamapps/common/Jedi Outcast",
			NULL
		};
		if (home) {
			for (int i = 0; rel[i]; i++) {
				Com_sprintf(guess, sizeof(guess), "%s/%s", home, rel[i]);
				if (WZ_TryAssets(guess, found, sizeof(found))) return found;
			}
		}
	}
#endif
	(void)guess;
	return NULL;
}

/*
 * Crash reports (Warpzone edition). JK2MV writes crashlog-<time>.txt into the
 * home directory when it crashes. On the next start a crash log that was not
 * reported yet goes to the Warpzone server (libwarpzone's wz_report_problem, on
 * a thread of its own: the game never waits for it) and is renamed to
 * *.reported. Only the version, the platform and the crash log go out; lines
 * with paths or arguments are left out.
 */
#include <mv_setup.h>
#include "../qcommon/qcommon.h"
#include "sys_public.h"
#include "sys_local.h"
#ifdef USE_WARPZONE
#include <string>
#include <thread>
#include <warpzone.h>
#endif

#ifdef USE_WARPZONE
static void WZ_SendReport(const char *kind, const char *title, const char *detail) {
	std::string k(kind), t(title), d(detail);
	std::thread([k, t, d]() {
		wz_report_problem(NULL, "jedi-outcast", JK2WZ_VERSION, k.c_str(), t.c_str(), d.c_str());
	}).detach();
}
#endif

void Sys_WarpzoneReportCrashes(void) {
#ifdef USE_WARPZONE
	const char *home = Sys_DefaultHomePath();
	const char **files;
	int numFiles = 0, i;

	if (!home || !home[0]) return;
	files = Sys_ListFiles(home, ".txt", NULL, &numFiles, qfalse);
	if (!files) return;

	for (i = 0; i < numFiles; i++) {
		char path[MAX_OSPATH], done[MAX_OSPATH];
		static char log[12000];
		char line[512];
		FILE *f;
		size_t used = 0;
		const char *homeEnv;

		if (Q_stricmpn(files[i], "crashlog-", 9)) continue;
		Com_sprintf(path, sizeof(path), "%s%c%s", home, PATH_SEP, files[i]);
		f = fopen(path, "rb");
		if (!f) continue;
		log[0] = 0;
		homeEnv = getenv("HOME");
		while (fgets(line, sizeof(line), f) && used + sizeof(line) < sizeof(log)) {
			// leave out what could identify the player
			if (!Q_stricmpn(line, "Process:", 8) || !Q_stricmpn(line, "Arguments:", 10) ||
				!Q_stricmpn(line, "Process ID:", 11) || strstr(line, "\\Users\\") || strstr(line, "/home/") ||
				strstr(line, "/Users/")) {
				continue;
			}
			if (homeEnv && homeEnv[0] && strstr(line, homeEnv)) continue;
			Q_strcat(log, sizeof(log), line);
			used = strlen(log);
		}
		fclose(f);

		Com_sprintf(done, sizeof(done), "%s.reported", path);
		rename(path, done);
		WZ_SendReport("crash", va("JK2 Warpzone %s crashed (%s)", JK2WZ_VERSION, PLATFORM_STRING), log);
		// one report per start
		break;
	}
	Sys_FreeFileList(files);
#endif
}

void Sys_WarpzoneReport(const char *title, const char *detail) {
#ifdef USE_WARPZONE
	static int sent;
	if (sent >= 3) return;
	sent++;
	WZ_SendReport("bug", title, va("%s (%s)\n%s", JK2WZ_VERSION, PLATFORM_STRING, detail));
#else
	(void)title; (void)detail;
#endif
}
