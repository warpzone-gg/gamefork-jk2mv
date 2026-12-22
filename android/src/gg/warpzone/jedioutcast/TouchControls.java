// JK2 Warpzone on Android: touch controls drawn over the game. The left side is a
// move stick (analog: a light push walks), a finger on the right side looks around,
// and the buttons hold the engine's commands (+attack ...). In menus only the keyboard
// button shows; taps reach the game (sys_android.cpp: tap = cursor there + click).
// The events go to the engine through JNI (sys_android.cpp). GPLv2, like JK2MV.
package gg.warpzone.jedioutcast;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.os.Handler;
import android.os.Looper;
import android.view.MotionEvent;
import android.view.View;

import java.util.Locale;

public class TouchControls extends View {
    static native void nativeCommand(String cmd);
    static native void nativeKey(int key, boolean down);
    static native void nativeLook(float dx, float dy);
    static native void nativeMove(int x, int y);
    static native void nativeKeyboard(boolean show);
    static native int nativeState();

    // engine keys (src/menu/keycodes.h fakeAscii_t)
    private static final int A_ESCAPE = 27;

    private static final int ROLE_NONE = 0, ROLE_STICK = 1, ROLE_LOOK = 2, ROLE_BUTTON = 3;

    private static final class Button {
        final String label;
        final String cmd;      // "+attack": held; "weapnext": once; null: key
        final int key;
        final boolean look;    // the finger on it also looks around (attack)
        final float fx, fy, fr; // centre from the right/bottom edge and radius, in units (height / 10)
        final boolean fromLeft, fromTop;
        float x, y, r;
        int pointer = -1;

        Button(String label, String cmd, int key, boolean look, float fx, float fy, float fr, boolean fromLeft, boolean fromTop) {
            this.label = label; this.cmd = cmd; this.key = key; this.look = look;
            this.fx = fx; this.fy = fy; this.fr = fr; this.fromLeft = fromLeft; this.fromTop = fromTop;
        }
    }

    private final Button[] buttons;
    private final Button keyboard;
    private final Paint fill = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint ring = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint text = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Handler handler = new Handler(Looper.getMainLooper());

    private int state = -1;
    private boolean otherInput;
    private boolean keyboardShown;
    private float unit = 100;

    private int stickPointer = -1;
    private float stickX, stickY, stickDx, stickDy;
    private int lookPointer = -1;
    private final float[] lastX = new float[16], lastY = new float[16];
    private final int[] role = new int[16];

    public TouchControls(Context context) {
        super(context);
        String[] l = labels();
        buttons = new Button[] {
            new Button(l[0], "+attack", 0, true, 2.6f, 3.0f, 1.1f, false, false),
            new Button(l[1], "+altattack", 0, true, 4.9f, 1.9f, 0.8f, false, false),
            new Button(l[2], "+moveup", 0, false, 1.1f, 5.3f, 0.8f, false, false),
            new Button(l[3], "+movedown", 0, false, 4.75f, 4.2f, 0.7f, false, false),
            new Button(l[4], "+useforce", 0, false, 3.0f, 6.4f, 0.75f, false, false),
            new Button(l[5], "forcenext", 0, false, 4.7f, 6.4f, 0.5f, false, false),
            new Button(l[6], "+use", 0, false, 1.2f, 7.0f, 0.6f, false, false),
            new Button(l[7], "weapnext", 0, false, 6.7f, 1.2f, 0.65f, false, false),
            new Button(l[8], "saberAttackCycle", 0, false, 6.6f, 3.0f, 0.6f, false, false),
            new Button("☰", null, A_ESCAPE, false, 0.9f, 0.9f, 0.6f, true, true),
            new Button(l[9], "+scores", 0, false, 2.4f, 0.9f, 0.6f, true, true),
            new Button(l[10], "messagemode", 0, false, 3.9f, 0.9f, 0.6f, true, true),
        };
        keyboard = new Button("⌨", null, 0, false, 0.9f, 0.9f, 0.6f, true, true);
        fill.setStyle(Paint.Style.FILL);
        ring.setStyle(Paint.Style.STROKE);
        text.setColor(Color.argb(220, 255, 255, 255));
        text.setTextAlign(Paint.Align.CENTER);
        for (int i = 0; i < role.length; i++) role[i] = ROLE_NONE;
        poll();
    }

