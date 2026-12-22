/*
===========================================================================
JK2 Warpzone: split screen (couch mode)

Up to four players on one screen. Every player (seat) is a client of its own
inside this process: its own clientActive_t and clientConnection_t (cl, clc
point at the current seat's), its own cgame VM ("cgame#2" ...: the same
bytecode, its own memory), its own input buttons and effects. The extra seats
connect to the game this machine hosts through the loopback (net_chan.cpp tags
their packets with the seat); online guests join that game as usual.

CL_SeatSwitch makes a seat the current one: it swaps the few per-connection
fields of cls, the cgame VM, the input state and the effects. Seat 0 is the
usual client and the current one everywhere outside this file's functions.

Who plays: wz_splitPlayers (1-4; the WARPZONE menu, the launcher's players,
START on another controller). Controllers in SDL order; with fewer controllers
than players the keyboard and mouse play seat 1 and the controllers the others.
The extra seats are silent (seat 1 is the listener) and share the menus.
===========================================================================
*/

#include "client.h"
#include "FxUtil.h"
#include "FxSystem.h"

extern int	net_clientSeat;
extern cvar_t	*cl_timeout;

cvar_t	*wz_splitPlayers;		// how many players share the screen (1 = no split screen)
cvar_t	*wz_splitHorizontal;	// two players: one above the other instead of side by side
cvar_t	*wz_splitLayout;		// the layout the cgames see (they read their glconfig again when it changes)
static cvar_t	*wz_seatName[MAX_SPLIT_SEATS];
static cvar_t	*wz_seatModel[MAX_SPLIT_SEATS];

typedef struct {
	// swapped in and out by CL_SeatSwitch
	connstate_t		state;
	char			servername[MAX_OSPATH];
	qboolean		cgameStarted;
	float			cgxadj, cgyadj;
	vm_t			*cgvm;
	clInputState_t	input;

	// seat bookkeeping
	vm_t			*idleVm;		// a left seat's cgame VM: reused (VM_Restart) when it comes back this level
	qboolean		cgamePending;	// has a gamestate, its cgame starts once seat 1's runs
	qboolean		dropped;		// the server dropped it: disconnect at the next frame
	char			lastUserinfo[MAX_INFO_STRING];
	char			commands[MAX_STRING_CHARS * 2];	// its binds' and its cgame's commands, run as this seat
	int				nextConnect;	// cls.realtime of the next connection attempt
} clSeat_t;

static clSeat_t	seats[MAX_SPLIT_SEATS];
static int		seatCur;			// the seat cl, clc, cgvm, ... belong to right now
static int		splitLayout = 1;	// the players on screen (1 = whole window)

int CL_SeatCurrent( void ) {
	return seatCur;
}

/*
=================
CL_SeatSwitch

Makes a seat the current one; returns the one before (switch back to it)
=================
*/
int CL_SeatSwitch( int to ) {
	int from = seatCur;
	clSeat_t *a, *b;

	if ( to < 0 || to >= MAX_SPLIT_SEATS || to == from ) {
		return from;
	}
	a = &seats[from];
	b = &seats[to];

	a->state = cls.state;
	Q_strncpyz( a->servername, cls.servername, sizeof( a->servername ) );
	a->cgameStarted = cls.cgameStarted;
	a->cgxadj = cls.cgxadj;
	a->cgyadj = cls.cgyadj;
	a->cgvm = cgvm;
	CL_InputSave( &a->input );

	cls.state = b->state;
	Q_strncpyz( cls.servername, b->servername, sizeof( cls.servername ) );
	cls.cgameStarted = b->cgameStarted;
	cls.cgxadj = b->cgxadj;
	cls.cgyadj = b->cgyadj;
	cgvm = b->cgvm;
	CL_InputLoad( &b->input );

	FX_SeatSwitch( from, to );

	cl_seatCl = CL_SeatCl( to );
	cl_seatClc = CL_SeatClc( to );
	net_clientSeat = to;
	seatCur = to;
	return from;
}

// after an error unwound a seat's code
void CL_SeatReset( void ) {
	CL_SeatSwitch( 0 );
}

