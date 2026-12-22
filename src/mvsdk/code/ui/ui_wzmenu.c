// Copyright (C) 2026 Warpzone. Licensed under GPLv2 like the rest of MVSDK.
//
// JK2 Warpzone: the warp menu (docs/warpzone-game.md section 8). In warp mode
// (wz_warpMode 1, set by the engine) Esc / START opens it instead of the
// original in-game menu: the game-mode summary on top, one tile per seat
// (players, AI, free), and the five actions every Warpzone game has, with the
// same keys and controller buttons:
//
//   Esc/Enter (A)  Resume          M (Y)  Change mode
//   G (X)          Switch game     P (RB) Players
//   Q (B) held 0.8 s with a ring   Quit to menu (leaves warp mode)
//
// The layout is in ui/jk2mv/warpmenu.menu (warpMenu, warpModeMenu,
// warpPlayersMenu); this file draws the owner-drawn parts, takes the keys and
// times the held action. Labels and the hold time come from the kit
// (wz_warp_menu_bindings_json, through the engine's wz_wmLabels / wz_wmHoldMs).
// Controller buttons arrive in XInput order as JOY0.. (sdl_input.cpp: SDL game
// controllers mapped, raw joysticks as they are). Glyphs: keycaps, or the
// controller's buttons while one is used (wz_hints 2, wz_padFamily), images in
// gfx/wz/pad/ (scripts/gen-glyphs.sh). Ownerdraw 303 is the hint bar of our
// menus. Our text goes through UI_WZ_Tr (the engine's WZ_Tr, six languages).

#include "ui_local.h"

#define WZM_RESUME		0
#define WZM_CHANGE		1
#define WZM_SWITCH		2
#define WZM_PLAYERS		3
#define WZM_QUIT		4
#define WZM_COUNT		5

#define WZ_MAX_TILES	16

static int		wzHoldKey;		// the key that holds "Quit to menu" (0: none)
static int		wzHoldStart;

// glyphs (the kit's, rendered into gfx/wz/pad/ by scripts/gen-glyphs.sh): keycaps
// for the keyboard, the controller's buttons while a controller is used
static const char *wzKeyGlyphs[WZM_COUNT] = { "esc", "M", "G", "P", "Q" };
static const char *wzPadGlyphs[WZM_COUNT] = { "south", "north", "west", "rb", "east" };
static const char *wzPages[] = { "warpMenu", "warpModeMenu", "warpPlayersMenu", "warpSwitchMenu" };

static const vec4_t wzTeal = { 0.2f, 0.9f, 0.85f, 1 };
static const vec4_t wzWhite = { 1, 1, 1, 1 };
static const vec4_t wzGrey = { 0.7f, 0.7f, 0.75f, 1 };
static const vec4_t wzDim = { 0, 0, 0, 0.55f };

// our own UI text in the player's language (the engine's WZ_Tr, docs: tools/i18n.py)
static const char *UI_WZ_Tr(const char *en) {
	static char bufs[8][256];
	static int next;
	char *b = bufs[next++ & 7];
	trap_SP_GetStringTextString( va( "WZ:%s", en ), b, sizeof( bufs[0] ) );
	return b[0] ? b : en;
}

// 0 no hints (mouse), 1 keycaps, 2 controller glyphs (the kit's input tracker)
static int UI_WZ_Hints(void) {
	return (int)trap_Cvar_VariableValue( "wz_hints" );
}

// width / height of a glyph image (gfx/wz/pad/sizes.txt)
static float UI_WZ_GlyphAspect(const char *name) {
	static const char *wide[] = { "lb", "rb", "lt", "rt", "esc", "enter", "tab", "backspace", "space" };
	static const float aspect[] = { 1.5f, 1.5f, 1.09f, 1.09f, 1.23f, 1.41f, 1.41f, 1.41f, 2.2f };
	int i;
	for ( i = 0; i < (int)ARRAY_LEN( wide ); i++ ) {
		if ( !Q_stricmp( name, wide[i] ) ) return aspect[i];
	}
	return 1.0f;
}

