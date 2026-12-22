// JK2 Warpzone: the Android glue. GPLv2, like JK2MV.
//
// The app (android/src/gg/warpzone/jedioutcast) starts the engine through SDL's
// SDLActivity with its paths in the environment (JK2Activity.java). This file holds
// what only Android needs: the touch controls' events (TouchControls.java, queued
// from the UI thread, run on the engine's thread in IN_Frame), taps in menus as an
// absolute cursor, the log in logcat and the crash report hand-off to Java.
#include <jni.h>
#include <android/log.h>
#include <pthread.h>
#include <string.h>
#include <SDL.h>
#include <SDL_system.h>
#include "../client/client.h"
#include "sys_local.h"
#ifdef USE_WARPZONE
#include <warpzone.h>
#endif

extern qboolean in_padSticks;

enum { AEV_KEY, AEV_LOOK, AEV_AXIS, AEV_CMD, AEV_KEYBOARD };
typedef struct {
	int type, a, b;
	char cmd[64];
} androidEvent_t;

#define AEV_MAX 256
static androidEvent_t aevQueue[AEV_MAX];
static int aevHead, aevTail;
static pthread_mutex_t aevLock = PTHREAD_MUTEX_INITIALIZER;
static volatile int touchState;		// read by TouchControls: 1 = playing (show the controls)
static float lookRemX, lookRemY;

static void AEV_Push(int type, int a, int b, const char *cmd) {
	pthread_mutex_lock(&aevLock);
	int next = (aevHead + 1) % AEV_MAX;
	if (next != aevTail) {
		androidEvent_t *e = &aevQueue[aevHead];
		e->type = type;
		e->a = a;
		e->b = b;
		e->cmd[0] = 0;
		if (cmd) Q_strncpyz(e->cmd, cmd, sizeof(e->cmd));
		aevHead = next;
	}
	pthread_mutex_unlock(&aevLock);
}

#define TOUCH_JNI(name) Java_gg_warpzone_jedioutcast_TouchControls_##name

extern "C" {

// a console command, e.g. "+attack" / "-attack" while a button is held
JNIEXPORT void JNICALL TOUCH_JNI(nativeCommand)(JNIEnv *env, jclass, jstring cmd) {
	const char *s = env->GetStringUTFChars(cmd, NULL);
	if (s) {
		AEV_Push(AEV_CMD, 0, 0, s);
		env->ReleaseStringUTFChars(cmd, s);
	}
}

// an engine key (A_ESCAPE, A_TAB ...)
JNIEXPORT void JNICALL TOUCH_JNI(nativeKey)(JNIEnv *, jclass, jint key, jboolean down) {
	AEV_Push(AEV_KEY, key, down ? 1 : 0, NULL);
}

// looking around: like mouse movement, in mouse units (Java scales the finger's pixels)
JNIEXPORT void JNICALL TOUCH_JNI(nativeLook)(JNIEnv *, jclass, jfloat dx, jfloat dy) {
	AEV_Push(AEV_LOOK, (int)(dx * 100.0f), (int)(dy * 100.0f), NULL);
}

// the move stick: -32767..32767 like a controller's left stick
JNIEXPORT void JNICALL TOUCH_JNI(nativeMove)(JNIEnv *, jclass, jint x, jint y) {
	AEV_Push(AEV_AXIS, 0, x, NULL);
	AEV_Push(AEV_AXIS, 1, y, NULL);
}

JNIEXPORT void JNICALL TOUCH_JNI(nativeKeyboard)(JNIEnv *, jclass, jboolean show) {
	AEV_Push(AEV_KEYBOARD, show ? 1 : 0, 0, NULL);
}

JNIEXPORT jint JNICALL TOUCH_JNI(nativeState)(JNIEnv *, jclass) {
	return touchState;
}

}

static qboolean keyboardShown;

static void Sys_AndroidKeyboard(qboolean show) {
	if (show == keyboardShown) return;
	keyboardShown = show;
	if (show) SDL_StartTextInput();
	else SDL_StopTextInput();
}

// called from IN_Frame on the engine's thread
void Sys_AndroidFrame(int eventTime) {
	androidEvent_t e;
	float lookX = 0.0f, lookY = 0.0f;
	static int lastCatcher;
	int catcher;

	for (;;) {
		pthread_mutex_lock(&aevLock);
		if (aevTail == aevHead) {
			pthread_mutex_unlock(&aevLock);
			break;
		}
		e = aevQueue[aevTail];
		aevTail = (aevTail + 1) % AEV_MAX;
		pthread_mutex_unlock(&aevLock);

		switch (e.type) {
		case AEV_KEY:
			Sys_QueEvent(eventTime, SE_KEY, e.a, e.b, 0, NULL);
			break;
		case AEV_LOOK:
			lookX += e.a / 100.0f;
			lookY += e.b / 100.0f;
			break;
		case AEV_AXIS:
			in_padSticks = qtrue;	// analog: CL_GamepadMove (a light push walks)
			Sys_QueEvent(eventTime, SE_JOYSTICK_AXIS, e.a, e.b, 0, NULL);
			break;
		case AEV_CMD:
			Cbuf_AddText(va("%s\n", e.cmd));
			break;
		case AEV_KEYBOARD:
			Sys_AndroidKeyboard((qboolean)(e.a != 0));
			break;
		}
	}
	if (lookX != 0.0f || lookY != 0.0f) {
		int mx, my;
		lookRemX += lookX;
		lookRemY += lookY;
		mx = (int)lookRemX;
		my = (int)lookRemY;
		lookRemX -= mx;
		lookRemY -= my;
		if (mx || my) Sys_QueEvent(eventTime, SE_MOUSE, mx, my, 0, NULL);
	}

	catcher = Key_GetCatcher();
	touchState = (cls.state == CA_ACTIVE && !(catcher & (KEYCATCH_UI | KEYCATCH_CONSOLE | KEYCATCH_MESSAGE))) ? 1 : 0;
	// the console and chat want the on-screen keyboard
	if ((catcher ^ lastCatcher) & (KEYCATCH_CONSOLE | KEYCATCH_MESSAGE)) {
		Sys_AndroidKeyboard((qboolean)((catcher & (KEYCATCH_CONSOLE | KEYCATCH_MESSAGE)) != 0));
	}
	lastCatcher = catcher;
}