static connstate_t CL_SeatState( int seat ) {
	return seat == seatCur ? cls.state : seats[seat].state;
}

/*
=================
CL_SplitWanted

How many players the screen is split for: wz_splitPlayers while this machine
hosts the game seat 1 plays (split screen needs the local server)
=================
*/
static qboolean CL_SplitAllowed( void ) {
	clientConnection_t *c0 = CL_SeatClc( 0 );
	qboolean local = (qboolean)( com_sv_running && com_sv_running->integer
		&& !Q_stricmp( seatCur ? seats[0].servername : cls.servername, "localhost" ) );
	// the game this machine hosts, or a Warpzone room's (the packets carry the seat);
	// from the connection on, so seat 1's cgame starts with its part of the window
	return (qboolean)( ( local || c0->serverAddress.type == NA_WARPZONE ) && CL_SeatState( 0 ) >= CA_CONNECTED
		&& CL_SeatState( 0 ) != CA_CINEMATIC && !c0->demoplaying
		&& !Cvar_VariableIntegerValue( "g_wzRanked" ) && !WZ_InRanked() );
}

static int CL_SplitWanted( void ) {
	int n = wz_splitPlayers ? wz_splitPlayers->integer : 1;
	if ( n < 1 ) n = 1;
	if ( n > MAX_SPLIT_SEATS ) n = MAX_SPLIT_SEATS;
	return CL_SplitAllowed() ? n : 1;
}

/*
=================
CL_SplitRect

A seat's part of the window (window coordinates, top left)
=================
*/
static void CL_SplitRect( int seat, int n, int *x, int *y, int *w, int *h ) {
	int W = cls.glconfig.winWidth, H = cls.glconfig.winHeight;
	int hw = W / 2, hh = H / 2;

	if ( W <= 0 || H <= 0 ) {
		W = cls.glconfig.vidWidth; H = cls.glconfig.vidHeight;
		hw = W / 2; hh = H / 2;
	}
	if ( n <= 1 ) {
		*x = 0; *y = 0; *w = W; *h = H;
	} else if ( n == 2 ) {
		if ( wz_splitHorizontal && wz_splitHorizontal->integer ) {
			*x = 0; *w = W;
			*y = seat ? hh : 0; *h = seat ? H - hh : hh;
		} else {
			*y = 0; *h = H;
			*x = seat ? hw : 0; *w = seat ? W - hw : hw;
		}
	} else {
		*x = ( seat & 1 ) ? hw : 0; *w = ( seat & 1 ) ? W - hw : hw;
		*y = ( seat & 2 ) ? hh : 0; *h = ( seat & 2 ) ? H - hh : hh;
	}
}

// CG_GETGLCONFIG: a split screen player's cgame lays out its part of the window
void CL_SplitGLConfig( vmglconfig_t *config ) {
	int x, y, w, h;
	if ( splitLayout < 2 ) {
		return;
	}
	CL_SplitRect( seatCur, splitLayout, &x, &y, &w, &h );
	config->vidWidth = w;
	config->vidHeight = h;
	config->windowAspect = h > 0 ? (float)w / h : 1.0f;
}

/*
=================
CL_SeatUserinfo

A seat's userinfo: the player's with the seat's name and model
=================
*/
static const char *CL_SeatUserinfo( void ) {
	static char info[MAX_INFO_STRING];
	static const char *models[MAX_SPLIT_SEATS] = { "", "luke/default", "jan/default", "lando/default" };
	const char *name, *model;

	Q_strncpyz( info, Cvar_InfoString( CVAR_USERINFO ), sizeof( info ) );
	if ( !seatCur ) {
		return info;
	}
	// the launcher's account of this seat, else the seat's own name, else "Player 2"
	name = Cvar_VariableString( va( "wz_seatAccount%i", seatCur + 1 ) );
	if ( !name[0] ) name = wz_seatName[seatCur]->string;
	if ( !name[0] ) name = va( "%s %i", WZ_Tr( "Player" ), seatCur + 1 );
	model = wz_seatModel[seatCur]->string[0] ? wz_seatModel[seatCur]->string : models[seatCur];
	Info_SetValueForKey( info, "name", name );
	Info_SetValueForKey( info, "model", model );
	return info;
}

