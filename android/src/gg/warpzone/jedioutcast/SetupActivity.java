// JK2 Warpzone on Android: the app's entry. It unpacks the engine's own files, gets the
// player's game files (a folder or file picker; Warpzone's "Send to my other devices"
// puts them in Download/Warpzone/jedi-outcast) and starts the game (JK2Activity, in its
// own process) with the launcher's extras. GPLv2, like JK2MV.
package gg.warpzone.jedioutcast;

import android.app.Activity;
import android.app.ActivityManager;
import android.content.ContentResolver;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageInfo;
import android.content.res.AssetManager;
import android.database.Cursor;
import android.graphics.Color;
import android.graphics.Typeface;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.StatFs;
import android.provider.DocumentsContract;
import android.util.Log;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.ScrollView;
import android.widget.TextView;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.UUID;

public class SetupActivity extends Activity {
    private static final String TAG = "jk2wz";
    private static final int PICK_FOLDER = 1, PICK_FILES = 2;
    private static final String INITIAL = "content://com.android.externalstorage.documents/document/primary%3ADownload%2FWarpzone%2Fjedi-outcast";

    private Intent launch;
    private TextView status;
    private ProgressBar progress;
    private Button folderButton, filesButton;
    private final Handler ui = new Handler(Looper.getMainLooper());
    private volatile boolean busy;

    // the app's own folder on the shared storage (Android/data/<package>/files/gamedata):
    // a computer can copy the game files there too; uninstalling removes them
    static File dataDir(Context c) {
        File ext = c.getExternalFilesDir(null);
        if (ext != null && (ext.isDirectory() || ext.mkdirs())) return new File(ext, "gamedata");
        return new File(c.getFilesDir(), "gamedata");
    }

    static boolean haveData(Context c) {
        return new File(dataDir(c), "base/assets0.pk3").isFile();
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        launch = getIntent();
        handle();
    }

