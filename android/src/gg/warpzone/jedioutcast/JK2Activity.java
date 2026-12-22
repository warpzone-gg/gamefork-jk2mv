// JK2 Warpzone on Android: the game itself (SDL), in a process of its own (":game"),
// so every start is a fresh engine. SetupActivity starts it once the game files are in
// place. GPLv2, like JK2MV.
package gg.warpzone.jedioutcast;

import android.content.Intent;
import android.content.SharedPreferences;
import android.os.Bundle;
import android.system.Os;
import android.util.Log;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.ViewGroup;

import org.libsdl.app.SDLActivity;

import java.io.File;
import java.io.FileOutputStream;
import java.io.OutputStream;
import java.util.ArrayList;

public class JK2Activity extends SDLActivity {
    private static final String TAG = "jk2wz";
    private String[] args = new String[0];
    private TouchControls touch;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        Intent in = getIntent();
        File files = getFilesDir();
        SharedPreferences prefs = getSharedPreferences("game", MODE_PRIVATE);

        // a start from the recents list (or after Android killed us) must not join that
        // room again: the arguments count once (SetupActivity gives every start a token)
        String token = in.getStringExtra("jk2wz.token");
        boolean fresh = savedInstanceState == null
            && (in.getFlags() & Intent.FLAG_ACTIVITY_LAUNCHED_FROM_HISTORY) == 0
            && token != null && !token.equals(prefs.getString("lastToken", ""));
        prefs.edit().putString("lastToken", token == null ? "" : token).apply();

        ArrayList<String> a = new ArrayList<>();
        String[] wzArgs = in.getStringArrayExtra("warpzone.args");
        if (fresh && wzArgs != null) {
            for (String s : wzArgs) a.add(s);
        }
        args = a.toArray(new String[0]);

        try {
            Os.setenv("HOME", files.getAbsolutePath(), true);
            Os.setenv("JK2WZ_INSTALL", new File(files, "engine").getAbsolutePath(), true);
            Os.setenv("JK2WZ_LIBDIR", getApplicationInfo().nativeLibraryDir, true);
            Os.setenv("WARPZONE_DATA_JK2", SetupActivity.dataDir(this).getAbsolutePath(), true);
            Os.setenv("WARPZONE_HOME", new File(files, "warpzone").getAbsolutePath(), true);
            Os.setenv("WARPZONE_LAUNCHED", in.getBooleanExtra("warpzone.launched", false) ? "1" : "", true);
            String server = in.getStringExtra("warpzone.server");
            if (server != null && !server.isEmpty()) Os.setenv("WARPZONE_SERVER", server, true);
            Os.setenv("WARPZONE_VANILLA", in.getBooleanExtra("warpzone.vanilla", false) ? "1" : "0", true);
            Os.setenv("WARPZONE_ARGS", fresh && wzArgs != null ? String.join("\n", wzArgs) : "", true);
            String games = in.getStringExtra("warpzone.games");
            Os.setenv("WARPZONE_GAMES", games == null ? "" : games, true);
            String players = in.getStringExtra("warpzone.players");
            Os.setenv("WZ_ANDROID_PLAYERS", players == null ? "" : players, true);
            String identity = in.getStringExtra("warpzone.identity");
            Os.setenv("WZ_ANDROID_IDENTITY", identity == null ? "" : identity, true);
            String settings = in.getStringExtra("warpzone.settings");
            if (settings != null && !settings.isEmpty()) {
                File f = new File(files, "settings.json");
                try (OutputStream o = new FileOutputStream(f)) { o.write(settings.getBytes("UTF-8")); }
                Os.setenv("WARPZONE_SETTINGS", f.getAbsolutePath(), true);
            }
            // gl4es: quiet, and the GLES 2 backend
            Os.setenv("LIBGL_NOBANNER", "1", true);
            Os.setenv("LIBGL_ES", "2", true);
        } catch (Exception e) {
            Log.e(TAG, "environment", e);
        }

        super.onCreate(savedInstanceState);

        if (mLayout != null) {
            touch = new TouchControls(this);
            mLayout.addView(touch, new ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        }
    }

    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL2", "openal", "main" };
    }

    @Override
    protected String[] getArguments() {
        return args;
    }

    @Override
    protected void onNewIntent(Intent intent) {
        // SetupActivity restarts the process for new arguments; a plain start just comes back
        super.onNewIntent(intent);
    }

    // a controller or keyboard in use hides the touch controls; a touch brings them back
    @Override
    public boolean dispatchKeyEvent(KeyEvent event) {
        if (touch != null && event.getKeyCode() != KeyEvent.KEYCODE_BACK) {
            int src = event.getSource();
            if ((src & InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD
                || (src & InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK
                || (src & InputDevice.SOURCE_KEYBOARD) == InputDevice.SOURCE_KEYBOARD && !event.isSystem() && event.getDeviceId() > 0
                   && event.getDevice() != null && !event.getDevice().isVirtual()) {
                touch.setOtherInput(true);
            }
        }
        return super.dispatchKeyEvent(event);
    }

    @Override
    public boolean dispatchGenericMotionEvent(MotionEvent event) {
        if (touch != null && (event.getSource() & InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK) {
            touch.setOtherInput(true);
        }
        return super.dispatchGenericMotionEvent(event);
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        // the engine keeps its state in globals: never reuse this process
        android.os.Process.killProcess(android.os.Process.myPid());
    }
}