const char *CL_UserinfoString( void ) {
	return CL_SeatUserinfo();
}

/*
=================
CL_SeatAddCommand

Commands of a seat (its binds, its cgame) wait here and run as that seat
in its frame (CL_SeatRunCommands)
=================
*/
void CL_SeatAddCommand( const char *text ) {
	clSeat_t *s = &seats[seatCur];
	Q_strcat( s->commands, sizeof( s->commands ), text );
	Q_strcat( s->commands, sizeof( s->commands ), "\n" );
}

static void CL_SeatRunCommands( void ) {
	clSeat_t *s = &seats[seatCur];
	char text[sizeof( s->commands )], cmd[MAX_STRING_CHARS];
	int i, n = 0;
	qboolean quoted = qfalse;

	if ( !s->commands[0] ) {
		return;
	}
	Q_strncpyz( text, s->commands, sizeof( text ) );
	s->commands[0] = 0;
	for ( i = 0; ; i++ ) {
		char c = text[i];
		if ( c == '"' ) quoted = (qboolean)!quoted;
		if ( !c || c == '\n' || ( c == ';' && !quoted ) ) {
			cmd[n] = 0;
			n = 0;
			quoted = qfalse;
			{
				char *p = cmd;
				while ( *p == ' ' || *p == '\t' ) p++;
				if ( *p && Q_stricmp( p, "wait" ) ) {
					Cmd_ExecuteString( p );
				}
			}
			if ( !c ) break;
			continue;
		}
		if ( n < (int)sizeof( cmd ) - 1 ) cmd[n++] = c;
	}
}

/*
=================
CL_SeatKeyEvent

A key of another split screen player's controller (sdl_input.cpp tags its events)
=================
*/
static void CL_SeatBind( int key, qboolean down, int time ) {
	const char *kb = Key_GetBinding( key );
	char button[MAX_STRING_CHARS];
	int i, n = 0;

	if ( !kb || !kb[0] ) {
		return;
	}
	if ( kb[0] != '+' ) {
		if ( down ) CL_SeatAddCommand( kb );
		return;
	}
	for ( i = 0; ; i++ ) {
		if ( kb[i] == ';' || !kb[i] ) {
			button[n] = 0;
			if ( button[0] == '+' ) {
				// button commands add keynum and time as parms (CL_KeyEvent)
				CL_SeatAddCommand( va( "%c%s %i %i", down ? '+' : '-', button + 1, key, time ) );
			} else if ( down && button[0] ) {
				CL_SeatAddCommand( button );
			}
			n = 0;
			while ( kb[i] && ( kb[i + 1] == ' ' || kb[i + 1] == ';' ) ) i++;
			if ( !kb[i] ) break;
			continue;
		}
		if ( n < (int)sizeof( button ) - 1 ) button[n++] = kb[i];
	}
}

void CL_SeatKeyEvent( int seat, int key, qboolean down, int time ) {
	int prev;

	if ( seat <= 0 || seat >= MAX_SPLIT_SEATS || key < 0 || key >= MAX_KEYS ) {
		return;
	}
	if ( cls.keyCatchers & ( KEYCATCH_UI | KEYCATCH_CONSOLE | KEYCATCH_MESSAGE ) ) {
		// the menus are everybody's: any controller drives them
		if ( !down && seat < CL_SplitWanted() ) {
			prev = CL_SeatSwitch( seat );
			CL_SeatBind( key, qfalse, time );	// still let go of held buttons
			CL_SeatSwitch( prev );
		}
		if ( ( cls.keyCatchers & KEYCATCH_UI ) && uivm ) {
			VM_Call( uivm, UI_KEY_EVENT, Key_GetProtocolKey( VM_GetGameversion( uivm ), key ), down );
		}
		return;
	}
	if ( seat >= CL_SplitWanted() ) {
		// a controller nobody plays with yet: START joins the game (drop in)
		if ( down && key == A_JOY7 && CL_SplitAllowed() ) {
			Cvar_SetValue( "wz_splitPlayers", seat + 1 );
			Com_Printf( "%s\n", va( WZ_Tr( "Player %i joins" ), seat + 1 ) );
		}
		return;
	}
	if ( key == A_JOY7 ) {	// START: the in-game menu, as on the first controller
		if ( down && uivm && cls.state == CA_ACTIVE ) {
			VM_Call( uivm, UI_SET_ACTIVE_MENU, UIMENU_INGAME );
		}
		return;
	}
	prev = CL_SeatSwitch( seat );
	if ( cls.state == CA_ACTIVE || !down ) {
		CL_SeatBind( key, down, time );
	}
	CL_SeatSwitch( prev );
}