// draws a glyph h tall at x (left), centred on cy; returns its width
static float UI_WZ_DrawGlyphImage(float x, float cy, float h, const char *name, qboolean pad) {
	static char names[48][64];
	static qhandle_t shaders[48];
	static int count;
	char path[64];
	char fam[16];
	float w = h * UI_WZ_GlyphAspect( name );
	int i;

	if ( pad ) {
		trap_Cvar_VariableStringBuffer( "wz_padFamily", fam, sizeof( fam ) );
		if ( !fam[0] ) Q_strncpyz( fam, "xbox", sizeof( fam ) );
		Com_sprintf( path, sizeof( path ), "gfx/wz/pad/%s/%s", fam, name );
	} else {
		Com_sprintf( path, sizeof( path ), "gfx/wz/pad/key/%s", name );
	}
	for ( i = 0; i < count; i++ ) {
		if ( !strcmp( names[i], path ) ) break;
	}
	if ( i == count ) {
		if ( count == ARRAY_LEN( names ) ) count = 0;
		i = count++;
		Q_strncpyz( names[i], path, sizeof( names[i] ) );
		shaders[i] = trap_R_RegisterShaderNoMip( path );
	}
	trap_R_SetColor( NULL );
	uiInfo.uiDC.drawHandlePic( x, cy - h / 2, w, h, shaders[i] );
	return w;
}

static qboolean UI_WZ_InGame(void) {
	uiClientState_t cs;
	if ( !trap_Cvar_VariableValue( "wz_warpMode" ) ) return qfalse;
	trap_GetClientState( &cs );
	return (qboolean)( cs.connState == CA_ACTIVE );
}

static qboolean UI_WZ_Visible(const char *name) {
	menuDef_t *m = Menus_FindByName( name );
	return (qboolean)( m && ( m->window.flags & WINDOW_VISIBLE ) );
}

static qboolean UI_WZ_IsPage(const char *name) {
	int i;
	for ( i = 0; i < (int)ARRAY_LEN( wzPages ); i++ ) {
		if ( !Q_stricmp( name, wzPages[i] ) ) return qtrue;
	}
	return qfalse;
}

// the kit's label of an action, in the player's language
static const char *UI_WZ_Label(int action) {
	static char labels[512];
	static char out[WZM_COUNT][64];
	static const char *fallback[WZM_COUNT] = { "Resume", "Change mode", "Switch game", "Players", "Quit to menu" };	// UI_WZ_Tr
	const char *p;
	int i, n;

	trap_Cvar_VariableStringBuffer( "wz_wmLabels", labels, sizeof( labels ) );
	p = labels;
	for ( i = 0; i < WZM_COUNT; i++ ) {
		n = 0;
		while ( *p && *p != '|' && n < 63 ) out[i][n++] = *p++;
		out[i][n] = 0;
		if ( *p == '|' ) p++;
		if ( !out[i][0] ) Q_strncpyz( out[i], UI_WZ_Tr( fallback[i] ), sizeof( out[i] ) );
	}
	return out[action];
}

static int UI_WZ_HoldMs(void) {
	int ms = (int)trap_Cvar_VariableValue( "wz_wmHoldMs" );
	return ms > 0 ? ms : 800;
}

// the warp menu, from Esc / START in warp mode (_UI_SetActiveMenu)
qboolean UI_WZ_OpenWarpMenu(void) {
	if ( !trap_Cvar_VariableValue( "wz_warpMode" ) || !Menus_FindByName( "warpMenu" ) ) return qfalse;
	trap_Key_SetCatcher( KEYCATCH_UI );
	Menus_CloseAll();
	Menus_ActivateByName( "warpMenu" );
	wzHoldKey = 0;
	return qtrue;
}

static void UI_WZ_Resume(void) {
	wzHoldKey = 0;
	trap_Key_SetCatcher( trap_Key_GetCatcher() & ~KEYCATCH_UI );
	trap_Key_ClearStates();
	trap_Cvar_Set( "cl_paused", "0" );
	Menus_CloseAll();
}

static void UI_WZ_OpenPage(const char *name) {
	wzHoldKey = 0;
	Menus_CloseAll();
	Menus_ActivateByName( name );
}

