// Copyright (C) 2026 Warpzone. Licensed under GPLv2 like the rest of MVSDK.
//
// Warp state of a JK2 Warpzone game: what a seamless game switch saves when
// the players leave for another game, and restores when they come back.
//
//   wz_savestate <file>   (server console) writes <file>: a config that sets
//                         the mode, settings and map again and adds the same
//                         bots, plus one "//P" line per player with the
//                         scores (score, rounds won and lost, Bookends points).
//   g_wzRestore <file>    read at the next game start: every player who
//                         begins with the same name gets their scores back.
//                         Cleared once read, so later maps do not restore.

#include "g_local.h"

#define WZ_MAX_RESTORE	64

typedef struct {
	char	name[MAX_NETNAME];
	int		score, wins, losses, points, kills, round;
	qboolean used;
} wzRestore_t;

static wzRestore_t	wzRestore[WZ_MAX_RESTORE];
static int			wzRestoreCount;

static void WZ_Write(fileHandle_t f, const char *s) {
	trap_FS_Write(s, strlen(s), f);
}

static void WZ_WriteCvar(fileHandle_t f, const char *name) {
	char value[MAX_CVAR_VALUE_STRING];
	trap_Cvar_VariableStringBuffer(name, value, sizeof(value));
	WZ_Write(f, va("set %s \"%s\"\n", name, value));
}

// names go into "//P" lines separated by '\': keep them printable
static void WZ_CleanName(const char *in, char *out, int outSize) {
	int n = 0;
	for (; *in && n < outSize - 1; in++) {
		if (*in == '\\' || *in == '\n' || *in == '\r' || *in == '"' || *in == ';') continue;
		out[n++] = *in;
	}
	out[n] = 0;
}

void Svcmd_WzSaveState_f(void) {
	char path[MAX_QPATH], mapname[MAX_QPATH], name[MAX_NETNAME];
	fileHandle_t f;
	int i, players = 0;

	if (trap_Argc() < 2) {
		G_Printf("usage: wz_savestate <file>\n");
		return;
	}
	trap_Argv(1, path, sizeof(path));
	if (trap_FS_FOpenFile(path, &f, FS_WRITE) < 0 || !f) {
		G_Printf("wz_savestate: cannot write %s\n", path);
		return;
	}
	trap_Cvar_VariableStringBuffer("mapname", mapname, sizeof(mapname));

	WZ_Write(f, "// JK2 Warpzone warp state (written by wz_savestate)\n");
	WZ_WriteCvar(f, "g_gametype");
	WZ_WriteCvar(f, "g_bookends");
	WZ_WriteCvar(f, "g_bookendsTarget");
	WZ_WriteCvar(f, "g_bookendsFloor");
	WZ_WriteCvar(f, "fraglimit");
	WZ_WriteCvar(f, "timelimit");
	WZ_WriteCvar(f, "bot_minplayers");
	WZ_WriteCvar(f, "sv_maxclients");
	WZ_Write(f, "set g_wzQuickJoin 1\n");
	WZ_Write(f, va("set g_wzRestore \"%s\"\n", path));
	WZ_Write(f, va("map %s\n", mapname));

	for (i = 0; i < level.maxclients; i++) {
		gentity_t *ent = &g_entities[i];
		gclient_t *cl = ent->client;
		if (!ent->inuse || !cl || cl->pers.connected != CON_CONNECTED) continue;
		WZ_CleanName(cl->pers.netname, name, sizeof(name));
		if (ent->r.svFlags & SVF_BOT) {
			char userinfo[MAX_INFO_STRING];
			trap_GetUserinfo(i, userinfo, sizeof(userinfo));
			// the bot profile is found by its name; the same skill again
			WZ_Write(f, va("addbot \"%s\" %s\n", name, Info_ValueForKey(userinfo, "skill")));
		}
		WZ_Write(f, va("//P %s\\%i\\%i\\%i\\%i\\%i\\%i\\%i\n", name,
			cl->ps.persistant[PERS_SCORE], cl->sess.wins, cl->sess.losses,
			cl->pers.bookendsPoints, cl->pers.bookendsKills, cl->pers.bookendsRound,
			(ent->r.svFlags & SVF_BOT) ? 1 : 0));
		players++;
	}
	trap_FS_FCloseFile(f);
	G_Printf("Warpzone: warp state of %i player(s) on %s saved to %s\n", players, mapname, path);
	G_LogPrintf("WarpSave: %s %i players %s\n", mapname, players, path);
}