void CL_SeatJoystickEvent( int seat, int axis, int value ) {
	int prev;
	if ( seat <= 0 || seat >= MAX_SPLIT_SEATS || axis < 0 || axis >= MAX_JOYSTICK_AXIS ) {
		return;
	}
	prev = CL_SeatSwitch( seat );
	cl.joystickAxis[axis] = value;
	CL_SeatSwitch( prev );
}

/*
=================
CL_SplitSeatForPad

sdl_input.cpp: which seat a controller (SDL order) plays. With fewer controllers
than players the keyboard is player 1 and the first controller player 2.
=================
*/
int CL_SplitSeatForPad( int pad, int pads ) {
	int n = wz_splitPlayers ? wz_splitPlayers->integer : 1;
	return pad + ( n > 1 && pads < n ? 1 : 0 );
}

/*
=================
Seat connection
=================
*/
static void CL_SeatConnect( void ) {
	clSeat_t *s = &seats[seatCur];

	qboolean local = (qboolean)( CL_SeatClc( 0 )->serverAddress.type == NA_LOOPBACK );

	CL_ClearState();
	Com_Memset( &clc, 0, sizeof( clc ) );
	// the server seat 1 plays on: the local one or a Warpzone room's host
	Q_strncpyz( cls.servername, local ? "localhost" : seats[0].servername, sizeof( cls.servername ) );
	if ( local ) {
		NET_StringToAdr( cls.servername, &clc.serverAddress );
	} else {
		clc.serverAddress = CL_SeatClc( 0 )->serverAddress;
	}
	clc.gotInfo = qtrue;	// seat 1 knows the server already: no info or status queries
	clc.gotStatus = qtrue;
	clc.connectTime = -99999;
	cls.state = local ? CA_CHALLENGING : CA_CONNECTING;	// we don't need a challenge on the localhost
	s->cgamePending = qfalse;
	s->dropped = qfalse;
	s->lastUserinfo[0] = 0;
	s->commands[0] = 0;
	Com_Printf( "Split screen: player %i joins\n", seatCur + 1 );
}

// a seat's cgame stops; keep (keepVm) its VM for this level or free it (the hunk is cleared)
static void CL_SeatShutdownCGame( qboolean keepVm ) {
	clSeat_t *s = &seats[seatCur];

	cls.cgameStarted = qfalse;
	if ( !cgvm ) {
		return;
	}
	VM_Call( cgvm, CG_SHUTDOWN );
	FX_Stop();
	if ( keepVm ) {
		s->idleVm = cgvm;
	} else {
		VM_Free( cgvm );
	}
	cgvm = NULL;
}

static void CL_SeatDisconnect( void ) {
	clSeat_t *s = &seats[seatCur];

	if ( cls.state >= CA_CONNECTED ) {
		CL_AddReliableCommand( "disconnect" );
		CL_WritePacket();
		CL_WritePacket();
		CL_WritePacket();
	}
	CL_SeatShutdownCGame( qtrue );
	CL_ClearState();
	Com_Memset( &clc, 0, sizeof( clc ) );
	cls.state = CA_DISCONNECTED;
	s->cgamePending = qfalse;
	s->dropped = qfalse;
	s->commands[0] = 0;
	s->nextConnect = cls.realtime + 1000;
	Com_Printf( "Split screen: player %i left\n", seatCur + 1 );
}