static void UI_WZ_Do(int action) {
	trap_S_StartLocalSound( trap_S_RegisterSound( "sound/interface/button1.wav" ), CHAN_LOCAL_SOUND );
	switch ( action ) {
	case WZM_RESUME:	UI_WZ_Resume(); break;
	case WZM_CHANGE:	UI_WZ_OpenPage( "warpModeMenu" ); break;
	case WZM_SWITCH:	UI_WZ_OpenPage( "warpSwitchMenu" ); break;
	case WZM_PLAYERS:	UI_WZ_OpenPage( "warpPlayersMenu" ); break;
	case WZM_QUIT:
		wzHoldKey = 0;
		Menus_CloseAll();
		trap_Key_SetCatcher( trap_Key_GetCatcher() & ~KEYCATCH_UI );
		trap_Cvar_Set( "cl_paused", "0" );
		trap_Cmd_ExecuteText( EXEC_APPEND, "wz_warp_quit\n" );
		break;
	}
}

static int UI_WZ_ActionOfKey(int key) {
	switch ( key ) {
	case A_ESCAPE: case A_ENTER: case A_KP_ENTER: case A_JOY0: case A_JOY7:	return WZM_RESUME;
	case A_LOW_M: case A_CAP_M: case A_JOY3:									return WZM_CHANGE;
	case A_LOW_G: case A_CAP_G: case A_JOY2:									return WZM_SWITCH;
	case A_LOW_P: case A_CAP_P: case A_JOY5:									return WZM_PLAYERS;
	case A_LOW_Q: case A_CAP_Q: case A_JOY1:									return WZM_QUIT;
	}
	return -1;
}

// keys while a warp menu page is open in the game; qtrue: taken
qboolean UI_WZ_KeyEvent(int key, qboolean down) {
	menuDef_t *menu;
	int action;

	if ( !UI_WZ_InGame() ) return qfalse;
	menu = Menu_GetFocused();
	if ( !menu ) return qfalse;

	if ( !down ) {
		if ( wzHoldKey && key == wzHoldKey ) wzHoldKey = 0;	// let go before the time: nothing
		return qfalse;
	}
	if ( key & K_CHAR_FLAG ) {
		return (qboolean)!Q_stricmp( menu->window.name, "warpMenu" );
	}

	if ( Q_stricmp( menu->window.name, "warpMenu" ) ) {
		// a page (or a menu opened from one): Esc / (B) goes back to the warp menu
		if ( key == A_ESCAPE || ( key == A_JOY1 && UI_WZ_IsPage( menu->window.name ) ) ) {
			trap_S_StartLocalSound( trap_S_RegisterSound( "sound/interface/esc.wav" ), CHAN_LOCAL_SOUND );
			UI_WZ_OpenPage( "warpMenu" );
			return qtrue;
		}
		return qfalse;
	}

	action = UI_WZ_ActionOfKey( key );
	if ( action < 0 ) return qfalse;	// the mouse and the rest: the menu's items
	if ( action == WZM_QUIT ) {
		if ( !wzHoldKey ) {
			wzHoldKey = key;
			wzHoldStart = uiInfo.uiDC.realTime;
		}
		return qtrue;
	}
	UI_WZ_Do( action );
	return qtrue;
}