// G_InitGame: read the players of a warp state once
void WZ_RestoreInit(void) {
	char path[MAX_CVAR_VALUE_STRING];
	static char buf[16384];
	fileHandle_t f;
	int len;
	char *p;

	wzRestoreCount = 0;
	trap_Cvar_VariableStringBuffer("g_wzRestore", path, sizeof(path));
	if (!path[0]) return;
	trap_Cvar_Set("g_wzRestore", "");

	len = trap_FS_FOpenFile(path, &f, FS_READ);
	if (len <= 0 || !f) {
		if (f) trap_FS_FCloseFile(f);
		return;
	}
	if (len >= (int)sizeof(buf)) len = sizeof(buf) - 1;
	trap_FS_Read(buf, len, f);
	buf[len] = 0;
	trap_FS_FCloseFile(f);

	for (p = buf; p && *p; ) {
		char *eol = strchr(p, '\n');
		if (eol) *eol = 0;
		if (!Q_strncmp(p, "//P ", 4) && wzRestoreCount < WZ_MAX_RESTORE) {
			wzRestore_t *r = &wzRestore[wzRestoreCount];
			char *fields[8];
			int n = 0;
			char *q = p + 4;
			fields[n++] = q;
			while (*q && n < 8) {
				if (*q == '\\') {
					*q = 0;
					fields[n++] = q + 1;
				}
				q++;
			}
			if (n >= 7) {
				Q_strncpyz(r->name, fields[0], sizeof(r->name));
				r->score = atoi(fields[1]);
				r->wins = atoi(fields[2]);
				r->losses = atoi(fields[3]);
				r->points = atoi(fields[4]);
				r->kills = atoi(fields[5]);
				r->round = atoi(fields[6]);
				r->used = qfalse;
				wzRestoreCount++;
			}
		}
		p = eol ? eol + 1 : NULL;
	}
	G_Printf("Warpzone: warp state with %i player(s) from %s\n", wzRestoreCount, path);
}

// ClientBegin, after the spawn: the scores this player had before the switch
void WZ_RestoreClient(gentity_t *ent) {
	char name[MAX_NETNAME];
	gclient_t *cl = ent->client;
	int i;

	if (!wzRestoreCount || !cl) return;
	WZ_CleanName(cl->pers.netname, name, sizeof(name));
	for (i = 0; i < wzRestoreCount; i++) {
		wzRestore_t *r = &wzRestore[i];
		if (r->used || Q_stricmp(r->name, name)) continue;
		r->used = qtrue;
		cl->sess.wins = r->wins;
		cl->sess.losses = r->losses;
		cl->ps.persistant[PERS_SCORE] = r->score;
		if (Bookends_Active()) {
			cl->pers.bookendsPoints = r->points;
			cl->pers.bookendsKills = r->kills;
			cl->pers.bookendsRound = r->round > 0 ? r->round : 1;
			cl->ps.stats[STAT_BOOKENDS_POINTS] = r->points;
			cl->ps.stats[STAT_BOOKENDS_KILLS] = r->kills;
			cl->ps.persistant[PERS_SCORE] = r->wins;
		}
		G_LogPrintf("WarpRestore: %i \"%s\" score %i wins %i losses %i points %i kills %i\n",
			(int)(ent - g_entities), cl->pers.netname, cl->ps.persistant[PERS_SCORE],
			cl->sess.wins, cl->sess.losses, r->points, r->kills);
		CalculateRanks();
		ClientUserinfoChanged(ent - g_entities);
		return;
	}
}