// the server dropped the current seat (a "disconnect" command, a timeout)
void CL_SeatDropped( const char *reason ) {
	seats[seatCur].dropped = qtrue;
	Com_DPrintf( "Split screen: player %i dropped (%s)\n", seatCur + 1, reason );
}

// CL_DownloadsComplete of a seat: its cgame starts once seat 1's runs (CL_SplitFrame)
void CL_SeatGamestateReady( void ) {
	cls.state = CA_LOADING;
	seats[seatCur].cgamePending = qtrue;
}

static void CL_SeatStartCGame( void ) {
	clSeat_t *s = &seats[seatCur];

	s->cgamePending = qfalse;
	cls.state = CA_LOADING;
	cls.cgameStarted = qtrue;
	if ( s->idleVm ) {
		// the VM of this level's earlier visit: fresh memory, same place on the hunk
		// (CL_InitCGame's VM_Create finds it by its name)
		VM_Restart( s->idleVm );
		s->idleVm = NULL;
	}
	CL_InitCGame();
	CL_SendPureChecksums();
	CL_WritePacket();
	CL_WritePacket();
}

/*
=================
CL_SplitShutdownCGames

Seat 1's cgame stops (map change, vid_restart, disconnect): the others' stop
first, and their VMs go (the hunk is cleared). They start again with seat 1's.
=================
*/
void CL_SplitShutdownCGames( void ) {
	int k, prev;
	if ( seatCur ) {
		return;
	}
	for ( k = 1; k < MAX_SPLIT_SEATS; k++ ) {
		if ( !seats[k].cgvm && !seats[k].idleVm ) {
			continue;
		}
		prev = CL_SeatSwitch( k );
		CL_SeatShutdownCGame( qfalse );
		if ( seats[k].idleVm ) {
			VM_Free( seats[k].idleVm );
			seats[k].idleVm = NULL;
		}
		if ( cls.state >= CA_LOADING ) {
			cls.state = CA_CONNECTED;		// waits for a gamestate, or restarts with the same one
			seats[k].cgamePending = qtrue;
		}
		CL_SeatSwitch( prev );
	}
}

// seat 1 disconnects: so do the others
void CL_SplitDisconnectSeats( void ) {
	int k, prev;
	if ( seatCur ) {
		return;
	}
	for ( k = 1; k < MAX_SPLIT_SEATS; k++ ) {
		if ( seats[k].state == CA_DISCONNECTED && !seats[k].idleVm ) {
			continue;
		}
		prev = CL_SeatSwitch( k );
		if ( cls.state != CA_DISCONNECTED ) {
			CL_SeatDisconnect();
		}
		if ( seats[k].idleVm ) {
			VM_Free( seats[k].idleVm );
			seats[k].idleVm = NULL;
		}
		CL_SeatSwitch( prev );
	}
}

// net_warpzone.cpp: a packet of the room's host for another split screen player here
void CL_SeatPacketEvent( int seat, netadr_t from, msg_t *msg ) {
	int prev;
	if ( seat <= 0 || seat >= MAX_SPLIT_SEATS ) {
		return;
	}
	prev = CL_SeatSwitch( seat );
	CL_PacketEvent( from, msg );
	CL_SeatSwitch( prev );
}

// Com_EventLoop: the other seats' packets from the local server
void CL_SplitLoopPackets( netadr_t *from, msg_t *buf ) {
	int k, prev;
	for ( k = 1; k < MAX_SPLIT_SEATS; k++ ) {
		prev = CL_SeatSwitch( k );
		while ( NET_GetLoopPacket( NS_CLIENT, from, buf ) ) {
			CL_PacketEvent( *from, buf );
		}
		CL_SeatSwitch( prev );
	}
}