// "uiScript wzMenu <action>" from the menu files
void UI_WZ_Script(const char **args) {
	const char *what;
	if ( !String_Parse( args, &what ) ) return;

	if ( !Q_stricmp( what, "resume" ) ) UI_WZ_Do( WZM_RESUME );
	else if ( !Q_stricmp( what, "mode" ) ) UI_WZ_Do( WZM_CHANGE );
	else if ( !Q_stricmp( what, "switch" ) ) UI_WZ_Do( WZM_SWITCH );
	else if ( !Q_stricmp( what, "players" ) ) UI_WZ_Do( WZM_PLAYERS );
	else if ( !Q_stricmp( what, "hold" ) ) {
		// the mouse on "Quit to menu": held as long as the button is down
		if ( !wzHoldKey ) {
			wzHoldKey = A_MOUSE1;
			wzHoldStart = uiInfo.uiDC.realTime;
		}
	} else if ( !Q_stricmp( what, "back" ) ) {
		trap_S_StartLocalSound( trap_S_RegisterSound( "sound/interface/esc.wav" ), CHAN_LOCAL_SOUND );
		if ( UI_WZ_InGame() ) {
			UI_WZ_OpenPage( "warpMenu" );
		} else {
			menuDef_t *menu = Menu_GetFocused();	// outside warp mode: just this page
			if ( menu ) Menus_CloseByName( menu->window.name );
		}
	} else if ( !Q_stricmp( what, "spectate" ) ) {
		uiClientState_t cs;
		char info[MAX_INFO_STRING];
		trap_GetClientState( &cs );
		trap_GetConfigString( CS_PLAYERS + cs.clientNum, info, sizeof( info ) );
		trap_Cmd_ExecuteText( EXEC_APPEND, atoi( Info_ValueForKey( info, "t" ) ) == TEAM_SPECTATOR ? "team free\n" : "team spectator\n" );
	} else if ( !Q_stricmp( what, "setup" ) ) {
		Menus_CloseAll();
		Menus_ActivateByName( "ingame_player" );
		UI_UpdateForce( qtrue );
	}
}

// every frame, before the menus are painted: the held action, the dimmed game
void UI_WZ_Frame(int realtime) {
	int i;
	qboolean open = qfalse;

	if ( !UI_WZ_InGame() ) {
		wzHoldKey = 0;
		return;
	}
	for ( i = 0; i < (int)ARRAY_LEN( wzPages ); i++ ) {
		if ( UI_WZ_Visible( wzPages[i] ) ) open = qtrue;
	}
	if ( !open ) {
		wzHoldKey = 0;
		return;
	}
	// the game frame behind, dimmed (the whole screen, also beyond 4:3)
	trap_R_SetColor( wzDim );
	trap_R_DrawStretchPic( -320, -240, 1280, 960, 0, 0, 0, 0, uiInfo.uiDC.whiteShader );
	trap_R_SetColor( NULL );

	if ( wzHoldKey ) {
		menuDef_t *menu = Menu_GetFocused();
		if ( !menu || Q_stricmp( menu->window.name, "warpMenu" ) || !trap_Key_IsDown( wzHoldKey ) ) {
			wzHoldKey = 0;
		} else if ( realtime - wzHoldStart >= UI_WZ_HoldMs() ) {
			UI_WZ_Do( WZM_QUIT );
		}
	}
}

// ------------------------------------------------------------------ drawing

static void UI_WZ_Text(float x, float y, float scale, const vec4_t color, const char *text, int font) {
	uiInfo.uiDC.drawText( x, y, scale, color, text, 0, 0, ITEM_TEXTSTYLE_SHADOWED, font );
}

// cut text to a width (with "..")
static const char *UI_WZ_Fit(const char *text, float width, float scale, int font) {
	static char buf[128];
	int n;
	Q_strncpyz( buf, text, sizeof( buf ) );
	if ( uiInfo.uiDC.textWidth( buf, scale, font ) <= width ) return buf;
	for ( n = strlen( buf ); n > 1; n-- ) {
		buf[n - 1] = 0;
		Q_strcat( buf, sizeof( buf ), ".." );
		if ( uiInfo.uiDC.textWidth( buf, scale, font ) <= width ) return buf;
		buf[n - 1] = 0;
	}
	return buf;
}

static const char *UI_WZ_MapName(const char *map) {
	static const char *ids[] = { "ffa_bespin", "ffa_deathstar", "ffa_imperial", "ffa_ns_hideout", "ffa_ns_streets", "ffa_raven", "ffa_yavin" };
	static const char *names[] = { "Bespin", "Death Star", "Imperial", "Nar Shaddaa Hideout", "Nar Shaddaa Streets", "Raven", "Yavin" };
	int i;
	for ( i = 0; i < (int)ARRAY_LEN( ids ); i++ ) {
		if ( !Q_stricmp( map, ids[i] ) ) return names[i];
	}
	return map;
}

