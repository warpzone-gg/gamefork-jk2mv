// Copyright (C) 2026 Warpzone. Licensed under GPLv2 like the rest of MVSDK.
//
// Warpzone achievements: the game decides who earned what and tells that
// player's client ("wzach <id>"); the client unlocks it on its own Warpzone
// account (offline too) and shows it. Bots earn nothing. The ids are the
// descriptor's [[achievements]] (packaging/warpzone/jedi-outcast.toml) and the
// engine's list (net_warpzone.cpp, "Achievements").

#include "g_local.h"

static const char *wzAchIds[WZACH_COUNT] = {
	"first-kill", "saber-throw", "lightning", "spree", "match-win",
	"bookends-round", "hat-trick", "duelist", "flag-capture", "together", "push-off"
};

static qboolean WZAch_IsHuman(gentity_t *ent) {
	int num;
	if (!ent || !ent->client || !ent->inuse) return qfalse;
	num = ent - g_entities;
	if (num >= 0 && num < 32 && (g_bookendsDebugHumans.integer & (1 << num))) return qtrue;	// test aid
	return (qboolean)!(ent->r.svFlags & SVF_BOT);
}

void WZ_Achieve(gentity_t *ent, wzAch_t ach) {
	gclient_t *cl;
	if (ach < 0 || ach >= WZACH_COUNT || !WZAch_IsHuman(ent)) return;
	cl = ent->client;
	if (cl->pers.wzAchSent & (1 << ach)) return;	// once per map is plenty: the kit knows the rest
	cl->pers.wzAchSent |= 1 << ach;
	G_LogPrintf("Achievement: %i %s \"%s\"\n", (int)(ent - g_entities), wzAchIds[ach], cl->pers.netname);
	if (!(ent->r.svFlags & SVF_BOT)) {
		trap_SendServerCommand(ent - g_entities, va("wzach %s", wzAchIds[ach]));
	}
}

// player_die: self was killed by attacker (already the pusher for falls)
void WZ_AchKill(gentity_t *self, gentity_t *attacker, int mod) {
	gclient_t *cl;
	if (level.warmupTime || level.intermissiontime || !self || !self->client) return;
	self->client->pers.wzSpree = 0;
	if (!attacker || attacker == self || !attacker->client || !attacker->inuse) return;
	if (g_gametype.integer >= GT_TEAM && OnSameTeam(self, attacker)) return;
	cl = attacker->client;
	cl->pers.wzSpree++;

	WZ_Achieve(attacker, WZACH_FIRST_KILL);
	if (mod == MOD_SABER && cl->ps.saberInFlight) WZ_Achieve(attacker, WZACH_SABER_THROW);
	if (mod == MOD_FORCE_DARK) WZ_Achieve(attacker, WZACH_LIGHTNING);
	if (mod == MOD_FALLING || mod == MOD_TRIGGER_HURT || mod == MOD_CRUSH) WZ_Achieve(attacker, WZACH_PUSH_OFF);
	if (cl->pers.wzSpree >= 5) WZ_Achieve(attacker, WZACH_SPREE);
	if (g_gametype.integer == GT_TOURNAMENT) WZ_Achieve(attacker, WZACH_DUELIST);
}

void WZ_AchBookendsWon(gentity_t *ent) {
	WZ_Achieve(ent, WZACH_BOOKENDS_ROUND);
	if (ent->client->sess.wins >= 3) WZ_Achieve(ent, WZACH_HAT_TRICK);
}

// LogExit: the match is over
void WZ_AchMatchEnd(void) {
	int i, humans = 0, playing = 0;
	gentity_t *ent;

	for (i = 0; i < level.maxclients; i++) {
		ent = &g_entities[i];
		if (!ent->inuse || !ent->client || ent->client->pers.connected != CON_CONNECTED) continue;
		if (ent->client->sess.sessionTeam == TEAM_SPECTATOR) continue;
		playing++;
		if (!(ent->r.svFlags & SVF_BOT)) humans++;
	}
	if (humans >= 2) {
		for (i = 0; i < level.maxclients; i++) {
			ent = &g_entities[i];
			if (!ent->inuse || !ent->client || ent->client->pers.connected != CON_CONNECTED) continue;
			if (ent->client->sess.sessionTeam == TEAM_SPECTATOR || (ent->r.svFlags & SVF_BOT)) continue;
			WZ_Achieve(ent, WZACH_TOGETHER);
		}
	}
	// first place, alone, against somebody (free-for-all, duel, Jedi Master)
	if (g_gametype.integer < GT_TEAM && playing >= 2 && level.numConnectedClients >= 2) {
		gclient_t *first = &level.clients[level.sortedClients[0]];
		gclient_t *second = &level.clients[level.sortedClients[1]];
		if (first->sess.sessionTeam != TEAM_SPECTATOR
			&& (second->sess.sessionTeam == TEAM_SPECTATOR || first->ps.persistant[PERS_SCORE] > second->ps.persistant[PERS_SCORE])) {
			WZ_Achieve(&g_entities[level.sortedClients[0]], WZACH_MATCH_WIN);
		}
	}
}

// rcon test aid: "wz_achtest <client> <id>" as if the game had decided it
void WZ_AchTest_f(void) {
	char a[64], b[64];
	int i, n;
	trap_Argv(1, a, sizeof(a));
	trap_Argv(2, b, sizeof(b));
	n = atoi(a);
	if (n < 0 || n >= level.maxclients) return;
	for (i = 0; i < WZACH_COUNT; i++) {
		if (!Q_stricmp(b, wzAchIds[i])) {
			g_entities[n].client->pers.wzAchSent &= ~(1 << i);
			WZ_Achieve(&g_entities[n], (wzAch_t)i);
		}
	}
}

// LogExit of a Warpzone ladder match (g_wzRanked, set by the host's engine):
// the humans in placement order, ties joined by '+', to the engine's
// wz_matchresult, which maps them to Warpzone accounts and reports the match.
// The score is the kills in a duel and the rounds won in Bookends.
void WZ_RankedMatchEnd(void) {
	char cmd[256];
	int i, prev = -99999, places = 0;
	if (!g_wzRanked.integer) return;
	Q_strncpyz(cmd, "wz_matchresult", sizeof(cmd));
	for (i = 0; i < level.numConnectedClients; i++) {
		int num = level.sortedClients[i];
		gentity_t *ent = &g_entities[num];
		int score;
		if (!ent->inuse || !ent->client || (ent->r.svFlags & SVF_BOT)) continue;
		score = ent->client->sess.sessionTeam == TEAM_SPECTATOR ? -99998 : ent->client->ps.persistant[PERS_SCORE];
		Q_strcat(cmd, sizeof(cmd), va(places && score == prev ? "+%i" : " %i", num));
		G_LogPrintf("Ranked: %i score %i \"%s\"\n", num, score, ent->client->pers.netname);
		prev = score;
		places++;
	}
	if (places) trap_SendConsoleCommand(EXEC_APPEND, va("%s\n", cmd));
}