/*
=================
CL_SplitFrame

The other seats' part of CL_Frame: connect or leave, start their cgames, send
their userinfo and commands, pick their server time
=================
*/
void CL_SplitFrame( void ) {
	int n = CL_SplitWanted();
	int k, prev;
	qboolean seat0Ready;

	if ( seatCur ) {
		CL_SeatSwitch( 0 );	// an error unwound a seat's code
	}
	seat0Ready = (qboolean)( cls.state >= CA_PRIMED && cls.cgameStarted );

	for ( k = 1; k < MAX_SPLIT_SEATS; k++ ) {
		clSeat_t *s = &seats[k];
		qboolean want = (qboolean)( k < n );

		if ( !want && s->state == CA_DISCONNECTED ) {
			continue;
		}
		prev = CL_SeatSwitch( k );
		if ( !want || s->dropped ) {
			if ( cls.state != CA_DISCONNECTED ) {
				CL_SeatDisconnect();
			}
			CL_SeatSwitch( prev );
			continue;
		}
		if ( cls.state == CA_DISCONNECTED ) {
			if ( cls.realtime >= s->nextConnect ) {
				CL_SeatConnect();
			} else {
				CL_SeatSwitch( prev );
				continue;
			}
		}
		// its cgame starts with seat 1's level (same server id)
		if ( s->cgamePending && seat0Ready && cl.gameState.dataCount > 0 && cl.serverId == CL_SeatCl( 0 )->serverId ) {
			CL_SeatStartCGame();
		}
		CL_SeatRunCommands();

		// userinfo changes (seat 1's own are sent by CL_CheckUserinfo)
		if ( cls.state >= CA_CONNECTED ) {
			const char *info = CL_SeatUserinfo();
			if ( strcmp( info, s->lastUserinfo ) ) {
				if ( s->lastUserinfo[0] ) {
					CL_AddReliableCommand( va( "userinfo \"%s\"", info ) );
				}
				Q_strncpyz( s->lastUserinfo, info, sizeof( s->lastUserinfo ) );
			}
		}
		// a seat that hears nothing leaves (and comes back), it never ends the game
		if ( cls.state >= CA_CONNECTED && cls.realtime - clc.lastPacketTime > cl_timeout->value * 1000 ) {
			CL_SeatDisconnect();
			CL_SeatSwitch( prev );
			continue;
		}
		CL_SendCmd();
		CL_CheckForResend();
		CL_SetCGameTime();
		CL_SeatSwitch( prev );
	}

	// split screen games: everybody comes straight into the game (the force setup
	// screen is a menu, and the menus are seat 1's)
	if ( n > 1 && !Cvar_VariableIntegerValue( "g_wzQuickJoin" ) ) {
		Cvar_Set( "g_wzQuickJoin", "1" );
	}

	// the layout the cgames lay out their part of the window for
	if ( n != splitLayout ) {
		splitLayout = n;
		Cvar_Set( "wz_splitLayout", va( "%i", n ) );
	}
}

qboolean CL_SplitActive( void ) {
	return (qboolean)( splitLayout > 1 );
}

/*
=================
CL_SplitRender

SCR_DrawScreenField, seat 1 in the game: every player's view in its part of the window
=================
*/
static void CL_SplitDrawCard( int seat, int x, int y, int w, int h ) {
	static qhandle_t font;
	vec4_t black = { 0.0f, 0.0f, 0.0f, 1.0f };
	vec4_t white = { 1.0f, 1.0f, 1.0f, 1.0f };
	vec4_t grey = { 0.7f, 0.75f, 0.85f, 1.0f };
	float vw = h > 0 ? 480.0f * w / h : 640.0f;	// the part's virtual width at height 480
	float xadj = 640.0f / vw;
	const char *title, *line;
	char msg[MAX_STRING_CHARS];

	re.SetColor( black );
	re.DrawStretchPic( 0, 0, 640, 480, 0, 0, 0, 0, cls.whiteShader, 1, 1 );
	re.SetColor( NULL );
	if ( !font ) font = re.RegisterFont( "ocr_a" );
	if ( !font ) {
		return;
	}
	if ( seat < CL_SplitWanted() ) {
		title = va( "%s %i", WZ_Tr( "Player" ), seat + 1 );
		line = WZ_Tr( "Joining..." );
		if ( seat == seatCur && clc.serverMessage[0] && cls.state < CA_CONNECTED ) {
			Q_strncpyz( msg, clc.serverMessage, sizeof( msg ) );
			line = msg;
		}
	} else {
		title = WZ_Tr( "Another player?" );
		line = WZ_Tr( "Press START to join" );
	}
	{
		int tw = re.Font_StrLenPixels( title, font, 1.0f, xadj, 1.0f );
		int lw = re.Font_StrLenPixels( line, font, 0.6f, xadj, 1.0f );
		re.Font_DrawString( (int)( ( vw - tw ) / 2 ), 200, title, white, font, -1, 1.0f, xadj, 1.0f );
		re.Font_DrawString( (int)( ( vw - lw ) / 2 ), 250, line, grey, font, -1, 0.6f, xadj, 1.0f );
	}
}