typedef struct {
	char		name[MAX_NAME_LENGTH];
	int			kind;		// 0 you, 1 a human, 2 AI, 3 free
	int			skill;
	int			team;
	int			wins, losses;
	char		model[64];
} wzTile_t;

// one tile per seat: the players (you first), then the free seats
static int UI_WZ_Tiles(wzTile_t *tiles, int max, int *freeSeats, int *humans, int *ais) {
	uiClientState_t cs;
	char info[MAX_INFO_STRING];
	int i, n = 0, maxClients, pass;

	trap_GetClientState( &cs );
	trap_GetConfigString( CS_SERVERINFO, info, sizeof( info ) );
	maxClients = atoi( Info_ValueForKey( info, "sv_maxclients" ) );
	if ( maxClients <= 0 || maxClients > MAX_CLIENTS ) maxClients = MAX_CLIENTS;
	*freeSeats = maxClients;
	*humans = *ais = 0;
	for ( pass = 0; pass < 2; pass++ ) {
		for ( i = 0; i < maxClients; i++ ) {
			wzTile_t *t;
			const char *skill;
			if ( ( pass == 0 ) != ( i == cs.clientNum ) ) continue;
			trap_GetConfigString( CS_PLAYERS + i, info, sizeof( info ) );
			if ( !info[0] ) continue;
			( *freeSeats )--;
			skill = Info_ValueForKey( info, "skill" );
			if ( skill[0] ) ( *ais )++;
			else ( *humans )++;
			if ( n >= max ) continue;
			t = &tiles[n++];
			Q_strncpyz( t->name, Info_ValueForKey( info, "n" ), sizeof( t->name ) );
			Q_CleanStr( t->name, qtrue );
			t->kind = i == cs.clientNum ? 0 : skill[0] ? 2 : 1;
			t->skill = atoi( skill );
			t->team = atoi( Info_ValueForKey( info, "t" ) );
			t->wins = atoi( Info_ValueForKey( info, "w" ) );
			t->losses = atoi( Info_ValueForKey( info, "l" ) );
			Q_strncpyz( t->model, Info_ValueForKey( info, "model" ), sizeof( t->model ) );
		}
	}
	return n;
}

// the game-mode summary: "Bookends - Bespin - first to 5 points" and a second line
static void UI_WZ_DrawSummary(float x, float y, float w, float h) {
	static const char *gametypes[] = { "Free For All", "Holocron", "Jedi Master", "Duel", "Single Player", "Team FFA", "Siege", "Capture the Flag", "Capture the Ysalamiri" };
	char info[MAX_INFO_STRING], line[256], code[64];
	wzTile_t tiles[1];
	int gt, freeSeats, humans, ais;
	qboolean bookends, hover;
	const char *mode, *goal;

	trap_GetConfigString( CS_SERVERINFO, info, sizeof( info ) );
	gt = atoi( Info_ValueForKey( info, "g_gametype" ) );
	bookends = (qboolean)( atoi( Info_ValueForKey( info, "g_bookends" ) ) != 0 );
	mode = UI_WZ_Tr( bookends ? "Bookends" : ( gt >= 0 && gt < (int)ARRAY_LEN( gametypes ) ) ? gametypes[gt] : "Free For All" );
	if ( bookends ) {
		int target = atoi( Info_ValueForKey( info, "g_bookendsTarget" ) );
		goal = va( UI_WZ_Tr( "first to %i points" ), target > 0 ? target : 5 );
	} else if ( atoi( Info_ValueForKey( info, "fraglimit" ) ) > 0 ) {
		goal = va( UI_WZ_Tr( "%i kills wins" ), atoi( Info_ValueForKey( info, "fraglimit" ) ) );
	} else {
		goal = UI_WZ_Tr( "no kill limit" );
	}
	Com_sprintf( line, sizeof( line ), "%s  -  %s  -  %s", mode, UI_WZ_MapName( Info_ValueForKey( info, "mapname" ) ), goal );

	hover = (qboolean)( uiInfo.uiDC.cursorx >= x && uiInfo.uiDC.cursorx <= x + w && uiInfo.uiDC.cursory >= y && uiInfo.uiDC.cursory <= y + h
		&& Menu_GetFocused() && !Q_stricmp( Menu_GetFocused()->window.name, "warpMenu" ) );
	{
		vec4_t bg = { 0.0f, 0.08f, 0.12f, 0.8f };
		if ( hover ) bg[1] = 0.16f, bg[2] = 0.22f;
		uiInfo.uiDC.fillRect( x, y, w, h, bg );
		uiInfo.uiDC.drawRect( x, y, w, h, 1, wzTeal );
	}
	UI_WZ_Text( x + 12, y + 6, 0.9f, wzWhite, UI_WZ_Fit( line, w - 24, 0.9f, 2 ), 2 );

	UI_WZ_Tiles( tiles, 0, &freeSeats, &humans, &ais );
	trap_Cvar_VariableStringBuffer( "wz_code", code, sizeof( code ) );
	if ( code[0] ) Com_sprintf( line, sizeof( line ), UI_WZ_Tr( "Online, room code %s" ), code );
	else if ( trap_Cvar_VariableValue( "wz_inRoom" ) ) Q_strncpyz( line, UI_WZ_Tr( "Online" ), sizeof( line ) );
	else Q_strncpyz( line, UI_WZ_Tr( "On this computer" ), sizeof( line ) );
	Q_strcat( line, sizeof( line ), "  -  " );
	Q_strcat( line, sizeof( line ), va( UI_WZ_Tr( "Players: %i, AI: %i, free: %i" ), humans, ais, freeSeats ) );
	UI_WZ_Text( x + 12, y + 30, 0.6f, wzGrey, UI_WZ_Fit( line, w - 24, 0.6f, 1 ), 1 );
}