/*
 * Touch in menus: SDL's finger events (the touch controls let them through while a
 * menu is open). The menu cursor moves relatively, so a tap first takes it to the top
 * left corner and from there to the finger, then clicks.
 */
static void Sys_AndroidCursorTo(int eventTime, float fx, float fy) {
	float sens = Cvar_VariableValue("ui_sensitivity");
	float xs = sens > 0.0f ? sens : 1.0f, ys = xs;
	if (Cvar_VariableIntegerValue("ui_widescreenCursorScale") && cls.glconfig.vidWidth > 0 && cls.glconfig.vidHeight > 0) {
		float w = (float)cls.glconfig.vidWidth, h = (float)cls.glconfig.vidHeight;
		if (w * 480.0f > h * 640.0f) xs *= (640.0f * h) / (480.0f * w);
		else ys *= (480.0f * w) / (640.0f * h);
	}
	CL_MouseEvent(-100000, -100000, eventTime);
	CL_MouseEvent((int)(fx * 640.0f / xs + 0.5f), (int)(fy * 480.0f / ys + 0.5f), eventTime);
}

qboolean Sys_AndroidFinger(const SDL_Event *e, int eventTime) {
	static SDL_FingerID down = -1;
	static qboolean haveDown;
	int catcher = Key_GetCatcher();

	if (!(catcher & (KEYCATCH_UI | KEYCATCH_CGAME))) {
		if (e->type == SDL_FINGERDOWN && (catcher & KEYCATCH_CONSOLE)) {
			Sys_AndroidKeyboard(qtrue);	// a tap on the console brings the keyboard back
		}
		return qtrue;
	}
	switch (e->type) {
	case SDL_FINGERDOWN:
		if (haveDown) break;
		haveDown = qtrue;
		down = e->tfinger.fingerId;
		Sys_AndroidCursorTo(eventTime, e->tfinger.x, e->tfinger.y);
		Sys_QueEvent(eventTime, SE_KEY, A_MOUSE1, qtrue, 0, NULL);
		break;
	case SDL_FINGERMOTION:
		if (haveDown && e->tfinger.fingerId == down) Sys_AndroidCursorTo(eventTime, e->tfinger.x, e->tfinger.y);
		break;
	case SDL_FINGERUP:
		if (haveDown && e->tfinger.fingerId == down) {
			Sys_QueEvent(eventTime, SE_KEY, A_MOUSE1, qfalse, 0, NULL);
			haveDown = qfalse;
		}
		break;
	}
	return qtrue;
}

void Sys_AndroidLog(const char *msg) {
	char line[1024];
	int n = 0;
	// without the colour codes
	for (; *msg && n < (int)sizeof(line) - 1; msg++) {
		if (Q_IsColorString(msg)) {
			msg++;
			continue;
		}
		line[n++] = *msg;
	}
	line[n] = 0;
	if (n) __android_log_write(ANDROID_LOG_INFO, "jk2wz", line);
}

// SDL hints that must be set before SDL starts (sys_main.cpp)
void Sys_AndroidInit(void) {
	SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");		// fingers come as finger events (menus) or through TouchControls
	SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");	// Back is Escape
	SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
	SDL_SetHint(SDL_HINT_ANDROID_BLOCK_ON_PAUSE, "1");
}

// Warpzone: the launcher's player and the activity for switching games (WZ_Init)
void Sys_AndroidWarpzone(void) {
#ifdef USE_WARPZONE
	const char *players = getenv("WZ_ANDROID_PLAYERS");
	const char *identity = getenv("WZ_ANDROID_IDENTITY");
	JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
	if (players && players[0]) {
		if (wz_adopt_players(players) < 0) Com_Printf("Warpzone: the launcher's players: %s\n", wz_last_error());
	} else if (identity && identity[0]) {
		if (wz_adopt_identity(identity) < 0) Com_Printf("Warpzone: the launcher's player: %s\n", wz_last_error());
	}
	if (env) {
		JavaVM *vm = NULL;
		jobject activity = (jobject)SDL_AndroidGetActivity();
		env->GetJavaVM(&vm);
		if (vm && activity) wz_android_set_context(vm, env->NewGlobalRef(activity));
		if (activity) env->DeleteLocalRef(activity);
	}
#endif
}