qboolean CL_SplitRender( stereoFrame_t stereo ) {
	int k, prev, x, y, w, h;
	int cells = splitLayout == 3 ? 4 : splitLayout;
	vec4_t line = { 0.0f, 0.0f, 0.0f, 1.0f };

	if ( splitLayout < 2 || !re.SetSplitRect ) {
		return qfalse;
	}
	for ( k = 0; k < cells; k++ ) {
		CL_SplitRect( k, splitLayout, &x, &y, &w, &h );
		re.SetSplitRect( x, y, w, h );
		prev = CL_SeatSwitch( k );
		if ( k < splitLayout && cgvm && cls.cgameStarted && cls.state == CA_ACTIVE ) {
			CL_CGameRendering( stereo );
		} else {
			CL_SplitDrawCard( k, x, y, w, h );
		}
		CL_SeatSwitch( prev );
	}
	re.SetSplitRect( 0, 0, 0, 0 );

	// thin lines between the views
	re.SetColor( line );
	if ( splitLayout == 2 && wz_splitHorizontal->integer ) {
		re.DrawStretchPic( 0, 239.5f, 640, 1, 0, 0, 0, 0, cls.whiteShader, 1, 1 );
	} else {
		re.DrawStretchPic( 319.5f, 0, 1, 480, 0, 0, 0, 0, cls.whiteShader, 1, 1 );
		if ( splitLayout > 2 ) {
			re.DrawStretchPic( 0, 239.5f, 640, 1, 0, 0, 0, 0, cls.whiteShader, 1, 1 );
		}
	}
	re.SetColor( NULL );
	return qtrue;
}

/*
=================
CL_SplitStatus_f
=================
*/
static void CL_SplitStatus_f( void ) {
	static const char *states[] = { "uninitialized", "disconnected", "authorizing", "connecting", "challenging",
		"connected", "loading", "primed", "active", "cinematic" };
	int k;
	Com_Printf( "Split screen: %i player(s) wanted, layout %i\n", wz_splitPlayers->integer, splitLayout );
	for ( k = 0; k < MAX_SPLIT_SEATS; k++ ) {
		connstate_t st = CL_SeatState( k );
		Com_Printf( "  player %i: %s, client %i, cgame %s\n", k + 1,
			st >= 0 && st < (int)ARRAY_LEN( states ) ? states[st] : "?", CL_SeatClc( k )->clientNum,
			( k == seatCur ? cgvm : seats[k].cgvm ) ? "running" : "-" );
	}
}

void CL_SplitInit( void ) {
	int k;
	wz_splitPlayers = Cvar_Get( "wz_splitPlayers", "1", 0 );
	wz_splitHorizontal = Cvar_Get( "wz_splitHorizontal", "0", CVAR_ARCHIVE );
	wz_splitLayout = Cvar_Get( "wz_splitLayout", "1", CVAR_ROM );
	for ( k = 0; k < MAX_SPLIT_SEATS; k++ ) {
		wz_seatName[k] = Cvar_Get( va( "wz_seatName%i", k + 1 ), "", CVAR_ARCHIVE );
		wz_seatModel[k] = Cvar_Get( va( "wz_seatModel%i", k + 1 ), "", CVAR_ARCHIVE );
		seats[k].state = CA_DISCONNECTED;
		seats[k].input.padSticks = qtrue;
		seats[k].cgxadj = 1.0f;
		seats[k].cgyadj = 1.0f;
	}
	Cmd_AddCommand( "wz_split", CL_SplitStatus_f );
}