static void UI_WZ_DrawTile(float x, float y, float w, float h, const wzTile_t *t, qboolean bookends, int freeCount) {
	static const vec4_t bars[4] = {
		{ 0.2f, 0.9f, 0.85f, 1 },	// you
		{ 0.4f, 0.55f, 1.0f, 1 },	// a human
		{ 0.95f, 0.6f, 0.2f, 1 },	// AI
		{ 0.35f, 0.35f, 0.4f, 1 }	// free
	};
	vec4_t bg = { 0.05f, 0.05f, 0.1f, 0.85f };
	const char *l1, *l2, *l3;
	char model[64];
	int kind = t ? t->kind : 3;
	float tw = w - 16;

	if ( kind == 3 ) bg[3] = 0.5f;
	uiInfo.uiDC.fillRect( x, y, w, h, bg );
	uiInfo.uiDC.fillRect( x, y, 4, h, bars[kind] );
	if ( kind == 0 ) uiInfo.uiDC.drawRect( x, y, w, h, 1, bars[0] );

	if ( !t ) {
		l1 = freeCount > 1 ? va( UI_WZ_Tr( "%i free seats" ), freeCount ) : UI_WZ_Tr( "Free seat" );
		UI_WZ_Text( x + 10, y + 6, 0.6f, wzGrey, l1, 1 );
		UI_WZ_Text( x + 10, y + 22, 0.5f, wzGrey, UI_WZ_Tr( "open for a player or AI" ), 1 );
		return;
	}
	Q_strncpyz( model, t->model, sizeof( model ) );
	if ( strchr( model, '/' ) ) *strchr( model, '/' ) = 0;
	if ( model[0] >= 'a' && model[0] <= 'z' ) model[0] += 'A' - 'a';

	l1 = t->name;
	if ( kind == 0 ) l2 = UI_WZ_Tr( trap_Cvar_VariableValue( "in_joystick" ) ? "You - keyboard, controller" : "You - keyboard and mouse" );
	else if ( kind == 1 ) l2 = UI_WZ_Tr( "Player - online" );
	else l2 = va( UI_WZ_Tr( "AI - level %i" ), t->skill > 0 ? t->skill : 1 );
	if ( t->team == TEAM_SPECTATOR ) l3 = va( UI_WZ_Tr( "%s - spectating" ), model );
	else if ( bookends ) l3 = va( UI_WZ_Tr( "%s - won %i, lost %i" ), model, t->wins, t->losses );
	else l3 = va( UI_WZ_Tr( "%s - playing" ), model );

	UI_WZ_Text( x + 10, y + 4, 0.65f, wzWhite, UI_WZ_Fit( l1, tw, 0.65f, 1 ), 1 );
	UI_WZ_Text( x + 10, y + 20, 0.5f, bars[kind], UI_WZ_Fit( l2, tw, 0.5f, 1 ), 1 );
	UI_WZ_Text( x + 10, y + 34, 0.5f, wzGrey, UI_WZ_Fit( l3, tw, 0.5f, 1 ), 1 );
}