    // the button labels in the player's language (en, de, fr, es, zh, ru)
    private static String[] labels() {
        String lang = Locale.getDefault().getLanguage();
        switch (lang) {
            case "de": return new String[] { "Angriff", "Alt", "Sprung", "Ducken", "Macht", "Macht ›", "Benutzen", "Waffe ›", "Stil", "Punkte", "Chat" };
            case "fr": return new String[] { "Attaque", "Alt", "Saut", "Accroupi", "Force", "Force ›", "Utiliser", "Arme ›", "Style", "Scores", "Chat" };
            case "es": return new String[] { "Ataque", "Alt", "Salto", "Agachar", "Fuerza", "Fuerza ›", "Usar", "Arma ›", "Estilo", "Puntos", "Chat" };
            case "zh": return new String[] { "攻击", "副攻", "跳", "蹲", "原力", "原力 ›", "使用", "武器 ›", "架势", "比分", "聊天" };
            case "ru": return new String[] { "Атака", "Альт", "Прыжок", "Присесть", "Сила", "Сила ›", "Исп.", "Оружие ›", "Стиль", "Счёт", "Чат" };
            default: return new String[] { "Attack", "Alt", "Jump", "Crouch", "Force", "Force ›", "Use", "Weapon ›", "Stance", "Scores", "Chat" };
        }
    }

    // the engine says whether a game is being played (1) or a menu/console is open (0)
    private void poll() {
        int s;
        try {
            s = nativeState();
        } catch (UnsatisfiedLinkError e) {
            s = 0;
        }
        if (s != state) {
            if (s != 1) releaseAll();
            state = s;
            if (s == 1 && keyboardShown) {
                keyboardShown = false;
            }
            invalidate();
        }
        handler.postDelayed(this::poll, 100);
    }

    void setOtherInput(boolean other) {
        if (other == otherInput) return;
        otherInput = other;
        if (other) releaseAll();
        post(this::invalidate);
    }

    private boolean playing() {
        return state == 1 && !otherInput;
    }

    @Override
    protected void onSizeChanged(int w, int h, int ow, int oh) {
        unit = Math.min(w, h) / 10.0f;
        for (Button b : buttons) place(b, w, h);
        place(keyboard, w, h);
        text.setTextSize(unit * 0.3f);
        ring.setStrokeWidth(Math.max(2f, unit * 0.04f));
    }

    private void place(Button b, int w, int h) {
        b.x = b.fromLeft ? b.fx * unit : w - b.fx * unit;
        b.y = b.fromTop ? b.fy * unit : h - b.fy * unit;
        b.r = b.fr * unit;
    }

    @Override
    protected void onDraw(Canvas c) {
        if (otherInput) return;
        if (state != 1) {
            drawButton(c, keyboard, keyboardShown);
            return;
        }
        for (Button b : buttons) drawButton(c, b, b.pointer >= 0);
        if (stickPointer >= 0) {
            float R = unit * 1.6f;
            fill.setColor(Color.argb(40, 255, 255, 255));
            c.drawCircle(stickX, stickY, R, fill);
            ring.setColor(Color.argb(110, 255, 255, 255));
            c.drawCircle(stickX, stickY, R, ring);
            fill.setColor(Color.argb(120, 255, 255, 255));
            c.drawCircle(stickX + stickDx * R, stickY + stickDy * R, unit * 0.6f, fill);
        } else {
            // where the stick appears
            ring.setColor(Color.argb(50, 255, 255, 255));
            c.drawCircle(unit * 3.4f, getHeight() - unit * 3.4f, unit * 1.6f, ring);
        }
    }

    private void drawButton(Canvas c, Button b, boolean pressed) {
        fill.setColor(pressed ? Color.argb(110, 120, 170, 255) : Color.argb(55, 0, 0, 0));
        c.drawCircle(b.x, b.y, b.r, fill);
        ring.setColor(Color.argb(pressed ? 200 : 120, 255, 255, 255));
        c.drawCircle(b.x, b.y, b.r, ring);
        c.drawText(b.label, b.x, b.y - (text.descent() + text.ascent()) / 2, text);
    }

    private Button hit(float x, float y) {
        Button best = null;
        float bestD = Float.MAX_VALUE;
        for (Button b : buttons) {
            float dx = x - b.x, dy = y - b.y, d = dx * dx + dy * dy;
            float rr = b.r * 1.15f;
            if (d <= rr * rr && d < bestD) {
                best = b;
                bestD = d;
            }
        }
        return best;
    }