// wz_ai <1|-1> (server console; the warp menu's Players page): one AI player more
// or less, now, and bot_minplayers so the game keeps that many players
void Svcmd_WzAi_f(void) {
	char arg[16];
	int humans, bots, max;

	trap_Argv(1, arg, sizeof(arg));
	humans = G_CountHumanPlayers(TEAM_FREE);
	bots = G_CountBotPlayers(TEAM_FREE);
	max = g_maxclients.integer - 1;	// G_CheckMinimumPlayers' limit in free for all
	if (atoi(arg) < 0) {
		if (bots <= 0 || !G_RemoveRandomBot(TEAM_FREE)) return;
		bots--;
	} else {
		if (humans + bots >= max) return;
		G_AddRandomBot(TEAM_FREE);
		bots++;
	}
	trap_Cvar_Set("bot_minplayers", va("%i", humans + bots));
	trap_Cvar_Set("wz_botFill", va("%i", humans + bots));
}

/*
 * Spectators of a Warpzone room (the engine marks their userinfo "wzwatch 1"):
 * they come in as spectators and cannot join a team.
 */
qboolean WZ_IsWatcherInfo(const char *userinfo) {
	return (qboolean)(atoi(Info_ValueForKey(userinfo, "wzwatch")) != 0);
}

qboolean WZ_IsWatcher(int clientNum) {
	char userinfo[MAX_INFO_STRING];
	if (clientNum < 0 || clientNum >= level.maxclients) return qfalse;
	trap_GetUserinfo(clientNum, userinfo, sizeof(userinfo));
	return WZ_IsWatcherInfo(userinfo);
}

/*
 * Drop-in, drop-out (Warpzone games, g_wzSeatBots 1): when a player leaves a
 * running match, a bot takes their seat under their name with their scores
 * ("<name> (AI)") and plays on. When the player comes back (same name) they
 * get the seat again with the scores the bot has made, and the bot leaves.
 * Bot fill (bot_minplayers) counts a seat bot like the player it stands in for.
 * Seats last for the map.
 */
#define WZ_MAX_SEATS	MAX_CLIENTS

typedef struct {
	qboolean	active;
	char		name[MAX_NETNAME];		// the player, colours stripped
	char		bot[MAX_NETNAME];		// the bot's name, colours stripped
	int			team;
	int			botClient;				// -1 until the bot begins
	int			pendingUntil;			// level.time until which the bot is on its way
	int			score, wins, losses, points, kills, round;
} wzSeat_t;

static wzSeat_t	wzSeats[WZ_MAX_SEATS];
vmCvar_t g_wzSeatBots;

static void WZ_PlainName(const char *in, char *out, int outSize) {
	Q_strncpyz(out, in, outSize);
	Q_CleanStr(out, (qboolean)(jk2startversion == VERSION_1_02));
}

static qboolean WZ_SeatsOn(void) {
	return (qboolean)(g_wzSeatBots.integer && g_wzQuickJoin.integer && !g_wzRanked.integer
		&& g_gametype.integer != GT_TOURNAMENT && !level.intermissiontime);
}

static void WZ_SeatTake(wzSeat_t *s, gclient_t *cl) {
	s->score = cl->ps.persistant[PERS_SCORE];
	s->wins = cl->sess.wins;
	s->losses = cl->sess.losses;
	s->points = cl->pers.bookendsPoints;
	s->kills = cl->pers.bookendsKills;
	s->round = cl->pers.bookendsRound;
}

static void WZ_SeatGive(wzSeat_t *s, gentity_t *ent) {
	gclient_t *cl = ent->client;
	cl->sess.wins = s->wins;
	cl->sess.losses = s->losses;
	cl->ps.persistant[PERS_SCORE] = s->score;
	if (Bookends_Active()) {
		cl->pers.bookendsPoints = s->points;
		cl->pers.bookendsKills = s->kills;
		cl->pers.bookendsRound = s->round > 0 ? s->round : 1;
		cl->ps.stats[STAT_BOOKENDS_POINTS] = s->points;
		cl->ps.stats[STAT_BOOKENDS_KILLS] = s->kills;
	}
	CalculateRanks();
	ClientUserinfoChanged(ent - g_entities);
}

qboolean WZ_IsSeatBot(int clientNum) {
	int i;
	for (i = 0; i < WZ_MAX_SEATS; i++) {
		if (wzSeats[i].active && wzSeats[i].botClient == clientNum) return qtrue;
	}
	return qfalse;
}

