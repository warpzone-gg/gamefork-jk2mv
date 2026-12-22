// Copyright (C) 2026 Warpzone. Licensed under GPLv2 like the rest of MVSDK.
//
// "Bookends" -- a free-for-all variant for humans and bots (g_gametype 0 with
// g_bookends 1).
//
// Every player plays their own rounds:
//  * The FIRST kill of a round must be a human player.
//  * The kill that reaches the round target (g_bookendsTarget, default 5
//    points) must be a human player as well. Kills in between may be bots.
//  * Every kill is +1 point, every death (by anyone, or a suicide) -1 point.
//  * A first or final kill on a bot, or falling to -3 points (g_bookendsFloor),
//    loses the round. Reaching the target with a human kill wins it.
//  * Either way that player's next round starts at once (0 points, no kills).
//
// Rounds won and lost are kept in the session (sess.wins / sess.losses), so
// they survive map changes; the scoreboard score is the number of rounds won.

#include "g_local.h"

vmCvar_t g_bookends;
vmCvar_t g_bookendsTarget;
vmCvar_t g_bookendsFloor;
vmCvar_t g_bookendsDebugHumans;	// test aid: bitmask of client numbers counted as human even if they are bots
vmCvar_t g_wzRanked;		// a Warpzone ladder match: LogExit reports the placements
vmCvar_t g_wzQuickJoin;		// Warpzone games: players spawn without the force-setup screen

qboolean Bookends_Active(void) {
	return (qboolean)(g_bookends.integer && g_gametype.integer == GT_FFA);
}

static int Bookends_Target(void) {
	return g_bookendsTarget.integer > 0 ? g_bookendsTarget.integer : 5;
}

static int Bookends_Floor(void) {
	// stored positive or negative, means "-N points loses"
	int f = g_bookendsFloor.integer;
	if (f == 0) f = 3;
	return f < 0 ? f : -f;
}

static qboolean Bookends_IsHuman(gentity_t *ent) {
	int num;
	if (!ent || !ent->client) return qfalse;
	num = ent - g_entities;
	if (num >= 0 && num < 32 && (g_bookendsDebugHumans.integer & (1 << num))) return qtrue;
	return (qboolean)!(ent->r.svFlags & SVF_BOT);
}

static void Bookends_Sync(gentity_t *ent) {
	gclient_t *cl = ent->client;
	cl->ps.stats[STAT_BOOKENDS_POINTS] = cl->pers.bookendsPoints;
	cl->ps.stats[STAT_BOOKENDS_KILLS] = cl->pers.bookendsKills;
	cl->ps.persistant[PERS_SCORE] = cl->sess.wins;
}

static void Bookends_ResetRun(gentity_t *ent) {
	ent->client->pers.bookendsPoints = 0;
	ent->client->pers.bookendsKills = 0;
	ent->client->pers.bookendsRound++;
	Bookends_Sync(ent);
}

static void Bookends_EndRound(gentity_t *ent, qboolean won, const char *reason) {
	gclient_t *cl = ent->client;
	char why[128];
	int clientNum = ent - g_entities;

	Q_strncpyz(why, reason, sizeof(why));	// reason may live in va()'s buffer
	if (won) {
		cl->sess.wins++;
		WZ_AchBookendsWon(ent);
		trap_SendServerCommand(clientNum, va("cp \"" S_COLOR_GREEN "ROUND WON!\n" S_COLOR_WHITE "%s\n\nRounds won: %i\n\"", why, cl->sess.wins));
		trap_SendServerCommand(-1, va("print \"%s" S_COLOR_GREEN " wins a round" S_COLOR_WHITE " (%s). Rounds won: %i\n\"", cl->pers.netname, why, cl->sess.wins));
	} else {
		cl->sess.losses++;
		trap_SendServerCommand(clientNum, va("cp \"" S_COLOR_RED "ROUND LOST\n" S_COLOR_WHITE "%s\n\nNext round starts now.\n\"", why));
		trap_SendServerCommand(-1, va("print \"%s" S_COLOR_RED " loses a round" S_COLOR_WHITE " (%s).\n\"", cl->pers.netname, why));
	}
	G_LogPrintf("Bookends: %i %s \"%s\" round %i: %s (wins %i, losses %i)\n", clientNum,
		won ? "won" : "lost", cl->pers.netname, cl->pers.bookendsRound, why, cl->sess.wins, cl->sess.losses);

	Bookends_ResetRun(ent);
	CalculateRanks();
	ClientUserinfoChanged(clientNum);	// wins/losses are in the client's configstring (scoreboard)
}

static void Bookends_Hint(gentity_t *ent) {
	gclient_t *cl = ent->client;
	int target = Bookends_Target();
	const char *next;

	if (cl->pers.bookendsKills == 0) {
		next = S_COLOR_YELLOW "First kill: a HUMAN player";
	} else if (cl->pers.bookendsPoints + 1 >= target) {
		next = S_COLOR_YELLOW "Final kill: a HUMAN player";
	} else {
		next = S_COLOR_WHITE "Next kill: anyone (bots allowed)";
	}
	trap_SendServerCommand(ent - g_entities, va("cp \"%i / %i points\n%s\n\"", cl->pers.bookendsPoints, target, next));
}

// Called from player_die instead of the normal scoring.
void Bookends_PlayerDied(gentity_t *self, gentity_t *attacker) {
	if (level.warmupTime || level.intermissiontime) {
		return;
	}

	// the killer's side
	if (attacker && attacker != self && attacker->client && attacker->inuse) {
		gclient_t *cl = attacker->client;
		qboolean human = Bookends_IsHuman(self);
		qboolean first = (qboolean)(cl->pers.bookendsKills == 0);

		cl->pers.bookendsKills++;
		cl->pers.bookendsPoints++;

		if (first && !human) {
			Bookends_EndRound(attacker, qfalse, "your first kill was a bot");
		} else if (cl->pers.bookendsPoints >= Bookends_Target()) {
			if (human) {
				Bookends_EndRound(attacker, qtrue, "final kill on a human");
			} else {
				Bookends_EndRound(attacker, qfalse, "your final kill was a bot");
			}
		} else {
			Bookends_Sync(attacker);
			if (!(attacker->r.svFlags & SVF_BOT)) {
				Bookends_Hint(attacker);
			}
		}
	}

	// the victim's side: every death costs a point
	if (self && self->client) {
		self->client->pers.bookendsPoints--;
		if (self->client->pers.bookendsPoints <= Bookends_Floor()) {
			Bookends_EndRound(self, qfalse, va("fell to %i points", Bookends_Floor()));
		} else {
			Bookends_Sync(self);
		}
	}
}

void Bookends_ClientBegin(gentity_t *ent) {
	if (!Bookends_Active() || !ent->client) {
		return;
	}
	ent->client->pers.bookendsPoints = 0;
	ent->client->pers.bookendsKills = 0;
	if (ent->client->pers.bookendsRound <= 0) {
		ent->client->pers.bookendsRound = 1;
	}
	Bookends_Sync(ent);
	CalculateRanks();
}

void Bookends_ClientEndFrame(gentity_t *ent) {
	if (!Bookends_Active() || !ent->client) {
		return;
	}
	Bookends_Sync(ent);
}