    @Override
    public boolean onTouchEvent(MotionEvent e) {
        int action = e.getActionMasked();
        int idx = e.getActionIndex();
        int id = e.getPointerId(idx);
        float x = e.getX(idx), y = e.getY(idx);

        if (otherInput) {
            if (action == MotionEvent.ACTION_DOWN) setOtherInput(false);
            if (state != 1) return false;
        }
        if (state != 1) {
            // menus: only the keyboard button is ours, the rest goes to the game
            if (action == MotionEvent.ACTION_DOWN) {
                float dx = x - keyboard.x, dy = y - keyboard.y;
                if (dx * dx + dy * dy <= keyboard.r * keyboard.r * 1.3f) {
                    keyboardShown = !keyboardShown;
                    nativeKeyboard(keyboardShown);
                    invalidate();
                    return true;
                }
                return false;
            }
            return true;
        }
        if (id >= role.length) return true;

        switch (action) {
            case MotionEvent.ACTION_DOWN:
            case MotionEvent.ACTION_POINTER_DOWN: {
                Button b = hit(x, y);
                lastX[id] = x;
                lastY[id] = y;
                if (b != null && b.pointer < 0) {
                    b.pointer = id;
                    role[id] = ROLE_BUTTON;
                    press(b, true);
                } else if (x < getWidth() * 0.4f && stickPointer < 0) {
                    stickPointer = id;
                    role[id] = ROLE_STICK;
                    stickX = x;
                    stickY = y;
                    stickDx = stickDy = 0;
                } else if (lookPointer < 0) {
                    lookPointer = id;
                    role[id] = ROLE_LOOK;
                } else {
                    role[id] = ROLE_NONE;
                }
                invalidate();
                break;
            }
            case MotionEvent.ACTION_MOVE:
                for (int i = 0; i < e.getPointerCount(); i++) {
                    int pid = e.getPointerId(i);
                    if (pid >= role.length) continue;
                    float px = e.getX(i), py = e.getY(i);
                    if (role[pid] == ROLE_STICK) {
                        float R = unit * 1.6f;
                        float dx = (px - stickX) / R, dy = (py - stickY) / R;
                        float len = (float) Math.sqrt(dx * dx + dy * dy);
                        if (len > 1f) {
                            // the stick follows a finger that goes past its edge
                            stickX += (dx / len) * (len - 1f) * R;
                            stickY += (dy / len) * (len - 1f) * R;
                            dx /= len;
                            dy /= len;
                        }
                        stickDx = dx;
                        stickDy = dy;
                        nativeMove((int) (dx * 32767), (int) (dy * 32767));
                        invalidate();
                    } else if (role[pid] == ROLE_LOOK || role[pid] == ROLE_BUTTON && lookingButton(pid)) {
                        look(px - lastX[pid], py - lastY[pid]);
                    }
                    lastX[pid] = px;
                    lastY[pid] = py;
                }
                break;
            case MotionEvent.ACTION_UP:
            case MotionEvent.ACTION_POINTER_UP:
            case MotionEvent.ACTION_CANCEL:
                if (action == MotionEvent.ACTION_CANCEL) {
                    releaseAll();
                } else {
                    release(id);
                }
                invalidate();
                break;
        }
        return true;
    }

    private boolean lookingButton(int pid) {
        for (Button b : buttons) if (b.pointer == pid) return b.look;
        return false;
    }

    // a finger across the whole width turns about half way round (sensitivity 5)
    private void look(float dx, float dy) {
        float k = 1600f / Math.max(1, getWidth());
        nativeLook(dx * k, dy * k);
    }

    private void press(Button b, boolean down) {
        if (b.cmd == null) {
            nativeKey(b.key, down);
        } else if (b.cmd.startsWith("+")) {
            nativeCommand(down ? b.cmd : "-" + b.cmd.substring(1));
        } else if (down) {
            nativeCommand(b.cmd);
        }
    }

    private void release(int id) {
        if (id < 0 || id >= role.length) return;
        if (role[id] == ROLE_STICK && stickPointer == id) {
            stickPointer = -1;
            stickDx = stickDy = 0;
            nativeMove(0, 0);
        } else if (role[id] == ROLE_LOOK && lookPointer == id) {
            lookPointer = -1;
        } else if (role[id] == ROLE_BUTTON) {
            for (Button b : buttons) {
                if (b.pointer == id) {
                    b.pointer = -1;
                    press(b, false);
                }
            }
        }
        role[id] = ROLE_NONE;
    }

    private void releaseAll() {
        for (int i = 0; i < role.length; i++) {
            if (role[i] != ROLE_NONE) release(i);
        }
        stickPointer = -1;
        lookPointer = -1;
        invalidate();
    }
}