// seat bots playing (and with pending, those on their way)
int WZ_SeatBotCount(int team, qboolean pending) {
	int i, n = 0;
	for (i = 0; i < WZ_MAX_SEATS; i++) {
		wzSeat_t *s = &wzSeats[i];
		if (!s->active) continue;
		if (s->botClient < 0) {
			if (pending && s->pendingUntil > level.time && (team < 0 || s->team == team)) n++;
			continue;
		}
		if (team >= 0 && (int)level.clients[s->botClient].sess.sessionTeam != team) continue;
		n++;
	}
	return n;
}

// ClientDisconnect: a player leaves (a bot takes the seat), or a seat bot does
void WZ_SeatDropped(gentity_t *ent) {
	gclient_t *cl = ent->client;
	int num = ent - g_entities, i;
	wzSeat_t *s = NULL;
	char altname[MAX_NETNAME];

	for (i = 0; i < WZ_MAX_SEATS; i++) {
		if (wzSeats[i].active && wzSeats[i].botClient == num) {
			// the seat bot was kicked: the player still finds the scores it made
			WZ_SeatTake(&wzSeats[i], cl);
			wzSeats[i].botClient = -1;
			G_LogPrintf("Seat: bot of \"%s\" left\n", wzSeats[i].name);
			return;
		}
	}
	if (!WZ_SeatsOn() || (ent->r.svFlags & SVF_BOT) || cl->pers.connected != CON_CONNECTED) return;
	if (cl->sess.sessionTeam == TEAM_SPECTATOR) return;

	for (i = 0; i < WZ_MAX_SEATS; i++) {
		if (!wzSeats[i].active) { s = &wzSeats[i]; break; }
	}
	if (!s) return;
	memset(s, 0, sizeof(*s));
	s->active = qtrue;
	s->botClient = -1;
	s->team = cl->sess.sessionTeam;
	WZ_PlainName(cl->pers.netname, s->name, sizeof(s->name));
	WZ_SeatTake(s, cl);
	// "<name> (AI)", at most MAX_NETNAME with the colour reset
	Q_strncpyz(altname, s->name, sizeof(altname) - 8);
	Q_strcat(altname, sizeof(altname), " (AI)");
	WZ_PlainName(altname, s->bot, sizeof(s->bot));
	s->pendingUntil = level.time + 10000;
	G_AddSeatBot(s->team, altname);
	G_LogPrintf("Seat: \"%s\" left, a bot takes the seat (score %i, rounds won %i)\n", s->name, s->score, s->wins);
}

// ClientBegin: a seat bot starts with the player's scores; a player who comes
// back gets their seat again
void WZ_SeatBegin(gentity_t *ent) {
	gclient_t *cl = ent->client;
	char name[MAX_NETNAME];
	int num = ent - g_entities, i;

	WZ_PlainName(cl->pers.netname, name, sizeof(name));
	for (i = 0; i < WZ_MAX_SEATS; i++) {
		wzSeat_t *s = &wzSeats[i];
		if (!s->active) continue;
		if (ent->r.svFlags & SVF_BOT) {
			if (s->botClient < 0 && !Q_stricmp(s->bot, name)) {
				s->botClient = num;
				WZ_SeatGive(s, ent);
				G_LogPrintf("Seat: bot %i plays for \"%s\"\n", num, s->name);
				return;
			}
		} else if (!Q_stricmp(s->name, name) && cl->sess.sessionTeam != TEAM_SPECTATOR) {
			int bot = s->botClient;
			if (bot >= 0 && g_entities[bot].inuse && level.clients[bot].pers.connected == CON_CONNECTED) {
				WZ_SeatTake(s, &level.clients[bot]);
			}
			s->active = qfalse;
			s->botClient = -1;
			WZ_SeatGive(s, ent);
			if (bot >= 0) trap_DropClient(bot, "gave the seat back");
			G_LogPrintf("Seat: \"%s\" is back (score %i, rounds won %i)\n", s->name, s->score, s->wins);
			return;
		}
	}
}