    @Override
    protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        launch = intent;
        if (!busy) handle();
    }

    private void handle() {
        try {
            unpackEngine();
        } catch (IOException e) {
            Log.e(TAG, "unpacking the engine files", e);
        }
        if (haveData(this)) {
            startGame();
        } else {
            showSetup();
        }
    }

    // the engine's own pk3s (menus, Warpzone pages) come with the APK: unpack them once per version
    private void unpackEngine() throws IOException {
        SharedPreferences prefs = getSharedPreferences("setup", MODE_PRIVATE);
        long stamp;
        try {
            PackageInfo pi = getPackageManager().getPackageInfo(getPackageName(), 0);
            stamp = pi.lastUpdateTime;
        } catch (Exception e) {
            stamp = 0;
        }
        File base = new File(getFilesDir(), "engine/base");
        if (prefs.getLong("engineStamp", -1) == stamp && new File(base, "assetsmv.pk3").isFile()) return;
        base.mkdirs();
        AssetManager am = getAssets();
        String[] names = am.list("engine/base");
        if (names != null) {
            for (String n : names) {
                File tmp = new File(base, n + ".tmp");
                try (InputStream in = am.open("engine/base/" + n); OutputStream out = new FileOutputStream(tmp)) {
                    copy(in, out, null, 0, 0);
                }
                if (!tmp.renameTo(new File(base, n))) throw new IOException("rename " + n);
            }
        }
        prefs.edit().putLong("engineStamp", stamp).apply();
    }

    private void startGame() {
        Intent in = launch != null ? launch : new Intent();
        String[] args = in.getStringArrayExtra("warpzone.args");
        boolean restart = (args != null && args.length > 0) || (in.getFlags() & Intent.FLAG_ACTIVITY_CLEAR_TOP) != 0;
        if (restart) stopGame();
        Intent g = new Intent(this, JK2Activity.class);
        if (in.getExtras() != null) g.putExtras(in.getExtras());
        g.putExtra("jk2wz.token", UUID.randomUUID().toString());
        // a restart must not bring back the old game's activity record (it would keep the old extras)
        // the game has a task of its own (taskAffinity), so every start comes through here
        g.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        if (restart) g.addFlags(Intent.FLAG_ACTIVITY_CLEAR_TASK);
        startActivity(g);
        finish();
        overridePendingTransition(0, 0);
    }

    // the launcher passes new arguments (join a room, another player): a running game restarts
    private void stopGame() {
        ActivityManager am = (ActivityManager) getSystemService(ACTIVITY_SERVICE);
        String name = getPackageName() + ":game";
        for (int tries = 0; tries < 30; tries++) {
            boolean running = false;
            List<ActivityManager.RunningAppProcessInfo> procs = am.getRunningAppProcesses();
            if (procs != null) {
                for (ActivityManager.RunningAppProcessInfo p : procs) {
                    if (name.equals(p.processName)) {
                        running = true;
                        android.os.Process.killProcess(p.pid);
                    }
                }
            }
            if (!running) return;
            try { Thread.sleep(100); } catch (InterruptedException ignored) { }
        }
    }

    private int dp(float v) {
        return (int) (v * getResources().getDisplayMetrics().density + 0.5f);
    }

    private void showSetup() {
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setPadding(dp(32), dp(28), dp(32), dp(28));
        box.setGravity(Gravity.CENTER_HORIZONTAL);
        box.setBackgroundColor(Color.rgb(12, 16, 24));

        TextView title = new TextView(this);
        title.setText(R.string.app_name);
        title.setTextColor(Color.WHITE);
        title.setTextSize(24);
        title.setTypeface(Typeface.DEFAULT_BOLD);
        title.setGravity(Gravity.CENTER);
        box.addView(title);

        TextView info = new TextView(this);
        info.setText(R.string.need_files);
        info.setTextColor(Color.rgb(200, 210, 225));
        info.setTextSize(16);
        info.setPadding(0, dp(16), 0, dp(16));
        info.setGravity(Gravity.CENTER);
        box.addView(info);

        folderButton = new Button(this);
        folderButton.setText(R.string.choose_folder);
        folderButton.setOnClickListener(v -> pickFolder());
        box.addView(folderButton);

        filesButton = new Button(this);
        filesButton.setText(R.string.choose_files);
        filesButton.setOnClickListener(v -> pickFiles());
        box.addView(filesButton);

        progress = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        progress.setMax(1000);
        progress.setVisibility(View.GONE);
        box.addView(progress, new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT));

        status = new TextView(this);
        status.setTextColor(Color.rgb(240, 200, 120));
        status.setTextSize(15);
        status.setPadding(0, dp(12), 0, 0);
        status.setGravity(Gravity.CENTER);
        box.addView(status);

        ScrollView sv = new ScrollView(this);
        sv.setFillViewport(true);
        sv.setBackgroundColor(Color.rgb(12, 16, 24));
        sv.addView(box);
        setContentView(sv);
    }

    private void pickFolder() {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);
        if (Build.VERSION.SDK_INT >= 26) i.putExtra(DocumentsContract.EXTRA_INITIAL_URI, Uri.parse(INITIAL));
        try {
            startActivityForResult(i, PICK_FOLDER);
        } catch (Exception e) {
            status.setText(e.toString());
        }
    }

    private void pickFiles() {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("*/*");
        i.putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true);
        if (Build.VERSION.SDK_INT >= 26) i.putExtra(DocumentsContract.EXTRA_INITIAL_URI, Uri.parse(INITIAL));
        try {
            startActivityForResult(i, PICK_FILES);
        } catch (Exception e) {
            status.setText(e.toString());
        }
    }

    private static final class Source {
        final Uri uri;
        final String name;
        final long size;
        Source(Uri uri, String name, long size) { this.uri = uri; this.name = name; this.size = size; }
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (result != RESULT_OK || data == null) return;
        final ContentResolver cr = getContentResolver();
        final List<Source> files = new ArrayList<>();
        if (request == PICK_FOLDER && data.getData() != null) {
            Uri tree = data.getData();
            findPaks(cr, tree, DocumentsContract.getTreeDocumentId(tree), 0, files);
        } else if (request == PICK_FILES) {
            if (data.getClipData() != null) {
                for (int i = 0; i < data.getClipData().getItemCount(); i++) addFile(cr, data.getClipData().getItemAt(i).getUri(), files);
            } else if (data.getData() != null) {
                addFile(cr, data.getData(), files);
            }
        }
        boolean hasAssets0 = false;
        for (Source s : files) if (s.name.equalsIgnoreCase("assets0.pk3")) hasAssets0 = true;
        if (!hasAssets0 && !new File(dataDir(this), "base/assets0.pk3").isFile()) {
            status.setText(R.string.not_found);
            return;
        }
        copyAll(files);
    }

    private static void addFile(ContentResolver cr, Uri uri, List<Source> out) {
        try (Cursor c = cr.query(uri, new String[] { "_display_name", "_size" }, null, null, null)) {
            if (c != null && c.moveToFirst()) {
                String name = c.getString(0);
                if (name != null && name.toLowerCase(Locale.ROOT).endsWith(".pk3")) out.add(new Source(uri, name, c.getLong(1)));
            }
        } catch (Exception e) {
            Log.w(TAG, "file " + uri, e);
        }
    }

    // the folder that holds assets0.pk3 (GameData/base), within four levels of the chosen one
    private static boolean findPaks(ContentResolver cr, Uri tree, String docId, int depth, List<Source> out) {
        Uri children = DocumentsContract.buildChildDocumentsUriUsingTree(tree, docId);
        List<String> dirs = new ArrayList<>();
        List<Source> paks = new ArrayList<>();
        boolean here = false;
        try (Cursor c = cr.query(children, new String[] {
                DocumentsContract.Document.COLUMN_DOCUMENT_ID, DocumentsContract.Document.COLUMN_DISPLAY_NAME,
                DocumentsContract.Document.COLUMN_MIME_TYPE, DocumentsContract.Document.COLUMN_SIZE }, null, null, null)) {
            while (c != null && c.moveToNext()) {
                String id = c.getString(0), name = c.getString(1), mime = c.getString(2);
                if (DocumentsContract.Document.MIME_TYPE_DIR.equals(mime)) {
                    dirs.add(id);
                } else if (name != null && name.toLowerCase(Locale.ROOT).endsWith(".pk3")) {
                    paks.add(new Source(DocumentsContract.buildDocumentUriUsingTree(tree, id), name, c.getLong(3)));
                    if (name.equalsIgnoreCase("assets0.pk3")) here = true;
                }
            }
        } catch (Exception e) {
            Log.w(TAG, "folder " + docId, e);
        }
        if (here) {
            out.addAll(paks);
            return true;
        }
        if (depth >= 4) return false;
        for (String d : dirs) if (findPaks(cr, tree, d, depth + 1, out)) return true;
        return false;
    }

    private void copyAll(final List<Source> files) {
        busy = true;
        folderButton.setEnabled(false);
        filesButton.setEnabled(false);
        progress.setVisibility(View.VISIBLE);
        new Thread(() -> {
            File base = new File(dataDir(this), "base");
            base.mkdirs();
            long total = 0;
            for (Source s : files) total += Math.max(0, s.size);
            long free = new StatFs(base.getAbsolutePath()).getAvailableBytes();
            if (total > free) {
                final String msg = getString(R.string.no_space, (total - free) / (1024 * 1024) + 1);
                ui.post(() -> done(msg));
                return;
            }
            long[] copied = { 0 };
            try {
                for (Source s : files) {
                    String name = s.name.toLowerCase(Locale.ROOT);
                    File dst = new File(base, name);
                    if (dst.isFile() && dst.length() == s.size) {
                        copied[0] += s.size;
                        continue;
                    }
                    File tmp = new File(base, name + ".tmp");
                    final long all = total;
                    try (InputStream in = getContentResolver().openInputStream(s.uri); OutputStream out = new FileOutputStream(tmp)) {
                        if (in == null) throw new IOException(s.name);
                        copy(in, out, (n) -> {
                            copied[0] += n;
                            final int p = all > 0 ? (int) (copied[0] * 1000 / all) : 0;
                            ui.post(() -> {
                                progress.setProgress(p);
                                status.setText(getString(R.string.copying, s.name, p / 10));
                            });
                        }, 0, 0);
                    }
                    if (!tmp.renameTo(dst)) throw new IOException("rename " + name);
                }
            } catch (Exception e) {
                Log.e(TAG, "copy", e);
                final String msg = getString(R.string.failed, e.getMessage());
                ui.post(() -> done(msg));
                return;
            }
            ui.post(() -> done(null));
        }, "jk2wz-copy").start();
    }

    private void done(String error) {
        busy = false;
        folderButton.setEnabled(true);
        filesButton.setEnabled(true);
        progress.setVisibility(View.GONE);
        if (error != null) {
            status.setText(error);
        } else if (haveData(this)) {
            startGame();
        } else {
            status.setText(R.string.not_found);
        }
    }

    interface Progress { void add(long n); }

    private static void copy(InputStream in, OutputStream out, Progress p, long a, long b) throws IOException {
        byte[] buf = new byte[1 << 16];
        int n;
        long pending = 0;
        while ((n = in.read(buf)) > 0) {
            out.write(buf, 0, n);
            pending += n;
            if (p != null && pending >= (4 << 20)) {
                p.add(pending);
                pending = 0;
            }
        }
        if (p != null && pending > 0) p.add(pending);
    }
}
