package dev.maskward.game;

import android.app.Activity;
import android.graphics.Color;
import android.graphics.Insets;
import android.graphics.Typeface;
import android.opengl.GLSurfaceView;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.util.TypedValue;
import android.view.Display;
import android.view.DisplayCutout;
import android.view.Gravity;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;

import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public class MainActivity extends Activity {
    static {
        System.loadLibrary("maskward");
    }

    private static final int BG_HUD        = Color.argb(175, 10, 16, 26);
    private static final int BG_CARD       = Color.argb(215, 10, 16, 26);
    private static final int BG_CHOICE     = Color.argb(225, 22, 38, 56);
    private static final int BG_CHOICE_SEL = Color.argb(245, 34, 96, 128);
    private static final int BG_ACTION     = Color.argb(220, 22, 92, 114);
    private static final int BG_VEIL       = Color.argb(235, 180, 132, 32);
    private static final int BG_WARN       = Color.argb(225, 152, 54, 54);
    private static final int BG_DISABLED   = Color.argb(145, 34, 44, 56);

    private static native void nativeInit();
    private static native void nativeResize(int width, int height);
    private static native void nativeDraw();
    private static native void nativeSetAnalog(float rx, float ry, float lt, float rt);
    private static native void nativeOrbit(float dYaw, float dPitch);
    private static native void nativeZoom(float factor);
    private static native void nativePan(float dRight, float dForward);
    private static native void nativeTap(float nx, float ny);
    private static native void nativePadMove(int dx, int dy);
    private static native void nativePadConfirm();
    private static native void nativePadCancel();
    private static native void nativePadFocusUnit();
    private static native void nativePadNextEnemy();
    private static native void nativeChoose(int idx);
    private static native void nativeShift();
    private static native void nativeEndTurn();
    private static native void nativeReset();
    private static native void nativeRecenter();
    private static native int nativeGetPhase();
    private static native int nativeGetDlgCursor();
    private static native int nativeGetShiftState();
    private static native int nativeGetSpeakerAccent();
    private static native String nativeGetHud();
    private static native String nativeGetLog();
    private static native String[] nativeGetDialoguePack();
    private static native String nativeGetSummaryText();

    private GLSurfaceView glView;
    private TextView hudText, logText;
    private LinearLayout dlgCard, endCard, combatBar;
    private View dlgAccent;
    private TextView dlgTitle, dlgSpeaker, dlgBody, endBody;
    private final Button[] choiceBtns = new Button[3];
    private Button shiftBtn, turnBtn;
    private final Handler uiHandler = new Handler(Looper.getMainLooper());
    private int viewW = 1, viewH = 1;
    private int safeLeft = 0, safeTop = 0, safeRight = 0, safeBottom = 0;

    private float lastX, lastY, startX, startY, lastSpan, lastMidX, lastMidY;
    private boolean moved = false, twoFinger = false;
    private float targetRefreshHz = 120.0f;

    /* Gamepad directional hold-repeat + double-Select reset protection */
    private int heldDx = 0, heldDy = 0;
    private boolean l2Held = false, r2Held = false;
    private float trigLt = 0.0f, trigRt = 0.0f, stickRx = 0.0f, stickRy = 0.0f;
    private long lastSelectMs = 0L;
    private String localNotice = null;
    private long localNoticeUntilMs = 0L;

    private final Runnable padRepeat = new Runnable() {
        @Override public void run() {
            if (heldDx != 0 || heldDy != 0) {
                final int dx = heldDx, dy = heldDy;
                runGlThenSync(() -> nativePadMove(dx, dy));
                uiHandler.postDelayed(this, 120);
            }
        }
    };

    private final Runnable uiTick = new Runnable() {
        @Override public void run() {
            syncUi();
            uiHandler.postDelayed(this, 180);
        }
    };

    private void setPadDir(int dx, int dy) {
        if (dx == heldDx && dy == heldDy) return;
        heldDx = dx;
        heldDy = dy;
        uiHandler.removeCallbacks(padRepeat);
        if (dx != 0 || dy != 0) {
            final int sx = dx, sy = dy;
            runGlThenSync(() -> nativePadMove(sx, sy));
            uiHandler.postDelayed(padRepeat, 250);
        }
    }

    private void pushAnalog() {
        float lt = l2Held ? 1.0f : trigLt;
        float rt = r2Held ? 1.0f : trigRt;
        nativeSetAnalog(stickRx, stickRy, lt, rt);
    }

    private void syncUi() {
        if (hudText == null) return;
        int phase = nativeGetPhase();
        hudText.setText(nativeGetHud());
        String lg = nativeGetLog();
        if (localNotice != null && SystemClock.uptimeMillis() < localNoticeUntilMs) {
            lg = localNotice;
        }
        logText.setText(lg);

        if (phase == 0) {
            dlgCard.setVisibility(View.VISIBLE);
            combatBar.setVisibility(View.GONE);
            logText.setVisibility(View.GONE);
            endCard.setVisibility(View.GONE);
            String[] pack = nativeGetDialoguePack();
            int sel = nativeGetDlgCursor();
            if (pack != null && pack.length >= 6) {
                dlgAccent.setBackgroundColor(nativeGetSpeakerAccent());
                dlgTitle.setText(pack[0]);
                dlgSpeaker.setText(pack[1]);
                dlgBody.setText(pack[2]);
                for (int i = 0; i < 3; ++i) {
                    boolean active = (i == sel);
                    choiceBtns[i].setText((active ? "▶ " : "   ") + pack[3 + i]);
                    choiceBtns[i].setBackgroundColor(active ? BG_CHOICE_SEL : BG_CHOICE);
                    choiceBtns[i].setTextColor(active ? Color.WHITE : Color.rgb(212, 226, 238));
                }
            }
        } else if (phase == 1) {
            dlgCard.setVisibility(View.GONE);
            endCard.setVisibility(View.GONE);
            combatBar.setVisibility(View.VISIBLE);
            logText.setVisibility(lg.isEmpty() ? View.GONE : View.VISIBLE);

            int st = nativeGetShiftState();
            int charges = st & 0xFF;
            boolean veiled = (st & 256) != 0;
            boolean oranActive = (st & 512) != 0;
            if (veiled) {
                shiftBtn.setText("[X] VEILED");
                shiftBtn.setBackgroundColor(BG_VEIL);
                shiftBtn.setEnabled(false);
            } else {
                shiftBtn.setText("[X] SHIFT (" + charges + ")");
                boolean canUse = (charges > 0) && oranActive;
                shiftBtn.setBackgroundColor(canUse ? BG_ACTION : BG_DISABLED);
                shiftBtn.setEnabled(canUse);
            }
        } else {
            dlgCard.setVisibility(View.GONE);
            combatBar.setVisibility(View.GONE);
            logText.setVisibility(View.GONE);
            endCard.setVisibility(View.VISIBLE);
            endBody.setText(nativeGetSummaryText());
        }
    }

    private void runGlThenSync(Runnable r) {
        glView.queueEvent(() -> {
            r.run();
            runOnUiThread(this::syncUi);
        });
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        if (android.os.Build.VERSION.SDK_INT >= 30) {
            getWindow().setDecorFitsSystemWindows(false);
            WindowManager.LayoutParams lp = getWindow().getAttributes();
            lp.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS;
            getWindow().setAttributes(lp);
        } else if (android.os.Build.VERSION.SDK_INT >= 28) {
            WindowManager.LayoutParams lp = getWindow().getAttributes();
            lp.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            getWindow().setAttributes(lp);
        }
        requestMaxRefreshRate();

        FrameLayout root = new FrameLayout(this);
        root.setFocusable(false);

        glView = new GLSurfaceView(this);
        glView.setEGLContextClientVersion(3);
        glView.setEGLConfigChooser(8, 8, 8, 8, 24, 0);
        glView.setPreserveEGLContextOnPause(false);
        glView.setFocusableInTouchMode(true);
        glView.setRenderer(new GLSurfaceView.Renderer() {
            @Override public void onSurfaceCreated(GL10 gl, EGLConfig config) {
                nativeInit();
                runOnUiThread(MainActivity.this::syncUi);
            }
            @Override public void onSurfaceChanged(GL10 gl, int width, int height) {
                viewW = Math.max(1, width);
                viewH = Math.max(1, height);
                nativeResize(viewW, viewH);
                runOnUiThread(MainActivity.this::applySurfaceFrameRate);
            }
            @Override public void onDrawFrame(GL10 gl) {
                nativeDraw();
            }
        });
        glView.setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);
        root.addView(glView, new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT));

        // Top-left HUD strip
        hudText = new TextView(this);
        hudText.setTextColor(Color.rgb(232, 242, 250));
        hudText.setBackgroundColor(BG_HUD);
        hudText.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f);
        hudText.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        hudText.setPadding(20, 10, 20, 10);
        final FrameLayout.LayoutParams hudLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.TOP | Gravity.START);
        hudLp.setMargins(20, 14, 0, 0);
        root.addView(hudText, hudLp);

        // Top-right mini pills (CAM, RST)
        final LinearLayout topBar = new LinearLayout(this);
        topBar.setOrientation(LinearLayout.HORIZONTAL);
        Button camBtn = makeChip("CAM", BG_HUD);
        camBtn.setOnClickListener(v -> glView.queueEvent(MainActivity::nativeRecenter));
        Button rstBtn = makeChip("RST", BG_WARN);
        rstBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeReset));
        topBar.addView(camBtn);
        LinearLayout.LayoutParams rstLp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        rstLp.setMargins(10, 0, 0, 0);
        topBar.addView(rstBtn, rstLp);
        final FrameLayout.LayoutParams topBarLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.TOP | Gravity.END);
        topBarLp.setMargins(0, 14, 20, 0);
        root.addView(topBar, topBarLp);

        // Bottom-left compact event banner (combat)
        logText = new TextView(this);
        logText.setTextColor(Color.rgb(236, 244, 248));
        logText.setBackgroundColor(BG_HUD);
        logText.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f);
        logText.setPadding(22, 12, 22, 12);
        final FrameLayout.LayoutParams logLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.BOTTOM | Gravity.START);
        logLp.setMargins(20, 0, 0, 18);
        root.addView(logText, logLp);

        // Bottom-right tactical action bar (combat)
        combatBar = new LinearLayout(this);
        combatBar.setOrientation(LinearLayout.HORIZONTAL);
        shiftBtn = makeChip("[X] SHIFT (1)", BG_ACTION);
        shiftBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12f);
        shiftBtn.setPadding(26, 14, 26, 14);
        shiftBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeShift));
        turnBtn = makeChip("[Y] END TURN", BG_CHOICE);
        turnBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12f);
        turnBtn.setPadding(28, 14, 28, 14);
        turnBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeEndTurn));
        combatBar.addView(shiftBtn);
        LinearLayout.LayoutParams turnLp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        turnLp.setMargins(12, 0, 0, 0);
        combatBar.addView(turnBtn, turnLp);
        final FrameLayout.LayoutParams cBarLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.BOTTOM | Gravity.END);
        cBarLp.setMargins(0, 0, 20, 16);
        root.addView(combatBar, cBarLp);

        // Bottom narrative dialogue card (dialogue phase)
        dlgCard = new LinearLayout(this);
        dlgCard.setOrientation(LinearLayout.VERTICAL);
        dlgCard.setBackgroundColor(BG_CARD);
        dlgCard.setPadding(24, 14, 24, 14);

        LinearLayout hdrRow = new LinearLayout(this);
        hdrRow.setOrientation(LinearLayout.HORIZONTAL);
        hdrRow.setGravity(Gravity.CENTER_VERTICAL);
        dlgAccent = new View(this);
        hdrRow.addView(dlgAccent, new LinearLayout.LayoutParams(10, 32));
        dlgSpeaker = new TextView(this);
        dlgSpeaker.setTextColor(Color.WHITE);
        dlgSpeaker.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12.5f);
        dlgSpeaker.setTypeface(Typeface.SANS_SERIF, Typeface.BOLD);
        LinearLayout.LayoutParams spLp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        spLp.setMargins(14, 0, 20, 0);
        hdrRow.addView(dlgSpeaker, spLp);
        dlgTitle = new TextView(this);
        dlgTitle.setTextColor(Color.rgb(168, 198, 218));
        dlgTitle.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11f);
        dlgTitle.setTypeface(Typeface.MONOSPACE);
        hdrRow.addView(dlgTitle);
        TextView padHint = new TextView(this);
        padHint.setText("   ·  D-Pad + [A]");
        padHint.setTextColor(Color.rgb(126, 162, 186));
        padHint.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.5f);
        padHint.setTypeface(Typeface.MONOSPACE);
        hdrRow.addView(padHint);
        dlgCard.addView(hdrRow);

        dlgBody = new TextView(this);
        dlgBody.setTextColor(Color.rgb(228, 236, 244));
        dlgBody.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12.5f);
        dlgBody.setLineSpacing(2.0f, 1.08f);
        dlgBody.setPadding(0, 8, 0, 10);
        dlgCard.addView(dlgBody);

        for (int i = 0; i < 3; ++i) {
            final int idx = i;
            Button b = new Button(this);
            b.setAllCaps(false);
            b.setFocusable(false);
            b.setFocusableInTouchMode(false);
            b.setGravity(Gravity.START | Gravity.CENTER_VERTICAL);
            b.setTextColor(Color.rgb(238, 246, 255));
            b.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12f);
            b.setBackgroundColor(i == 0 ? BG_CHOICE_SEL : BG_CHOICE);
            b.setPadding(22, 8, 22, 8);
            b.setMinimumHeight(0);
            b.setOnClickListener(v -> runGlThenSync(() -> nativeChoose(idx)));
            LinearLayout.LayoutParams cLp = new LinearLayout.LayoutParams(
                    LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT);
            cLp.setMargins(0, i == 0 ? 0 : 7, 0, 0);
            dlgCard.addView(b, cLp);
            choiceBtns[i] = b;
        }
        final FrameLayout.LayoutParams dlgLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.BOTTOM);
        dlgLp.setMargins(28, 0, 28, 12);
        root.addView(dlgCard, dlgLp);

        // Ending / aftermath card
        endCard = new LinearLayout(this);
        endCard.setOrientation(LinearLayout.VERTICAL);
        endCard.setBackgroundColor(BG_CARD);
        endCard.setPadding(36, 24, 36, 24);
        endCard.setGravity(Gravity.CENTER_HORIZONTAL);
        endBody = new TextView(this);
        endBody.setTextColor(Color.rgb(235, 245, 250));
        endBody.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13.5f);
        endBody.setGravity(Gravity.CENTER);
        endBody.setLineSpacing(4.0f, 1.15f);
        endCard.addView(endBody);
        Button replayBtn = makeChip("[A] PLAY AGAIN", BG_ACTION);
        replayBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13.5f);
        replayBtn.setPadding(40, 14, 40, 14);
        replayBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeReset));
        LinearLayout.LayoutParams rpLp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        rpLp.setMargins(0, 18, 0, 0);
        endCard.addView(replayBtn, rpLp);
        final FrameLayout.LayoutParams endLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.CENTER);
        root.addView(endCard, endLp);

        root.setOnApplyWindowInsetsListener((v, insets) -> {
            safeLeft = safeTop = safeRight = safeBottom = 0;
            if (android.os.Build.VERSION.SDK_INT >= 30) {
                Insets cut = insets.getInsets(WindowInsets.Type.displayCutout());
                safeLeft = cut.left; safeTop = cut.top; safeRight = cut.right; safeBottom = cut.bottom;
            } else if (android.os.Build.VERSION.SDK_INT >= 28) {
                DisplayCutout dc = insets.getDisplayCutout();
                if (dc != null) {
                    safeLeft = dc.getSafeInsetLeft();
                    safeTop = dc.getSafeInsetTop();
                    safeRight = dc.getSafeInsetRight();
                    safeBottom = dc.getSafeInsetBottom();
                }
            }
            hudLp.setMargins(20 + safeLeft, 14 + safeTop, 0, 0);
            hudText.setLayoutParams(hudLp);
            topBarLp.setMargins(0, 14 + safeTop, 20 + safeRight, 0);
            topBar.setLayoutParams(topBarLp);
            logLp.setMargins(20 + safeLeft, 0, 0, 18 + safeBottom);
            logText.setLayoutParams(logLp);
            cBarLp.setMargins(0, 0, 20 + safeRight, 16 + safeBottom);
            combatBar.setLayoutParams(cBarLp);
            dlgLp.setMargins(28 + safeLeft, 0, 28 + safeRight, 12 + safeBottom);
            dlgCard.setLayoutParams(dlgLp);
            return insets;
        });

        setContentView(root);
        glView.requestFocus();
        hideSystemUI();
    }

    private Button makeChip(String label, int bg) {
        Button b = new Button(this);
        b.setText(label);
        b.setFocusable(false);
        b.setFocusableInTouchMode(false);
        b.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11f);
        b.setTextColor(Color.WHITE);
        b.setBackgroundColor(bg);
        b.setPadding(22, 8, 22, 8);
        b.setMinimumHeight(0);
        b.setMinimumWidth(0);
        return b;
    }

    private void hideSystemUI() {
        View decor = getWindow().getDecorView();
        WindowInsetsController ic = decor.getWindowInsetsController();
        if (ic != null) {
            ic.hide(WindowInsets.Type.statusBars() | WindowInsets.Type.navigationBars());
            ic.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
        }
    }

    @Override
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        if (event.getRepeatCount() > 0 &&
            (keyCode == KeyEvent.KEYCODE_BUTTON_A || keyCode == KeyEvent.KEYCODE_BUTTON_B ||
             keyCode == KeyEvent.KEYCODE_BUTTON_X || keyCode == KeyEvent.KEYCODE_BUTTON_Y ||
             keyCode == KeyEvent.KEYCODE_BUTTON_L1 || keyCode == KeyEvent.KEYCODE_BUTTON_R1 ||
             keyCode == KeyEvent.KEYCODE_BUTTON_START || keyCode == KeyEvent.KEYCODE_BUTTON_SELECT)) {
            return true;
        }
        switch (keyCode) {
            case KeyEvent.KEYCODE_DPAD_UP:
                setPadDir(0, 1);
                return true;
            case KeyEvent.KEYCODE_DPAD_DOWN:
                setPadDir(0, -1);
                return true;
            case KeyEvent.KEYCODE_DPAD_LEFT:
                setPadDir(-1, 0);
                return true;
            case KeyEvent.KEYCODE_DPAD_RIGHT:
                setPadDir(1, 0);
                return true;
            case KeyEvent.KEYCODE_BUTTON_A:
            case KeyEvent.KEYCODE_ENTER:
            case KeyEvent.KEYCODE_DPAD_CENTER:
                runGlThenSync(MainActivity::nativePadConfirm);
                return true;
            case KeyEvent.KEYCODE_BUTTON_B:
            case KeyEvent.KEYCODE_BACK:
                if (nativeGetPhase() == 1) {
                    runGlThenSync(MainActivity::nativePadCancel);
                    return true;
                }
                return super.onKeyDown(keyCode, event);
            case KeyEvent.KEYCODE_BUTTON_X:
                runGlThenSync(MainActivity::nativeShift);
                return true;
            case KeyEvent.KEYCODE_BUTTON_Y:
                runGlThenSync(MainActivity::nativeEndTurn);
                return true;
            case KeyEvent.KEYCODE_BUTTON_L1:
                runGlThenSync(MainActivity::nativePadFocusUnit);
                return true;
            case KeyEvent.KEYCODE_BUTTON_R1:
                runGlThenSync(MainActivity::nativePadNextEnemy);
                return true;
            case KeyEvent.KEYCODE_BUTTON_L2:
                l2Held = true;
                pushAnalog();
                return true;
            case KeyEvent.KEYCODE_BUTTON_R2:
                r2Held = true;
                pushAnalog();
                return true;
            case KeyEvent.KEYCODE_BUTTON_START:
                runGlThenSync(() -> {
                    int p = nativeGetPhase();
                    if (p == 1) nativeEndTurn();
                    else nativePadConfirm();
                });
                return true;
            case KeyEvent.KEYCODE_BUTTON_SELECT: {
                long now = SystemClock.uptimeMillis();
                if (nativeGetPhase() == 2 || (now - lastSelectMs) < 1800L) {
                    lastSelectMs = 0L;
                    localNotice = null;
                    runGlThenSync(MainActivity::nativeReset);
                } else {
                    lastSelectMs = now;
                    localNotice = "Press Select again to restart Act I";
                    localNoticeUntilMs = now + 1800L;
                    syncUi();
                }
                return true;
            }
            default:
                return super.onKeyDown(keyCode, event);
        }
    }

    @Override
    public boolean onKeyUp(int keyCode, KeyEvent event) {
        switch (keyCode) {
            case KeyEvent.KEYCODE_DPAD_UP:
            case KeyEvent.KEYCODE_DPAD_DOWN:
            case KeyEvent.KEYCODE_DPAD_LEFT:
            case KeyEvent.KEYCODE_DPAD_RIGHT:
                setPadDir(0, 0);
                return true;
            case KeyEvent.KEYCODE_BUTTON_L2:
                l2Held = false;
                pushAnalog();
                return true;
            case KeyEvent.KEYCODE_BUTTON_R2:
                r2Held = false;
                pushAnalog();
                return true;
            default:
                return super.onKeyUp(keyCode, event);
        }
    }

    private static float dz(float v, float thresh) {
        if (Math.abs(v) < thresh) return 0.0f;
        return v;
    }

    @Override
    public boolean onGenericMotionEvent(MotionEvent ev) {
        int src = ev.getSource();
        if ((src & InputDevice.SOURCE_JOYSTICK) != InputDevice.SOURCE_JOYSTICK &&
            (src & InputDevice.SOURCE_DPAD) != InputDevice.SOURCE_DPAD &&
            (src & InputDevice.SOURCE_GAMEPAD) != InputDevice.SOURCE_GAMEPAD) {
            return super.onGenericMotionEvent(ev);
        }
        if (ev.getAction() == MotionEvent.ACTION_MOVE) {
            float hatX = ev.getAxisValue(MotionEvent.AXIS_HAT_X);
            float hatY = ev.getAxisValue(MotionEvent.AXIS_HAT_Y);
            float lx = ev.getAxisValue(MotionEvent.AXIS_X);
            float ly = ev.getAxisValue(MotionEvent.AXIS_Y);

            int dx = 0, dy = 0;
            if (Math.abs(hatX) > 0.5f || Math.abs(hatY) > 0.5f) {
                dx = hatX > 0.5f ? 1 : (hatX < -0.5f ? -1 : 0);
                dy = hatY > 0.5f ? -1 : (hatY < -0.5f ? 1 : 0);
            } else if (Math.abs(lx) > 0.42f || Math.abs(ly) > 0.42f) {
                if (Math.abs(lx) >= Math.abs(ly)) dx = lx > 0f ? 1 : -1;
                else dy = ly > 0f ? -1 : 1;
            }
            setPadDir(dx, dy);

            float rx = ev.getAxisValue(MotionEvent.AXIS_Z);
            float ry = ev.getAxisValue(MotionEvent.AXIS_RZ);
            if (Math.abs(rx) < 0.01f && Math.abs(ry) < 0.01f) {
                rx = ev.getAxisValue(MotionEvent.AXIS_RX);
                ry = ev.getAxisValue(MotionEvent.AXIS_RY);
            }
            stickRx = dz(rx, 0.16f);
            stickRy = dz(ry, 0.16f);

            float lt = Math.max(ev.getAxisValue(MotionEvent.AXIS_LTRIGGER), ev.getAxisValue(MotionEvent.AXIS_BRAKE));
            float rt = Math.max(ev.getAxisValue(MotionEvent.AXIS_RTRIGGER), ev.getAxisValue(MotionEvent.AXIS_GAS));
            trigLt = lt > 0.08f ? lt : 0.0f;
            trigRt = rt > 0.08f ? rt : 0.0f;
            pushAnalog();
            return true;
        }
        return super.onGenericMotionEvent(ev);
    }

    @Override
    public boolean onTouchEvent(MotionEvent ev) {
        int action = ev.getActionMasked();
        int count = ev.getPointerCount();
        if (action == MotionEvent.ACTION_DOWN) {
            startX = lastX = ev.getX(0);
            startY = lastY = ev.getY(0);
            moved = false;
            twoFinger = false;
            return true;
        }
        if (action == MotionEvent.ACTION_POINTER_DOWN && count >= 2) {
            twoFinger = true; moved = true;
            lastSpan = (float) Math.hypot(ev.getX(1) - ev.getX(0), ev.getY(1) - ev.getY(0));
            lastMidX = 0.5f * (ev.getX(0) + ev.getX(1));
            lastMidY = 0.5f * (ev.getY(0) + ev.getY(1));
            return true;
        }
        if (action == MotionEvent.ACTION_MOVE) {
            if (twoFinger && count >= 2) {
                float span = (float) Math.hypot(ev.getX(1) - ev.getX(0), ev.getY(1) - ev.getY(0));
                float midX = 0.5f * (ev.getX(0) + ev.getX(1));
                float midY = 0.5f * (ev.getY(0) + ev.getY(1));
                if (lastSpan > 10f && span > 10f) {
                    final float zf = lastSpan / span;
                    glView.queueEvent(() -> nativeZoom(zf));
                }
                final float pr = -(midX - lastMidX) * 0.025f;
                final float pf =  (midY - lastMidY) * 0.025f;
                glView.queueEvent(() -> nativePan(pr, pf));
                lastSpan = span; lastMidX = midX; lastMidY = midY;
            } else if (!twoFinger && count == 1) {
                float x = ev.getX(0), y = ev.getY(0);
                float dx = x - lastX, dy = y - lastY;
                if (Math.hypot(x - startX, y - startY) > 16f) moved = true;
                if (moved) {
                    final float dyaw = -dx * 0.006f;
                    final float dpitch = dy * 0.005f;
                    glView.queueEvent(() -> nativeOrbit(dyaw, dpitch));
                }
                lastX = x; lastY = y;
            }
            return true;
        }
        if (action == MotionEvent.ACTION_UP) {
            if (!moved && !twoFinger) {
                final float nx = (2.0f * ev.getX(0)) / (float) viewW - 1.0f;
                final float ny = 1.0f - (2.0f * ev.getY(0)) / (float) viewH;
                runGlThenSync(() -> nativeTap(nx, ny));
            }
            twoFinger = false;
            return true;
        }
        if (action == MotionEvent.ACTION_POINTER_UP && count <= 2) twoFinger = false;
        return super.onTouchEvent(ev);
    }

    @SuppressWarnings("deprecation")
    private void requestMaxRefreshRate() {
        Display d = (android.os.Build.VERSION.SDK_INT >= 30)
                ? getDisplay()
                : getWindowManager().getDefaultDisplay();
        if (d == null) return;
        Display.Mode cur = d.getMode();
        Display.Mode best = cur;
        for (Display.Mode m : d.getSupportedModes()) {
            if (m.getPhysicalWidth() == cur.getPhysicalWidth()
                    && m.getPhysicalHeight() == cur.getPhysicalHeight()
                    && m.getRefreshRate() > best.getRefreshRate()) {
                best = m;
            }
        }
        targetRefreshHz = best.getRefreshRate();
        WindowManager.LayoutParams lp = getWindow().getAttributes();
        if (lp.preferredDisplayModeId != best.getModeId()) {
            lp.preferredDisplayModeId = best.getModeId();
            lp.preferredRefreshRate = best.getRefreshRate();
            getWindow().setAttributes(lp);
        }
    }

    private void applySurfaceFrameRate() {
        if (glView == null || glView.getHolder() == null) return;
        Surface s = glView.getHolder().getSurface();
        if (s == null || !s.isValid()) return;
        if (android.os.Build.VERSION.SDK_INT >= 31) {
            s.setFrameRate(targetRefreshHz,
                    Surface.FRAME_RATE_COMPATIBILITY_FIXED_SOURCE,
                    Surface.CHANGE_FRAME_RATE_ALWAYS);
        } else if (android.os.Build.VERSION.SDK_INT >= 30) {
            s.setFrameRate(targetRefreshHz, Surface.FRAME_RATE_COMPATIBILITY_FIXED_SOURCE);
        }
    }

    @Override protected void onResume() {
        super.onResume();
        hideSystemUI();
        requestMaxRefreshRate();
        glView.onResume();
        glView.requestFocus();
        applySurfaceFrameRate();
        uiHandler.post(uiTick);
    }

    @Override protected void onPause() {
        uiHandler.removeCallbacks(uiTick);
        uiHandler.removeCallbacks(padRepeat);
        heldDx = heldDy = 0;
        stickRx = stickRy = trigLt = trigRt = 0.0f;
        l2Held = r2Held = false;
        pushAnalog();
        glView.onPause();
        super.onPause();
    }
}