static void UI_WZ_DrawTiles(float x, float y, float w, float h) {
	wzTile_t tiles[WZ_MAX_TILES];
	char info[MAX_INFO_STRING];
	int n, freeSeats, humans, ais, total, i, cols = 4, rows;
	float gap = 6, tw, th;
	qboolean bookends;

	trap_GetConfigString( CS_SERVERINFO, info, sizeof( info ) );
	bookends = (qboolean)( atoi( Info_ValueForKey( info, "g_bookends" ) ) != 0 );
	n = UI_WZ_Tiles( tiles, WZ_MAX_TILES, &freeSeats, &humans, &ais );
	// the players, then free seats to the end of the row (at least one); the
	// last free tile counts the rest
	total = n + 1;
	if ( total % cols ) total += cols - total % cols;
	if ( total > n + freeSeats ) total = n + freeSeats;
	if ( total > WZ_MAX_TILES ) total = WZ_MAX_TILES;
	if ( total < 1 ) total = 1;
	rows = ( total + cols - 1 ) / cols;
	tw = ( w - gap * ( cols - 1 ) ) / cols;
	th = ( h - gap * ( rows - 1 ) ) / rows;
	if ( th > 52 ) th = 52;
	for ( i = 0; i < total; i++ ) {
		float tx = x + ( i % cols ) * ( tw + gap );
		float ty = y + ( i / cols ) * ( th + gap );
		if ( i < n ) {
			UI_WZ_DrawTile( tx, ty, tw, th, &tiles[i], bookends, 0 );
		} else {
			// the free seats; the last tile counts the rest
			int rest = freeSeats - ( i - n );
			UI_WZ_DrawTile( tx, ty, tw, th, NULL, bookends, i == total - 1 ? rest : 1 );
		}
	}
}

// the progress ring around the held action's glyph
static void UI_WZ_DrawRing(float cx, float cy, float progress) {
	const int segments = 24;
	const float radius = 14;
	vec4_t on = { 1, 1, 1, 1 }, off = { 1, 1, 1, 0.2f };
	int i;
	for ( i = 0; i < segments; i++ ) {
		float a = ( (float)i / segments ) * 2 * M_PI - M_PI / 2;
		float sx = cx + cos( a ) * radius, sy = cy + sin( a ) * radius;
		uiInfo.uiDC.fillRect( sx - 1.5f, sy - 1.5f, 3, 3, (float)i / segments < progress ? on : off );
	}
}

// one action button: glyph (keycap, or the controller's button while one is used), label
// (the click is the menu item on top)
static void UI_WZ_DrawAction(float x, float y, float w, float h, int action) {
	vec4_t bg = { 0.05f, 0.05f, 0.1f, 0.85f };
	qboolean hover = (qboolean)( uiInfo.uiDC.cursorx >= x && uiInfo.uiDC.cursorx <= x + w && uiInfo.uiDC.cursory >= y && uiInfo.uiDC.cursory <= y + h );
	qboolean pad = (qboolean)( UI_WZ_Hints() == 2 );
	const char *glyph;
	float gh = 20, gw, gx = x + 6, gy = y + h / 2, tx;
	const char *label;

	if ( action < 0 || action >= WZM_COUNT ) return;
	if ( hover ) bg[0] = 0.1f, bg[1] = 0.2f, bg[2] = 0.25f;
	uiInfo.uiDC.fillRect( x, y, w, h, bg );
	uiInfo.uiDC.drawRect( x, y, w, h, 1, hover ? wzTeal : wzGrey );

	glyph = pad ? wzPadGlyphs[action] : wzKeyGlyphs[action];
	gw = gh * UI_WZ_GlyphAspect( glyph );
	if ( gw > 26 ) gh = gh * 26 / gw, gw = 26;
	gx = x + 6 + ( 26 - gw ) / 2;
	UI_WZ_DrawGlyphImage( gx, gy, gh, glyph, pad );
	if ( action == WZM_QUIT ) {
		float progress = 0;
		if ( wzHoldKey ) {
			progress = (float)( uiInfo.uiDC.realTime - wzHoldStart ) / UI_WZ_HoldMs();
			if ( progress > 1 ) progress = 1;
		}
		UI_WZ_DrawRing( x + 19, gy, progress );
	}
	tx = x + 38;
	label = UI_WZ_Label( action );
	{
		// long labels (German, Spanish, ...) a little smaller before they are cut
		float sc = uiInfo.uiDC.textWidth( label, 0.6f, 1 ) > w - 42 ? 0.48f : 0.6f;
		if ( action == WZM_QUIT ) {
			UI_WZ_Text( tx, y + 3, sc, wzWhite, UI_WZ_Fit( label, w - 42, sc, 1 ), 1 );
			UI_WZ_Text( tx, y + 18, 0.5f, wzTeal, UI_WZ_Tr( "hold" ), 1 );
		} else {
			UI_WZ_Text( tx, y + ( sc < 0.6f ? 11 : 9 ), sc, wzWhite, UI_WZ_Fit( label, w - 42, sc, 1 ), 1 );
		}
	}
}

// the hint bar of our menus (ownerdraw 303): "(A) Select  (B) Back" with the
// controller's glyphs, or keycaps for the keyboard; nothing for the mouse.
// special 1: Back only
static void UI_WZ_DrawHints(float x, float y, float w, float h, int which) {
	int hints = UI_WZ_Hints();
	qboolean pad = (qboolean)( hints == 2 );
	const char *glyphs[3], *words[3];
	int n = 0, i;
	float total = 0, gh = 16, cx;

	if ( hints <= 0 ) return;
	if ( which != 1 ) {
		glyphs[n] = pad ? "dpad" : "up"; words[n++] = UI_WZ_Tr( "Move" );
		glyphs[n] = pad ? "south" : "enter"; words[n++] = UI_WZ_Tr( "Select" );
	}
	glyphs[n] = pad ? "east" : "esc"; words[n++] = UI_WZ_Tr( "Back" );
	for ( i = 0; i < n; i++ ) {
		total += gh * UI_WZ_GlyphAspect( glyphs[i] ) + 4 + uiInfo.uiDC.textWidth( words[i], 0.6f, 1 ) + ( i < n - 1 ? 18 : 0 );
	}
	cx = x + ( w - total ) / 2;
	for ( i = 0; i < n; i++ ) {
		cx += UI_WZ_DrawGlyphImage( cx, y + h / 2, gh, glyphs[i], pad ) + 4;
		UI_WZ_Text( cx, y + h / 2 - 8, 0.6f, wzWhite, words[i], 1 );
		cx += uiInfo.uiDC.textWidth( words[i], 0.6f, 1 ) + 18;
	}
}

// owner-drawn items of warpmenu.menu: 300 summary, 301 tiles, 302 an action (special = which),
// 303 the hint bar (our menus)
qboolean UI_WZ_OwnerDraw(int ownerDraw, float x, float y, float w, float h, float special) {
	switch ( ownerDraw ) {
	case 300: UI_WZ_DrawSummary( x, y, w, h ); return qtrue;
	case 301: UI_WZ_DrawTiles( x, y, w, h ); return qtrue;
	case 302: UI_WZ_DrawAction( x, y, w, h, (int)special ); return qtrue;
	case 303: UI_WZ_DrawHints( x, y, w, h, (int)special ); return qtrue;
	}
	return qfalse;
}
