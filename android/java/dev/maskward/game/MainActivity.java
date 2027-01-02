package dev.maskward.game;

import android.app.Activity;
import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.DashPathEffect;
import android.graphics.Insets;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.StateListDrawable;
import java.io.File;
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
import android.widget.ScrollView;
import android.widget.TextView;

import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public class MainActivity extends Activity {
    static {
        System.loadLibrary("maskward");
    }

    private static final int BG_HUD        = Color.argb(210, 10, 17, 28);
    private static final int BG_DOCK       = Color.argb(218, 8, 14, 24);
    private static final int BG_CHIP_TOP   = Color.argb(226, 20, 32, 48);
    private static final int BG_CHIP_BOT   = Color.argb(238, 12, 20, 32);
    private static final int BG_CHIP_PRS   = Color.argb(248, 36, 72, 98);
    private static final int STROKE_SLATE  = Color.argb(135, 118, 150, 178);
    private static final int STROKE_CYAN   = Color.argb(220, 92, 214, 242);
    private static final int STROKE_AMBER  = Color.argb(225, 244, 184, 72);
    private static final int STROKE_EMER   = Color.argb(220, 82, 224, 162);
    private static final int STROKE_BLUE   = Color.argb(220, 96, 174, 255);
    private static final int STROKE_CRIM   = Color.argb(200, 226, 94, 92);
    private static final int STROKE_MUTED  = Color.argb(80, 96, 114, 132);
    private static final int BG_PRELUDE    = Color.argb(214, 6, 10, 18);
    private static final int BG_TITLE      = Color.argb(192, 6, 10, 18);
    private static final int BG_CARD       = Color.argb(240, 8, 14, 23);
    private static final int BG_CHOICE     = Color.argb(230, 20, 32, 46);
    private static final int BG_CHOICE_SEL = Color.argb(248, 24, 92, 122);
    private static final int BG_ACTION     = Color.argb(238, 20, 112, 134);
    private static final int BG_VEIL       = Color.argb(242, 176, 126, 28);
    private static final int BG_WARN       = Color.argb(226, 132, 44, 48);
    private static final int BG_DISABLED   = Color.argb(148, 24, 32, 44);
    private static final int BG_SCRIM      = Color.argb(168, 4, 8, 14);
    private static final int FG_IVORY      = Color.rgb(244, 239, 230);
    private static final int FG_PROSE      = Color.rgb(232, 227, 218);
    private static final int FG_MUTED      = Color.rgb(176, 194, 208);

    private static final int PHASE_STORY   = 0;
    private static final int PHASE_COMBAT  = 1;
    private static final int PHASE_ENDED   = 2;
    private static final int PHASE_EXPLORE = 3;
    private static final int PHASE_CINE    = 4;

    private static native void nativeInit();
    private static native void nativeResize(int width, int height);
    private static native void nativeDraw();
    private static native int  nativeFillLabels(float[] x, float[] y, float[] hp, int[] kind, int[] act, int[] cov, int[] st, String[] text);
    private static native int  nativeFillPopups(float[] x, float[] y, float[] alpha, int[] col, String[] text);
    private static native int  nativeFillBeams(float[] x0, float[] y0, float[] x1, float[] y1, float[] mx, float[] my, float[] alpha, float[] w, int[] muz, int[] col);
    private static native int  nativeFillMinimap(float[] x, float[] y, int[] col, int[] kind);
    private static native int  nativeFillCones(int[] counts, float[] x, float[] y, float[] alpha, float[] alert, int[] col);
    private static native int  nativeFillRings(int[] counts, float[] x, float[] y, float[] cx, float[] cy, float[] alpha, int[] kind, float[] alert, String[] labels);
    private static native int  nativeFillCursor(float[] quad, float[] center, float[] pathX, float[] pathY, int[] meta, String[] label, int[] edges, float[] sightPts, int[] sightMeta);
    private static native int  nativeGetOverlayHint();
    private static native int  nativeDrainSounds(int[] outIds);
    private static native void nativeSetAnalog(float rx, float ry, float lt, float rt);
    private static native void nativeSetExploreMove(float lx, float ly);
    private static native void nativeOrbit(float dYaw, float dPitch);
    private static native void nativeZoom(float factor);
    private static native void nativePan(float dRight, float dForward);
    private static native void nativeTap(float nx, float ny);
    private static native void nativeInteract();
    private static native void nativeCloseInfo();
    private static native void nativeAdvanceStory();
    private static native void nativeSkipPrelude();
    private static native void nativeSkipCine();
    private static native void nativeToggleHelp();
    private static native void nativeShowDossier();
    private static native int  nativeGetShowHelp();
    private static native void nativePadMove(int dx, int dy);
    private static native void nativePadConfirm();
    private static native void nativePadCancel();
    private static native void nativePadFocusUnit();
    private static native void nativePadNextEnemy();
    private static native void nativePadPrevEnemy();
    private static native void nativeCycleSquad();
    private static native void nativeActivateSpecial();
    private static native void nativeChoose(int idx);
    private static native void nativeShift();
    private static native void nativeSetAtkMode(int mode);
    private static native void nativeCycleAtkMode();
    private static native void nativeAmbush();
    private static native void nativeBrace();
    private static native void nativeMed();
    private static native void nativeEmp();
    private static native void nativeSetSavePath(String path);
    private static native int  nativeSaveGame();
    private static native int  nativeLoadGame();
    private static native int  nativeHasSave();
    private static native void nativeEndTurn();
    private static native void nativeReset();
    private static native void nativePauseOpen();
    private static native int  nativePauseStep(int up, int down, int confirm, int cancel, int start);
    private static native int  nativePauseAction();
    private static native int  nativePauseCursor();
    private static native int  nativePauseConfirmIndex();
    private static native float nativePauseConfirmFraction();
    private static native void nativePauseTap(int idx);
    private static native void nativePauseDisarm();
    private static native void nativeRecenter();
    private static native int  nativeGetPhase();
    private static native int  nativeGetDlgCursor();
    private static native int  nativeGetCombatState();
    private static native int  nativeGetSpeakerAccent();
    private static native String   nativeGetHud();
    private static native String   nativeGetLog();
    private static native String[] nativeGetStoryPack();
    private static native String[] nativeGetExplorePack();
    private static native String[] nativeGetCinePack();
    private static native String   nativeGetSummaryText();

    /* Lightweight 2D Canvas overlay projecting laser beams, names, HP bars, cover/stance pills, popups & minimap */
    private static final class LabelView extends View {
        private static final int MAX_L = 24;
        private static final int MAX_P = 16;
        private static final int MAX_B = 32;
        private static final int MAX_M = 128;
        /* 6x4 = 24-district Greater Verkh Harbor minimap palette (matches world_gen.c) */
        private static final int[] MM_ZONE_COLORS = {
            /* Row 0 (Act I) */
            0x9934606A, 0x992C5868, 0x993A5E70, 0x9958483E, 0x993C5C78, 0x992C5064,
            /* Row 1 (Act II) */
            0x99344E58, 0x996B5836, 0x993E6E64, 0x995E4A3E, 0x99305860, 0x9948505C,
            /* Row 2 (Act III) */
            0x99743E28, 0x997E3824, 0x992E5674, 0x99685840, 0x99544444, 0x9938566C,
            /* Row 3 (Act IV) */
            0x995C3838, 0x992E5C7C, 0x99284C78, 0x992C605C, 0x994A6074, 0x992E6E5E
        };
        private final float[] xs = new float[MAX_L];
        private final float[] ys = new float[MAX_L];
        private final float[] hps = new float[MAX_L];
        private final int[] kinds = new int[MAX_L];
        private final int[] acts = new int[MAX_L];
        private final int[] covs = new int[MAX_L];
        private final int[] sts = new int[MAX_L];
        private final String[] texts = new String[MAX_L];
        private final float[] pxs = new float[MAX_P];
        private final float[] pys = new float[MAX_P];
        private final float[] pas = new float[MAX_P];
        private final int[] pcols = new int[MAX_P];
        private final String[] ptexts = new String[MAX_P];
        private final float[] bx0a = new float[MAX_B];
        private final float[] by0a = new float[MAX_B];
        private final float[] bx1a = new float[MAX_B];
        private final float[] by1a = new float[MAX_B];
        private final float[] bmx = new float[MAX_B];
        private final float[] bmy = new float[MAX_B];
        private final float[] balpha = new float[MAX_B];
        private final float[] bwidth = new float[MAX_B];
        private final int[] bmuz = new int[MAX_B];
        private final int[] bcol = new int[MAX_B];
        private final float[] mxs = new float[MAX_M];
        private final float[] mys = new float[MAX_M];
        private final int[] mcols = new int[MAX_M];
        private final int[] mkinds = new int[MAX_M];
        private static final int MAX_C = 12, C_PTS = 17;
        private static final int MAX_R = 12, R_SEG = 20;
        private final int[] cCounts = new int[MAX_C];
        private final float[] cXs = new float[MAX_C * C_PTS];
        private final float[] cYs = new float[MAX_C * C_PTS];
        private final float[] cAlphas = new float[MAX_C];
        private final float[] cAlerts = new float[MAX_C];
        private final int[] cCols = new int[MAX_C];
        private final int[] rCounts = new int[MAX_R];
        private final float[] rXs = new float[MAX_R * R_SEG];
        private final float[] rYs = new float[MAX_R * R_SEG];
        private final float[] rCxs = new float[MAX_R];
        private final float[] rCys = new float[MAX_R];
        private final float[] rAlphas = new float[MAX_R];
        private final int[] rKinds = new int[MAX_R];
        private final float[] rAlerts = new float[MAX_R];
        private final String[] rLabels = new String[MAX_R];
        private final float[] curQuad = new float[8];
        private final float[] curCenter = new float[2];
        private final float[] curPathX = new float[32];
        private final float[] curPathY = new float[32];
        private final int[] curMeta = new int[6];
        private final int[] curEdges = new int[4];
        private final float[] curSightPts = new float[12 * 4];
        private final int[] curSightMeta = new int[12];
        private final String[] curLabel = new String[1];

        private static String dirName(int dir) {
            switch (dir) {
                case 1: return "E";
                case 2: return "W";
                case 3: return "N";
                case 4: return "S";
                default: return "";
            }
        }

        private static String coverDirs(int mask) {
            String out = "";
            if ((mask & 4) != 0) out += "N";
            if ((mask & 1) != 0) out += (out.isEmpty() ? "" : "+") + "E";
            if ((mask & 8) != 0) out += (out.isEmpty() ? "" : "+") + "S";
            if ((mask & 2) != 0) out += (out.isEmpty() ? "" : "+") + "W";
            return out;
        }

        private final Path geoPath = new Path();
        private final Paint coneFillPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint coneEdgePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint ringDashPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint curEdgePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint curPathPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint sightPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint iconPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint cineBarPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint strapTitlePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint strapSubPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint bgPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint borderPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint txtPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint badgePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint popPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint beamPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint flashPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint barBgPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint barFgPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint mmPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final RectF pill = new RectF();
        private final RectF bpill = new RectF();
        private final RectF mmRect = new RectF();
        private final float[] xs4 = new float[4];
        private final float[] ys4 = new float[4];
        private final Runnable redrawTask = this::invalidate;
        private boolean active = true;
        private boolean showMinimap = false;
        private int rightPad = 20, topPad = 76;
        private float cineLetterbox = 0f;
        private boolean cineActive = false;
        private String cineTitle = "", cineSub = "";
        private int cineCol = 0xFF5EE8C2;

        LabelView(Context ctx) {
            super(ctx);
            float sp = TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_SP, 9.0f,
                    ctx.getResources().getDisplayMetrics());
            float bsp = TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_SP, 7.5f,
                    ctx.getResources().getDisplayMetrics());
            float psp = TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_SP, 12.2f,
                    ctx.getResources().getDisplayMetrics());
            float tsp = TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_SP, 18.0f,
                    ctx.getResources().getDisplayMetrics());
            float ssp = TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_SP, 11.5f,
                    ctx.getResources().getDisplayMetrics());
            txtPaint.setTextSize(sp);
            txtPaint.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD));
            txtPaint.setTextAlign(Paint.Align.CENTER);
            badgePaint.setTextSize(bsp);
            badgePaint.setTypeface(Typeface.create(Typeface.MONOSPACE, Typeface.BOLD));
            badgePaint.setTextAlign(Paint.Align.CENTER);
            popPaint.setTextSize(psp);
            popPaint.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD));
            popPaint.setTextAlign(Paint.Align.CENTER);
            popPaint.setShadowLayer(6f, 0f, 2f, Color.argb(230, 0, 0, 0));
            strapTitlePaint.setTextSize(tsp);
            strapTitlePaint.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD));
            strapTitlePaint.setColor(Color.rgb(246, 242, 234));
            strapSubPaint.setTextSize(ssp);
            strapSubPaint.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.NORMAL));
            strapSubPaint.setColor(Color.rgb(194, 210, 224));
            coneFillPaint.setStyle(Paint.Style.FILL);
            coneEdgePaint.setStyle(Paint.Style.STROKE);
            coneEdgePaint.setStrokeWidth(2.6f);
            ringDashPaint.setStyle(Paint.Style.STROKE);
            ringDashPaint.setStrokeWidth(3.0f);
            ringDashPaint.setPathEffect(new DashPathEffect(new float[]{ 14f, 10f }, 0f));
            curEdgePaint.setStyle(Paint.Style.STROKE);
            curEdgePaint.setStrokeJoin(Paint.Join.ROUND);
            sightPaint.setStyle(Paint.Style.STROKE);
            sightPaint.setStrokeCap(Paint.Cap.ROUND);
            sightPaint.setPathEffect(new DashPathEffect(new float[]{ 12f, 8f }, 0f));
            curEdgePaint.setStrokeCap(Paint.Cap.ROUND);
            curPathPaint.setStyle(Paint.Style.STROKE);
            curPathPaint.setStrokeWidth(4.5f);
            curPathPaint.setStrokeJoin(Paint.Join.ROUND);
            curPathPaint.setStrokeCap(Paint.Cap.ROUND);
            curPathPaint.setPathEffect(new DashPathEffect(new float[]{ 16f, 10f }, 0f));
            iconPaint.setStyle(Paint.Style.STROKE);
            iconPaint.setStrokeWidth(2.8f);
            iconPaint.setStrokeJoin(Paint.Join.ROUND);
            iconPaint.setStrokeCap(Paint.Cap.ROUND);
            cineBarPaint.setStyle(Paint.Style.FILL);
            cineBarPaint.setColor(Color.argb(248, 4, 7, 12));
            beamPaint.setStyle(Paint.Style.STROKE);
            beamPaint.setStrokeCap(Paint.Cap.ROUND);
            flashPaint.setStyle(Paint.Style.FILL);
            borderPaint.setStyle(Paint.Style.STROKE);
            borderPaint.setStrokeWidth(2.2f);
            barBgPaint.setColor(Color.argb(200, 14, 18, 24));
        }

        void setActive(boolean on) {
            active = on;
            removeCallbacks(redrawTask);
            if (on) postInvalidateOnAnimation();
        }

        void nudge() {
            if (!active) return;
            removeCallbacks(redrawTask);
            postInvalidateOnAnimation();
        }

        void setMinimapState(boolean show, int padRight, int padTop) {
            showMinimap = show;
            rightPad = padRight;
            topPad = padTop;
        }

        void setCineState(boolean isCine, float letterbox, String title, String sub, int argb) {
            cineActive = isCine;
            cineLetterbox = Math.max(0f, Math.min(1f, letterbox));
            cineTitle = title != null ? title : "";
            cineSub = sub != null ? sub : "";
            cineCol = argb;
        }

        private static int accentForKind(int kind) {
            switch (kind) {
                case 0:  return Color.rgb(92, 232, 174);  /* ORAN */
                case 1:  return Color.rgb(242, 108, 120); /* TAREK */
                case 2:  return Color.rgb(242, 186, 72);  /* KESS / BRAM */
                case 3:  return Color.rgb(122, 190, 242); /* GUARD */
                case 4:  return Color.rgb(72, 238, 152);  /* SKIFF / SHARD */
                case 6:  return Color.rgb(176, 232, 252); /* MAREN */
                case 7:  return Color.rgb(122, 230, 245); /* NILA */
                case 8:  return Color.rgb(220, 184, 242); /* NPC */
                case 9:  return Color.rgb(255, 126, 78);  /* BOSS DREN / HALEN */
                case 10: return Color.rgb(112, 224, 255); /* INTERACT */
                case 11: return Color.rgb(116, 232, 168); /* SOREN */
                default: return Color.rgb(242, 108, 120);
            }
        }

        @Override
        protected void onDraw(Canvas c) {
            int w = getWidth(), h = getHeight();
            if (w <= 1 || h <= 1) return;
            int ovHint = nativeGetOverlayHint();
            int ovPh = (ovHint >> 4) & 7;

            /* 0a. Guard LoS-clipped vision cones (shown only when close by or in opening cine) */
            int cn = (ovPh == PHASE_EXPLORE || ovPh == PHASE_CINE)
                    ? nativeFillCones(cCounts, cXs, cYs, cAlphas, cAlerts, cCols) : 0;
            for (int i = 0; i < cn; ++i) {
                int pc = cCounts[i];
                if (pc < 3) continue;
                int base = i * C_PTS;
                float al = Math.max(0f, Math.min(1f, cAlphas[i]));
                int rgb = cCols[i] & 0x00FFFFFF;
                float alert = cAlerts[i];
                geoPath.reset();
                geoPath.moveTo(cXs[base] * (float) w, cYs[base] * (float) h);
                for (int p = 1; p < pc; ++p) {
                    geoPath.lineTo(cXs[base + p] * (float) w, cYs[base + p] * (float) h);
                }
                geoPath.close();
                coneFillPaint.setColor(rgb | ((int) (al * (alert > 0.05f ? 84f : 50f)) << 24));
                c.drawPath(geoPath, coneFillPaint);
                coneEdgePaint.setColor(rgb | ((int) (al * (alert > 0.05f ? 215f : 148f)) << 24));
                c.drawPath(geoPath, coneEdgePaint);
            }

            /* 0b. Visible floor trigger rings (gold dashed = [A] neutral, crimson = hostile) */
            int rn = (ovPh == PHASE_EXPLORE || ovPh == PHASE_COMBAT || ovPh == PHASE_CINE)
                    ? nativeFillRings(rCounts, rXs, rYs, rCxs, rCys, rAlphas, rKinds, rAlerts, rLabels) : 0;
            for (int i = 0; i < rn; ++i) {
                int pc = rCounts[i];
                if (pc < 4) continue;
                int base = i * R_SEG;
                float al = Math.max(0f, Math.min(1f, rAlphas[i]));
                int rgb = (rKinds[i] == 0) ? 0x00F0C858 : ((rKinds[i] == 1) ? 0x00FF5656 : 0x0048D8FF);
                float alert = rAlerts[i];
                geoPath.reset();
                geoPath.moveTo(rXs[base] * (float) w, rYs[base] * (float) h);
                for (int p = 1; p < pc; ++p) {
                    geoPath.lineTo(rXs[base + p] * (float) w, rYs[base + p] * (float) h);
                }
                geoPath.close();
                ringDashPaint.setColor(rgb | ((int) (al * (alert > 0.05f ? 235f : 168f)) << 24));
                c.drawPath(geoPath, ringDashPaint);
                if (alert > 0.02f) {
                    float rcx = rCxs[i] * (float) w, rcy = rCys[i] * (float) h;
                    float rad = 34f;
                    pill.set(rcx - rad, rcy - rad, rcx + rad, rcy + rad);
                    coneEdgePaint.setColor(0x00FF5252 | ((int) (al * 240f) << 24));
                    coneEdgePaint.setStrokeWidth(6f);
                    c.drawArc(pill, -90f, 360f * Math.min(1f, alert), false, coneEdgePaint);
                    coneEdgePaint.setStrokeWidth(2.6f);
                }
                String rl = rLabels[i];
                if (rl != null && !rl.isEmpty()) {
                    float rcx = rCxs[i] * (float) w, rcy = rCys[i] * (float) h;
                    if (rKinds[i] == 2) {
                        /* Keep the round label below the zone, clear of badges and the help banner. */
                        float bottom = rYs[base] * (float) h;
                        for (int p = 1; p < pc; ++p) bottom = Math.max(bottom, rYs[base + p] * (float) h);
                        rcy = bottom + 24f;
                    }
                    Paint.FontMetrics rfm = badgePaint.getFontMetrics();
                    float rh = (rfm.descent - rfm.ascent) + 12f;
                    float rw = badgePaint.measureText(rl) + 20f;
                    bpill.set(rcx - rw * 0.5f, rcy - rh * 0.5f, rcx + rw * 0.5f, rcy + rh * 0.5f);
                    bgPaint.setColor(Color.argb((int) (al * 208f), 10, 14, 22));
                    c.drawRoundRect(bpill, 6f, 6f, bgPaint);
                    badgePaint.setColor(rgb | ((int) (al * 245f) << 24));
                    c.drawText(rl, rcx, bpill.top + 6f - rfm.ascent, badgePaint);
                }
            }

            /* 0c. Combat selected square highlight (4 glowing sides, directional cover shields, LoS lines & action icon) */
            if (ovPh == PHASE_COMBAT &&
                nativeFillCursor(curQuad, curCenter, curPathX, curPathY, curMeta, curLabel,
                                 curEdges, curSightPts, curSightMeta) != 0) {
                int actKind = curMeta[0];
                int covTier = curMeta[1];
                int rgb = curMeta[3] & 0x00FFFFFF;
                int pathN = curMeta[4];
                int sightN = Math.min(curMeta[5], 12);
                float pulse = 0.85f + 0.15f * (float) Math.sin(SystemClock.uptimeMillis() * 0.008);

                /* Projected LoS sightlines (from hovered tile to enemies, or active unit to target) */
                for (int s = 0; s < sightN; ++s) {
                    int sm = curSightMeta[s];
                    boolean isClear = (sm & 1) != 0;
                    boolean isFlank = (sm & 2) != 0;
                    int tcov = (sm >> 2) & 3;
                    int coverDir = (sm >> 5) & 7;
                    int leanDir = (sm >> 8) & 3;
                    boolean isPrimary = (sm & 16) != 0;
                    float sx0 = curSightPts[s * 4] * (float) w;
                    float sy0 = curSightPts[s * 4 + 1] * (float) h;
                    float sx1 = curSightPts[s * 4 + 2] * (float) w;
                    float sy1 = curSightPts[s * 4 + 3] * (float) h;
                    int sRgb = isClear ? (isFlank ? 0x00FFD858 : (tcov == 2 ? 0x0078C8FF : 0x0048F098))
                                       : 0x00FF5E56;
                    int sAlpha = (int) ((isPrimary ? 235f : (isClear ? 168f : 120f)) * pulse);
                    sightPaint.setStrokeWidth(isPrimary ? 5.2f : 3.2f);
                    sightPaint.setColor(sRgb | (sAlpha << 24));
                    geoPath.reset();
                    geoPath.moveTo(sx0, sy0);
                    geoPath.lineTo(sx1, sy1);
                    c.drawPath(geoPath, sightPaint);
                    if (isClear) {
                        iconPaint.setStyle(Paint.Style.STROKE);
                        iconPaint.setStrokeWidth(isPrimary ? 3.2f : 2.2f);
                        iconPaint.setColor(sRgb | (sAlpha << 24));
                        c.drawCircle(sx1, sy1, isPrimary ? 13f : 8f, iconPaint);
                        if (isPrimary) {
                            String tag = "";
                            if (leanDir == 1) tag = "LEAN R";
                            else if (leanDir == 2) tag = "LEAN L";
                            if (isFlank) {
                                tag += (tag.isEmpty() ? "" : " · ") + "FLANK";
                            } else if (tcov > 0) {
                                tag += (tag.isEmpty() ? "" : " · ") + (tcov == 2 ? "FULL " : "LOW ") + dirName(coverDir);
                            }
                            if (!tag.isEmpty()) {
                                float tx = (sx0 + sx1) * 0.5f, ty = (sy0 + sy1) * 0.5f - 18f;
                                Paint.FontMetrics tfm = badgePaint.getFontMetrics();
                                float th = (tfm.descent - tfm.ascent) + 10f;
                                float tw = badgePaint.measureText(tag) + 14f;
                                bpill.set(tx - tw * 0.5f, ty - th * 0.5f, tx + tw * 0.5f, ty + th * 0.5f);
                                bgPaint.setColor(Color.argb(220, 8, 13, 22));
                                c.drawRoundRect(bpill, 5f, 5f, bgPaint);
                                badgePaint.setColor(sRgb | (245 << 24));
                                c.drawText(tag, tx, bpill.top + 3f - tfm.ascent, badgePaint);
                            }
                        }
                    } else {
                        float xr = isPrimary ? 11f : 7.5f;
                        iconPaint.setStyle(Paint.Style.STROKE);
                        iconPaint.setStrokeWidth(isPrimary ? 3.6f : 2.4f);
                        iconPaint.setColor(0x00FF5E56 | (Math.min(245, sAlpha + 45) << 24));
                        c.drawLine(sx1 - xr, sy1 - xr, sx1 + xr, sy1 + xr, iconPaint);
                        c.drawLine(sx1 + xr, sy1 - xr, sx1 - xr, sy1 + xr, iconPaint);
                    }
                }
                iconPaint.setStrokeWidth(3.0f);

                /* Move polyline from active unit to target tile center */
                if (pathN >= 2) {
                    geoPath.reset();
                    geoPath.moveTo(curPathX[0] * (float) w, curPathY[0] * (float) h);
                    for (int p = 1; p < pathN; ++p) {
                        geoPath.lineTo(curPathX[p] * (float) w, curPathY[p] * (float) h);
                    }
                    curPathPaint.setColor(rgb | ((int) (195f * pulse) << 24));
                    c.drawPath(geoPath, curPathPaint);
                    flashPaint.setColor(rgb | (220 << 24));
                    c.drawCircle(curPathX[0] * (float) w, curPathY[0] * (float) h, 5.5f, flashPaint);
                }

                /* Translucent tile fill + glowing 4-side outline */
                float qx0 = curQuad[0] * (float) w, qy0 = curQuad[1] * (float) h;
                float qx1 = curQuad[2] * (float) w, qy1 = curQuad[3] * (float) h;
                float qx2 = curQuad[4] * (float) w, qy2 = curQuad[5] * (float) h;
                float qx3 = curQuad[6] * (float) w, qy3 = curQuad[7] * (float) h;
                geoPath.reset();
                geoPath.moveTo(qx0, qy0);
                geoPath.lineTo(qx1, qy1);
                geoPath.lineTo(qx2, qy2);
                geoPath.lineTo(qx3, qy3);
                geoPath.close();
                coneFillPaint.setColor(rgb | ((int) (46f * pulse) << 24));
                c.drawPath(geoPath, coneFillPaint);

                /* Outer soft glow + crisp bright side highlight */
                curEdgePaint.setStrokeWidth(7.5f);
                curEdgePaint.setColor(rgb | ((int) (96f * pulse) << 24));
                c.drawPath(geoPath, curEdgePaint);
                curEdgePaint.setStrokeWidth(3.2f);
                curEdgePaint.setColor(rgb | ((int) (245f * pulse) << 24));
                c.drawPath(geoPath, curEdgePaint);

                /* Bold corner L-brackets along each tile edge */
                curEdgePaint.setStrokeWidth(5.5f);
                curEdgePaint.setColor(0x00FFFFFF | ((int) (235f * pulse) << 24));
                xs4[0] = qx0; xs4[1] = qx1; xs4[2] = qx2; xs4[3] = qx3;
                ys4[0] = qy0; ys4[1] = qy1; ys4[2] = qy2; ys4[3] = qy3;
                for (int i = 0; i < 4; ++i) {
                    int prev = (i + 3) & 3;
                    int next = (i + 1) & 3;
                    c.drawLine(xs4[i], ys4[i], xs4[i] + (xs4[prev] - xs4[i]) * 0.24f, ys4[i] + (ys4[prev] - ys4[i]) * 0.24f, curEdgePaint);
                    c.drawLine(xs4[i], ys4[i], xs4[i] + (xs4[next] - xs4[i]) * 0.24f, ys4[i] + (ys4[next] - ys4[i]) * 0.24f, curEdgePaint);
                }

                /* Directional cover shield bars along every protected edge (-25% LOW / -45% FULL) */
                for (int i = 0; i < 4; ++i) {
                    int ec = curEdges[i];
                    if (ec <= 0) continue;
                    int next = (i + 1) & 3;
                    float ex0 = xs4[i], ey0 = ys4[i], ex1 = xs4[next], ey1 = ys4[next];
                    float mx = (ex0 + ex1) * 0.5f, my = (ey0 + ey1) * 0.5f;
                    int eRgb = (ec == 2) ? 0x0058E4FF : 0x00FFC848;
                    curEdgePaint.setStrokeWidth(ec == 2 ? 10f : 7.5f);
                    curEdgePaint.setColor(eRgb | ((int) (220f * pulse) << 24));
                    c.drawLine(ex0 + (ex1 - ex0) * 0.14f, ey0 + (ey1 - ey0) * 0.14f,
                               ex1 - (ex1 - ex0) * 0.14f, ey1 - (ey1 - ey0) * 0.14f, curEdgePaint);
                    float sr = ec == 2 ? 11f : 9.5f;
                    geoPath.reset();
                    geoPath.moveTo(mx, my - sr);
                    geoPath.lineTo(mx + sr * 0.85f, my - sr * 0.50f);
                    geoPath.lineTo(mx + sr * 0.65f, my + sr * 0.30f);
                    geoPath.lineTo(mx, my + sr);
                    geoPath.lineTo(mx - sr * 0.65f, my + sr * 0.30f);
                    geoPath.lineTo(mx - sr * 0.85f, my - sr * 0.50f);
                    geoPath.close();
                    flashPaint.setColor(Color.argb(230, 8, 14, 24));
                    c.drawPath(geoPath, flashPaint);
                    iconPaint.setStyle(ec == 2 ? Paint.Style.FILL : Paint.Style.STROKE);
                    iconPaint.setColor(eRgb | (245 << 24));
                    c.drawPath(geoPath, iconPaint);
                    iconPaint.setStyle(Paint.Style.STROKE);
                }

                /* Compact floating action pill with vector icon + AP/hit% caption */
                String cl = curLabel[0] != null ? curLabel[0] : "";
                float ccx = curCenter[0] * (float) w;
                float ccy = curCenter[1] * (float) h - 6f;
                Paint.FontMetrics cfm = badgePaint.getFontMetrics();
                float txtH = cfm.descent - cfm.ascent;
                float ph = txtH + 16f;
                float iconBox = ph - 8f;
                float tw = cl.isEmpty() ? 0f : badgePaint.measureText(cl);
                float pw = 10f + iconBox + (cl.isEmpty() ? 0f : (8f + tw)) + 12f;
                bpill.set(ccx - pw * 0.5f, ccy - ph * 0.5f, ccx + pw * 0.5f, ccy + ph * 0.5f);
                bgPaint.setColor(Color.argb(228, 8, 13, 22));
                c.drawRoundRect(bpill, 8f, 8f, bgPaint);
                borderPaint.setColor(rgb | (220 << 24));
                c.drawRoundRect(bpill, 8f, 8f, borderPaint);

                float ix = bpill.left + 10f + iconBox * 0.5f;
                float iy = bpill.centerY();
                float r = iconBox * 0.36f;
                iconPaint.setColor(rgb | (255 << 24));
                iconPaint.setStyle(Paint.Style.STROKE);
                if (actKind == 1) {
                    /* MOVE: forward chevron arrow */
                    geoPath.reset();
                    geoPath.moveTo(ix - r * 0.7f, iy - r * 0.75f);
                    geoPath.lineTo(ix + r * 0.35f, iy);
                    geoPath.lineTo(ix - r * 0.7f, iy + r * 0.75f);
                    c.drawPath(geoPath, iconPaint);
                    c.drawLine(ix - r * 0.05f, iy - r * 0.75f, ix + r * 0.85f, iy, iconPaint);
                    c.drawLine(ix + r * 0.85f, iy, ix - r * 0.05f, iy + r * 0.75f, iconPaint);
                } else if (actKind == 2 || actKind == 5) {
                    /* COVER / BRACE: tactical shield (+ vertical stripe for FULL cover, cross for BRACE) */
                    geoPath.reset();
                    geoPath.moveTo(ix, iy - r);
                    geoPath.lineTo(ix + r * 0.85f, iy - r * 0.55f);
                    geoPath.lineTo(ix + r * 0.65f, iy + r * 0.30f);
                    geoPath.lineTo(ix, iy + r);
                    geoPath.lineTo(ix - r * 0.65f, iy + r * 0.30f);
                    geoPath.lineTo(ix - r * 0.85f, iy - r * 0.55f);
                    geoPath.close();
                    if (actKind == 2 && covTier == 2) {
                        iconPaint.setStyle(Paint.Style.FILL);
                        c.drawPath(geoPath, iconPaint);
                        iconPaint.setStyle(Paint.Style.STROKE);
                    } else {
                        c.drawPath(geoPath, iconPaint);
                        if (actKind == 5) {
                            c.drawLine(ix, iy - r * 0.42f, ix, iy + r * 0.42f, iconPaint);
                            c.drawLine(ix - r * 0.42f, iy, ix + r * 0.42f, iy, iconPaint);
                        }
                    }
                } else if (actKind == 3) {
                    /* FIRE: crosshair reticle */
                    c.drawCircle(ix, iy, r * 0.72f, iconPaint);
                    c.drawLine(ix - r * 1.05f, iy, ix - r * 0.35f, iy, iconPaint);
                    c.drawLine(ix + r * 0.35f, iy, ix + r * 1.05f, iy, iconPaint);
                    c.drawLine(ix, iy - r * 1.05f, ix, iy - r * 0.35f, iconPaint);
                    c.drawLine(ix, iy + r * 0.35f, ix, iy + r * 1.05f, iconPaint);
                    flashPaint.setColor(rgb | (255 << 24));
                    c.drawCircle(ix, iy, r * 0.22f, flashPaint);
                } else if (actKind == 4) {
                    /* NO LOS / OUT OF RANGE: circle with diagonal slash */
                    c.drawCircle(ix, iy, r * 0.82f, iconPaint);
                    c.drawLine(ix - r * 0.58f, iy + r * 0.58f, ix + r * 0.58f, iy - r * 0.58f, iconPaint);
                } else {
                    /* BLOCKED / OVER AP: bold X */
                    c.drawLine(ix - r * 0.72f, iy - r * 0.72f, ix + r * 0.72f, iy + r * 0.72f, iconPaint);
                    c.drawLine(ix + r * 0.72f, iy - r * 0.72f, ix - r * 0.72f, iy + r * 0.72f, iconPaint);
                }
                if (!cl.isEmpty()) {
                    badgePaint.setColor(Color.rgb(244, 248, 252));
                    c.drawText(cl, bpill.left + 10f + iconBox + 8f + tw * 0.5f, bpill.top + 8f - cfm.ascent, badgePaint);
                }
            }

            /* 1. Glowing laser tracer streaks + muzzle flash starbursts (below labels) */
            int bn = (ovPh == PHASE_COMBAT || ovPh == PHASE_EXPLORE || ovPh == PHASE_CINE)
                    ? nativeFillBeams(bx0a, by0a, bx1a, by1a, bmx, bmy, balpha, bwidth, bmuz, bcol) : 0;
            for (int i = 0; i < bn; ++i) {
                float al = Math.max(0f, Math.min(1f, balpha[i]));
                int rgb = bcol[i] & 0x00FFFFFF;
                float sx0 = bx0a[i] * (float) w, sy0 = by0a[i] * (float) h;
                float sx1 = bx1a[i] * (float) w, sy1 = by1a[i] * (float) h;
                float bw = bwidth[i];

                /* Soft outer bloom */
                beamPaint.setStrokeWidth(bw * 3.1f);
                beamPaint.setColor(rgb | ((int) (al * 95f) << 24));
                c.drawLine(sx0, sy0, sx1, sy1, beamPaint);
                /* Saturated body */
                beamPaint.setStrokeWidth(bw * 1.45f);
                beamPaint.setColor(rgb | ((int) (al * 230f) << 24));
                c.drawLine(sx0, sy0, sx1, sy1, beamPaint);
                /* White-hot core */
                beamPaint.setStrokeWidth(Math.max(2.5f, bw * 0.55f));
                beamPaint.setColor(0x00FFFFFF | ((int) (al * 255f) << 24));
                c.drawLine(sx0, sy0, sx1, sy1, beamPaint);

                if (bmuz[i] != 0) {
                    float fx = bmx[i] * (float) w, fy = bmy[i] * (float) h;
                    float rad = bw * 3.2f * al;
                    flashPaint.setColor(rgb | ((int) (al * 120f) << 24));
                    c.drawCircle(fx, fy, rad, flashPaint);
                    flashPaint.setColor(0x00FFF8D0 | ((int) (al * 245f) << 24));
                    c.drawCircle(fx, fy, rad * 0.50f, flashPaint);
                    beamPaint.setStrokeWidth(Math.max(2f, bw * 0.45f));
                    beamPaint.setColor(0x00FFF8E0 | ((int) (al * 220f) << 24));
                    c.drawLine(fx - rad * 1.4f, fy, fx + rad * 1.4f, fy, beamPaint);
                    c.drawLine(fx, fy - rad * 1.2f, fx, fy + rad * 1.2f, beamPaint);
                }
            }

            /* 2. Unit nameplates, HP bars, cover & tactical status badges */
            int n = nativeFillLabels(xs, ys, hps, kinds, acts, covs, sts, texts);
            Paint.FontMetrics fm = txtPaint.getFontMetrics();
            Paint.FontMetrics bfm = badgePaint.getFontMetrics();
            float textH = fm.descent - fm.ascent;
            float bH = bfm.descent - bfm.ascent;
            for (int i = 0; i < n; ++i) {
                String t = texts[i];
                if (t == null || t.isEmpty()) continue;
                float px = xs[i] * (float) w;
                float py = ys[i] * (float) h;
                int acc = accentForKind(kinds[i]);
                boolean isAct = acts[i] != 0;
                float tw = txtPaint.measureText(t);
                float padX = 11f, padY = 5f;
                boolean hasHp = hps[i] >= 0f;
                float barH = hasHp ? 6f : 0f;
                float gap = hasHp ? 4f : 0f;
                float pw = Math.max(tw + padX * 2f, hasHp ? 68f : 0f);
                float ph = textH + padY * 2f + barH + gap;
                /* Clamp horizontally so edge pills like ESCAPE PAD remain fully readable */
                float cx = Math.max(pw * 0.5f + 10f, Math.min((float) w - pw * 0.5f - 10f, px));

                pill.set(cx - pw * 0.5f, py - ph, cx + pw * 0.5f, py);
                bgPaint.setColor(kinds[i] == 4 ? Color.argb(215, 16, 62, 48) : Color.argb(198, 10, 16, 26));
                c.drawRoundRect(pill, 8f, 8f, bgPaint);
                if (isAct || kinds[i] == 4 || kinds[i] == 0) {
                    borderPaint.setColor(acc);
                    c.drawRoundRect(pill, 8f, 8f, borderPaint);
                }
                txtPaint.setColor(kinds[i] == 4 ? Color.rgb(160, 255, 200) : Color.rgb(240, 246, 252));
                c.drawText(t, cx, pill.top + padY - fm.ascent, txtPaint);

                if (hasHp) {
                    float bx0 = pill.left + 8f;
                    float bx1 = pill.right - 8f;
                    float by0 = pill.bottom - padY - barH + 2f;
                    float by1 = by0 + barH;
                    c.drawRect(bx0, by0, bx1, by1, barBgPaint);
                    barFgPaint.setColor(acc);
                    c.drawRect(bx0, by0, bx0 + (bx1 - bx0) * Math.max(0f, Math.min(1f, hps[i])), by1, barFgPaint);

                    String badge = null;
                    int bCol = Color.rgb(120, 206, 248);
                    int bBg = Color.argb(220, 18, 48, 72);
                    int st = sts[i];
                    int covTier = covs[i] & 3;
                    String covSuffix = coverDirs((covs[i] >> 2) & 15);
                    if (!covSuffix.isEmpty()) covSuffix = " " + covSuffix;
                    if ((st & 4) != 0) {
                        badge = "PINNED"; bCol = Color.rgb(255, 186, 112); bBg = Color.argb(228, 92, 40, 16);
                    } else if ((st & 2) != 0) {
                        badge = null; /* The round-labeled zone ring already communicates overwatch. */
                    } else if ((st & 1) != 0) {
                        badge = covTier == 2 ? "BRACE+FULL" + covSuffix + " -80%" : (covTier == 1 ? "BRACE+LOW" + covSuffix + " -60%" : "BRACE -25%");
                        bCol = Color.rgb(138, 240, 255); bBg = Color.argb(228, 16, 62, 82);
                    } else if (covTier == 2) {
                        badge = "FULL" + covSuffix + " -45%"; bCol = Color.rgb(128, 224, 255); bBg = Color.argb(215, 16, 46, 68);
                    } else if (covTier == 1) {
                        badge = "LOW" + covSuffix + " -25%"; bCol = Color.rgb(164, 218, 244); bBg = Color.argb(210, 18, 40, 56);
                    }
                    if (badge != null) {
                        float bw = badgePaint.measureText(badge) + 14f;
                        float bh = bH + 5f;
                        bpill.set(cx - bw * 0.5f, pill.top - bh - 3f, cx + bw * 0.5f, pill.top - 3f);
                        bgPaint.setColor(bBg);
                        c.drawRoundRect(bpill, 5f, 5f, bgPaint);
                        badgePaint.setColor(bCol);
                        c.drawText(badge, cx, bpill.top + 2.5f - bfm.ascent, badgePaint);
                    }
                }
            }

            /* 3. Projected floating damage / crit / ambush / heal popups */
            int pn = nativeFillPopups(pxs, pys, pas, pcols, ptexts);
            for (int i = 0; i < pn; ++i) {
                String pt = ptexts[i];
                if (pt == null || pt.isEmpty()) continue;
                int a = Math.max(0, Math.min(255, (int) (pas[i] * 255f)));
                int col = (pcols[i] & 0x00FFFFFF) | (a << 24);
                popPaint.setColor(col);
                c.drawText(pt, pxs[i] * (float) w, pys[i] * (float) h, popPaint);
            }
            /* 4. Sleek 24-district (6x4) Greater Verkh Harbor Minimap (top-right during explore/combat) */
            if (showMinimap) {
                float mmW = Math.min(288f, w * 0.155f);
                float mmH = mmW * (116f / 176f);
                float ml = (float) w - rightPad - mmW;
                float mt = (float) topPad;
                int curZone = (ovHint >> 8) & 31;
                mmRect.set(ml, mt, ml + mmW, mt + mmH);
                bgPaint.setColor(Color.argb(196, 8, 13, 22));
                c.drawRoundRect(mmRect, 8f, 8f, bgPaint);

                /* 6x4 = 24 district tiles matching world_gen.c (MW_SEC_W=29, MW_SEC_H=29, 176x116, Y up) */
                float pad = 1.2f;
                mmPaint.setStyle(Paint.Style.FILL);
                for (int row = 0; row < 4; ++row) {
                    for (int col = 0; col < 6; ++col) {
                        int zi = row * 6 + col;
                        float x0 = ml + ((col * 29f) / 176f) * mmW + pad;
                        float x1 = ml + (((col + 1) * 29f) / 176f) * mmW - pad;
                        float y0 = mt + (1f - ((row + 1) * 29f) / 116f) * mmH + pad;
                        float y1 = mt + (1f - (row * 29f) / 116f) * mmH - pad;
                        mmPaint.setColor(MM_ZONE_COLORS[zi]);
                        c.drawRect(x0, y0, x1, y1, mmPaint);
                        if (zi == curZone) {
                            borderPaint.setColor(Color.argb(225, 118, 242, 212));
                            c.drawRect(x0, y0, x1, y1, borderPaint);
                        }
                    }
                }
                int mn = nativeFillMinimap(mxs, mys, mcols, mkinds);
                for (int i = 0; i < mn; ++i) {
                    float dx = ml + mxs[i] * mmW;
                    float dy = mt + (1f - mys[i]) * mmH;
                    int k = mkinds[i];
                    float rad = (k == 0) ? 4.8f : (k == 3 ? 4.4f : (k == 1 ? 3.4f : 2.3f));
                    mmPaint.setColor(mcols[i]);
                    c.drawCircle(dx, dy, rad, mmPaint);
                }
                borderPaint.setColor(Color.argb(128, 180, 210, 232));
                c.drawRoundRect(mmRect, 8f, 8f, borderPaint);
            }
            /* 5. Cinema letterbox bars & lower-third speaker intro strap */
            if (cineLetterbox > 0.01f) {
                float barH = (float) h * 0.095f * cineLetterbox;
                c.drawRect(0f, 0f, (float) w, barH, cineBarPaint);
                c.drawRect(0f, (float) h - barH, (float) w, (float) h, cineBarPaint);
                if (cineActive && cineTitle != null && !cineTitle.isEmpty()) {
                    float a = Math.max(0f, Math.min(1f, (cineLetterbox - 0.15f) / 0.85f));
                    int alpha = (int) (a * 245f);
                    float padL = Math.max(36f, rightPad);
                    float padR = Math.max(36f, rightPad);
                    float left = padL;
                    float baseBottom = (float) h - barH - 22f;
                    Paint.FontMetrics tfm = strapTitlePaint.getFontMetrics();
                    Paint.FontMetrics sfm = strapSubPaint.getFontMetrics();
                    float titleH = tfm.descent - tfm.ascent;
                    float subH = (cineSub != null && !cineSub.isEmpty()) ? (sfm.descent - sfm.ascent) : 0f;
                    float gap = subH > 0f ? 8f : 0f;
                    float padY = 16f;
                    float tw = strapTitlePaint.measureText(cineTitle);
                    float sw = subH > 0f ? strapSubPaint.measureText(cineSub) : 0f;
                    String sk = "[A] SKIP";
                    Paint.FontMetrics kfm = badgePaint.getFontMetrics();
                    float kw = badgePaint.measureText(sk) + 28f;
                    float kh = (kfm.descent - kfm.ascent) + 16f;
                    float maxBoxW = (float) w - left - padR - kw - 24f;
                    float boxW = Math.min(maxBoxW, Math.max(tw, sw) + 54f);
                    float boxH = padY * 2f + titleH + gap + subH;
                    pill.set(left, baseBottom - boxH, left + boxW, baseBottom);
                    bgPaint.setColor(Color.argb((int) (a * 218f), 8, 12, 20));
                    c.drawRoundRect(pill, 8f, 8f, bgPaint);
                    flashPaint.setColor((cineCol & 0x00FFFFFF) | (alpha << 24));
                    c.drawRect(pill.left, pill.top, pill.left + 8f, pill.bottom, flashPaint);
                    strapTitlePaint.setColor(Color.argb(alpha, 246, 242, 234));
                    float titleBase = pill.top + padY - tfm.ascent;
                    c.drawText(cineTitle, pill.left + 24f, titleBase, strapTitlePaint);
                    if (subH > 0f) {
                        strapSubPaint.setColor(Color.argb((int) (a * 224f), 194, 210, 224));
                        c.drawText(cineSub, pill.left + 24f, titleBase + tfm.descent + gap - sfm.ascent, strapSubPaint);
                    }
                    bpill.set((float) w - padR - kw, baseBottom - kh, (float) w - padR, baseBottom);
                    bgPaint.setColor(Color.argb((int) (a * 190f), 10, 16, 26));
                    c.drawRoundRect(bpill, 6f, 6f, bgPaint);
                    badgePaint.setColor(Color.argb(alpha, 224, 234, 244));
                    c.drawText(sk, bpill.centerX(), bpill.top + 8f - kfm.ascent, badgePaint);
                }
            }
            if (active) {
                long delayMs;
                if ((ovHint & 1) != 0)      delayMs = 16L;  /* 60 Hz during active motion/camera/beams/cine */
                else if ((ovHint & 4) != 0) delayMs = 33L;  /* 30 Hz during slow guard vision cone sweeps */
                else if ((ovHint & 2) != 0) delayMs = 66L;  /* 15 Hz gentle cursor pulse when combat idle */
                else                        delayMs = 100L; /* 10 Hz when static */
                removeCallbacks(redrawTask);
                postDelayed(redrawTask, delayMs);
            }
        }
    }

    private GLSurfaceView glView;
    private LabelView labelView;
    private SoundBank soundBank;
    private final int[] sndBuf = new int[16];
    private TextView hudText, logText, objStrip, zoneBannerText;
    private FrameLayout helpOverlay, menuOverlay;
    private boolean menuOpen = false;
    private int menuCursor = 0;
    private final Button[] menuBtns = new Button[5];
    private final String[] menuLabels = {
        "RESUME GAME", "RESTART GAME", "QUICK SAVE", "LOAD SAVE", "QUIT GAME"
    };
    private TextView menuTitle, menuSub;
    private LinearLayout topBar;
    private Button sfxBtn, saveBtn, loadBtn, helpBtn, interactBtn, empBtn;
    private FrameLayout preludeOverlay;
    private TextView preKicker, preTitle, preSub, preProse;
    private View preRule;
    private Button preLoadBtn, preSkipBtn, preCtaBtn;
    private final View[] preDots = new View[4];
    private LinearLayout narrCard, dlgCard, infoCard, endCard, combatBar;
    private View narrAccent, dlgAccent;
    private TextView narrKicker, narrTitle, narrProse;
    private Button narrCtaBtn;
    private TextView dlgTitle, dlgSpeaker, dlgRole, dlgBody, endBody;
    private TextView infoKicker, infoTitle, infoBody;
    private final LinearLayout[] choiceRows = new LinearLayout[3];
    private final TextView[] choiceTexts = new TextView[3];
    private final TextView[] choiceEffects = new TextView[3];
    private final TextView[] choiceBads = new TextView[3];
    private final Button[] atkBtns = new Button[3];
    private Button prevTgtBtn, nextTgtBtn, squadBtn, ambushBtn, braceBtn, medBtn, shiftBtn, turnBtn;
    private boolean lastIsPrelude = true;
    private int lastPhase = PHASE_STORY;
    private int lastCombatStyleMask = -1;
    private int lastTopStyleMask = -1;
    private final Handler uiHandler = new Handler(Looper.getMainLooper());
    private int viewW = 1, viewH = 1;
    private int safeLeft = 0, safeTop = 0, safeRight = 0, safeBottom = 0;

    private float lastX, lastY, startX, startY, lastSpan, lastMidX, lastMidY;
    private boolean moved = false, twoFinger = false;
    private float targetRefreshHz = 120.0f;

    /* Gamepad directional hold-repeat + continuous left stick */
    private int heldDx = 0, heldDy = 0;
    private boolean l2Held = false, r2Held = false;
    private float trigLt = 0.0f, trigRt = 0.0f, stickRx = 0.0f, stickRy = 0.0f;
    private float stickLx = 0.0f, stickLy = 0.0f;
    private String localNotice = null;
    private long localNoticeUntilMs = 0L;

    private int dp(float v) {
        return Math.round(TypedValue.applyDimension(
                TypedValue.COMPLEX_UNIT_DIP, v, getResources().getDisplayMetrics()));
    }

    private GradientDrawable dotDrawable(int color) {
        GradientDrawable d = new GradientDrawable();
        d.setShape(GradientDrawable.OVAL);
        d.setColor(color);
        return d;
    }

    private GradientDrawable roundBg(int fill, int strokeColor, int radiusDp, int strokeDp) {
        GradientDrawable d = new GradientDrawable();
        d.setShape(GradientDrawable.RECTANGLE);
        d.setColor(fill);
        d.setCornerRadius(dp(radiusDp));
        if (strokeDp > 0) d.setStroke(dp(strokeDp), strokeColor);
        return d;
    }

    private StateListDrawable tacticalBtnBg(int fillTop, int fillBot, int stroke, int pressFill, int radiusDp) {
        GradientDrawable normal = new GradientDrawable(
                GradientDrawable.Orientation.TOP_BOTTOM, new int[] { fillTop, fillBot });
        normal.setCornerRadius(dp(radiusDp));
        normal.setStroke(Math.max(1, dp(1)), stroke);

        GradientDrawable pressed = new GradientDrawable();
        pressed.setShape(GradientDrawable.RECTANGLE);
        pressed.setColor(pressFill);
        pressed.setCornerRadius(dp(radiusDp));
        pressed.setStroke(Math.max(1, dp(1.5f)), Color.argb(245, 224, 246, 255));

        StateListDrawable st = new StateListDrawable();
        st.addState(new int[] { android.R.attr.state_pressed }, pressed);
        st.addState(new int[] {}, normal);
        return st;
    }

    private void styleTacticalBtn(Button b, int fillTop, int fillBot, int stroke, int pressFill, int textCol, int radiusDp) {
        b.setBackground(tacticalBtnBg(fillTop, fillBot, stroke, pressFill, radiusDp));
        b.setTextColor(textCol);
    }

    private LinearLayout makeGuideRow(String badge, int badgeStroke, String desc) {
        LinearLayout row = new LinearLayout(this);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);
        row.setPadding(0, dp(3), 0, dp(3));

        TextView key = new TextView(this);
        key.setText(badge);
        key.setTextColor(FG_IVORY);
        key.setTextSize(TypedValue.COMPLEX_UNIT_SP, 9.4f);
        key.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        key.setGravity(Gravity.CENTER);
        key.setBackground(roundBg(Color.argb(220, 18, 32, 48), badgeStroke, 5, 1));
        key.setPadding(dp(7), dp(3), dp(7), dp(3));
        key.setMinWidth(dp(74));
        LinearLayout.LayoutParams klp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        klp.setMargins(0, 0, dp(10), 0);
        row.addView(key, klp);

        TextView tv = new TextView(this);
        tv.setText(desc);
        tv.setTextColor(FG_PROSE);
        tv.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.6f);
        tv.setLineSpacing(dp(1), 1.08f);
        row.addView(tv, new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1.0f));
        return row;
    }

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
            if (menuOpen) {
                /* Advance the shared C confirmation timer and pulse at ~60 Hz. */
                stepPauseInput(0, 0, 0, 0, 0);
                uiHandler.postDelayed(this, menuOpen ? 16L : 160L);
            } else {
                syncUi();
                uiHandler.postDelayed(this, 160);
            }
        }
    };

    private final Runnable soundTick = new Runnable() {
        @Override public void run() {
            if (soundBank != null) {
                int n = nativeDrainSounds(sndBuf);
                for (int i = 0; i < n; ++i) {
                    soundBank.play(sndBuf[i]);
                }
            }
            uiHandler.postDelayed(this, 32);
        }
    };

    private void showNotice(String msg, long ms) {
        localNotice = msg;
        localNoticeUntilMs = SystemClock.uptimeMillis() + ms;
        syncUi();
    }

    private void doQuickSave() {
        runGlThenSync(() -> {
            int ok = nativeSaveGame();
            runOnUiThread(() -> showNotice(ok != 0 ? "Game saved." : "Save failed.", 1800L));
        });
    }

    private void doQuickLoad() {
        runGlThenSync(() -> {
            int ok = nativeLoadGame();
            runOnUiThread(() -> showNotice(ok != 0 ? "Saved game loaded." : "No save found.", 1800L));
        });
    }

    private void toggleMute() {
        if (soundBank == null) return;
        boolean nm = !soundBank.isMuted();
        soundBank.setMuted(nm);
        getSharedPreferences("mw_prefs", MODE_PRIVATE).edit().putBoolean("muted", nm).apply();
        if (!nm) soundBank.play(SoundBank.UI_TICK);
        syncUi();
    }

    private void setPadDir(int dx, int dy) {
        if (lastPhase == PHASE_EXPLORE) {
            heldDx = dx;
            heldDy = dy;
            nativeSetExploreMove(dx != 0 ? (float) dx : stickLx, dy != 0 ? (float) dy : stickLy);
            return;
        }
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
        if (lastPhase == PHASE_EXPLORE) {
            float mx = Math.abs(stickLx) > 0.05f ? stickLx : (float) heldDx;
            float my = Math.abs(stickLy) > 0.05f ? stickLy : (float) heldDy;
            nativeSetExploreMove(mx, my);
        } else {
            nativeSetExploreMove(0f, 0f);
        }
    }

    private void syncUi() {
        if (hudText == null) return;
        int phase = nativeGetPhase();
        lastPhase = phase;
        int cst = nativeGetCombatState();
        boolean hasSave = (cst & (1 << 15)) != 0;
        boolean showH = (nativeGetShowHelp() != 0) && (phase == PHASE_COMBAT || phase == PHASE_EXPLORE);
        String lg = nativeGetLog();
        if (localNotice != null && SystemClock.uptimeMillis() < localNoticeUntilMs) {
            lg = localNotice;
        }
        hudText.setText(nativeGetHud());
        logText.setText(lg);

        boolean showStory = (phase == PHASE_STORY);
        boolean isExplore = (phase == PHASE_EXPLORE);
        boolean isCine = (phase == PHASE_CINE);
        String[] pack = showStory ? nativeGetStoryPack() : null;
        String[] expPack = (isExplore || phase == PHASE_COMBAT) ? nativeGetExplorePack() : null;
        String[] cinePack = nativeGetCinePack();
        float lb = 0f;
        int cCol = 0xFF5EE8C2;
        if (cinePack != null && cinePack.length >= 5) {
            try { lb = Float.parseFloat(cinePack[1]); } catch (NumberFormatException ignored) {}
            try { cCol = (int) Long.parseLong(cinePack[4]); } catch (NumberFormatException ignored) {}
            labelView.setCineState(isCine, lb, cinePack[2], cinePack[3], cCol);
        } else {
            labelView.setCineState(false, 0f, "", "", cCol);
        }
        String mode = (pack != null && pack.length >= 16) ? pack[0] : "";
        boolean isPre = showStory && ("PRELUDE".equals(mode) || "TITLE".equals(mode));
        boolean isTitle = showStory && "TITLE".equals(mode);
        boolean isNarr = showStory && ("NARRATION".equals(mode) || "OUTCOME".equals(mode));
        boolean isChoice = showStory && "CHOICE".equals(mode);
        boolean infoOpen = (expPack != null && expPack.length >= 8 && "1".equals(expPack[3]));
        lastIsPrelude = isPre;

        hudText.setVisibility((isPre || isCine || showH) ? View.GONE : View.VISIBLE);
        topBar.setVisibility((isPre || isCine || showH) ? View.GONE : View.VISIBLE);
        preludeOverlay.setVisibility(isPre ? View.VISIBLE : View.GONE);
        narrCard.setVisibility((isNarr && !infoOpen) ? View.VISIBLE : View.GONE);
        dlgCard.setVisibility((isChoice && !infoOpen) ? View.VISIBLE : View.GONE);
        combatBar.setVisibility((phase == PHASE_COMBAT && !showH && !infoOpen) ? View.VISIBLE : View.GONE);
        helpBtn.setVisibility((phase == PHASE_COMBAT || isExplore) ? View.VISIBLE : View.GONE);
        helpOverlay.setVisibility((showH && !infoOpen) ? View.VISIBLE : View.GONE);
        endCard.setVisibility(phase == PHASE_ENDED ? View.VISIBLE : View.GONE);
        infoCard.setVisibility(infoOpen ? View.VISIBLE : View.GONE);
        int mmTop = Math.max(dp(56) + safeTop, (topBar.getBottom() > 0 ? topBar.getBottom() + dp(8) : 0));
        labelView.setMinimapState((isExplore || phase == PHASE_COMBAT) && !infoOpen && !showH, dp(14) + safeRight, mmTop);
        if (isCine) {
            logText.setVisibility(View.GONE);
            helpOverlay.setVisibility(View.GONE);
        }

        boolean muted = (soundBank != null && soundBank.isMuted());
        boolean canSave = (phase == PHASE_COMBAT || phase == PHASE_EXPLORE || phase == PHASE_STORY);
        int topMask = (muted ? 1 : 0) | (hasSave ? 2 : 0) | (canSave ? 4 : 0) | (showH ? 8 : 0);
        if (topMask != lastTopStyleMask) {
            lastTopStyleMask = topMask;
            if (sfxBtn != null) {
                sfxBtn.setText(muted ? "MUTE" : "SFX");
                styleTacticalBtn(sfxBtn,
                        muted ? BG_DISABLED : BG_CHIP_TOP,
                        muted ? BG_DISABLED : BG_CHIP_BOT,
                        muted ? STROKE_MUTED : STROKE_SLATE,
                        BG_CHIP_PRS,
                        muted ? Color.rgb(142, 156, 170) : FG_IVORY, 8);
            }
            if (loadBtn != null) {
                loadBtn.setEnabled(hasSave);
                styleTacticalBtn(loadBtn,
                        hasSave ? BG_CHIP_TOP : BG_DISABLED,
                        hasSave ? BG_CHIP_BOT : BG_DISABLED,
                        hasSave ? STROKE_SLATE : STROKE_MUTED,
                        BG_CHIP_PRS,
                        hasSave ? FG_IVORY : Color.rgb(112, 126, 140), 8);
            }
            if (saveBtn != null) {
                saveBtn.setEnabled(canSave);
                styleTacticalBtn(saveBtn,
                        canSave ? BG_CHIP_TOP : BG_DISABLED,
                        canSave ? BG_CHIP_BOT : BG_DISABLED,
                        canSave ? STROKE_SLATE : STROKE_MUTED,
                        BG_CHIP_PRS,
                        canSave ? FG_IVORY : Color.rgb(112, 126, 140), 8);
            }
            if (helpBtn != null) {
                styleTacticalBtn(helpBtn,
                        showH ? Color.argb(245, 28, 122, 152) : Color.argb(232, 18, 52, 74),
                        showH ? Color.argb(248, 16, 86, 114) : Color.argb(240, 12, 34, 52),
                        STROKE_CYAN,
                        Color.argb(250, 38, 140, 172),
                        showH ? Color.WHITE : Color.rgb(154, 232, 255), 8);
            }
        }

        if (infoOpen) {
            infoKicker.setText(expPack[4]);
            infoTitle.setText(expPack[5]);
            infoBody.setText(expPack[6]);
        }

        if (isExplore) {
            objStrip.setVisibility((infoOpen || showH) ? View.GONE : View.VISIBLE);
            objStrip.setText(expPack[0]);
            String prompt = expPack[1];
            interactBtn.setVisibility((!infoOpen && !showH && prompt != null && !prompt.isEmpty()) ? View.VISIBLE : View.GONE);
            if (prompt != null && !prompt.isEmpty()) interactBtn.setText(prompt);
            String zban = expPack[2];
            if (!infoOpen && !showH && zban != null && !zban.isEmpty()) {
                zoneBannerText.setText(zban);
                zoneBannerText.setVisibility(View.VISIBLE);
            } else {
                zoneBannerText.setVisibility(View.GONE);
            }
            logText.setVisibility((!infoOpen && !showH && !lg.isEmpty()) ? View.VISIBLE : View.GONE);
        } else {
            objStrip.setVisibility(View.GONE);
            interactBtn.setVisibility(View.GONE);
            zoneBannerText.setVisibility(View.GONE);
        }

        if (isPre) {
            int acc = nativeGetSpeakerAccent();
            int beatIdx = 0;
            try { beatIdx = Integer.parseInt(pack[6]); } catch (NumberFormatException ignored) {}
            preludeOverlay.setBackgroundColor(isTitle ? BG_TITLE : BG_PRELUDE);
            preSkipBtn.setVisibility(isTitle ? View.GONE : View.VISIBLE);
            preLoadBtn.setVisibility((hasSave && !isTitle) ? View.VISIBLE : View.GONE);
            preKicker.setText(pack[1]);
            preKicker.setTextColor(acc);
            preTitle.setText(pack[2]);
            preTitle.setTextSize(TypedValue.COMPLEX_UNIT_SP, isTitle ? 31f : 25f);
            preSub.setText(pack[3]);
            preRule.setBackgroundColor(acc);
            preProse.setText(pack[4]);
            preProse.setGravity(isTitle ? Gravity.CENTER_HORIZONTAL : Gravity.START);
            preCtaBtn.setText("[A]  " + pack[5] + "  →");
            preCtaBtn.setBackground(roundBg(isTitle ? BG_ACTION : Color.argb(230, 24, 52, 74), acc, 8, 1));
            for (int i = 0; i < 4; ++i) {
                preDots[i].setBackground(dotDrawable(i == beatIdx ? acc : Color.argb(85, 220, 232, 244)));
            }
            logText.setVisibility(View.GONE);
        } else if (isNarr) {
            int acc = nativeGetSpeakerAccent();
            narrAccent.setBackgroundColor(acc);
            narrKicker.setText(pack[1]);
            narrKicker.setTextColor(acc);
            narrTitle.setText(pack[2]);
            narrProse.setText(pack[4]);
            narrCtaBtn.setText("[A]  " + pack[5] + "  →");
            narrCtaBtn.setBackground(roundBg(BG_ACTION, acc, 8, 1));
            logText.setVisibility(View.GONE);
        } else if (isChoice) {
            int sel = nativeGetDlgCursor();
            logText.setVisibility(View.GONE);
            dlgAccent.setBackgroundColor(nativeGetSpeakerAccent());
            dlgTitle.setText(pack[1]);
            dlgSpeaker.setText(pack[2]);
            dlgRole.setText("·  " + pack[3]);
            dlgBody.setText(pack[4]);
            for (int i = 0; i < 3; ++i) {
                boolean active = (i == sel);
                choiceRows[i].setBackground(roundBg(
                        active ? BG_CHOICE_SEL : BG_CHOICE,
                        active ? STROKE_CYAN : STROKE_MUTED, 7, 1));
                choiceTexts[i].setText((active ? "▶ " : "   ") + pack[7 + i]);
                choiceTexts[i].setTextColor(active ? Color.WHITE : Color.rgb(218, 232, 244));
                choiceEffects[i].setText(pack[10 + i]);
                choiceEffects[i].setTextColor(active ? Color.rgb(154, 255, 200) : Color.rgb(112, 214, 168));
                choiceBads[i].setText(pack[13 + i]);
                choiceBads[i].setTextColor(active ? Color.rgb(255, 196, 152) : Color.rgb(226, 150, 122));
            }
        } else if (phase == PHASE_COMBAT) {
            logText.setVisibility((!showH && !infoOpen && !lg.isEmpty()) ? View.VISIBLE : View.GONE);

            if (cst != lastCombatStyleMask) {
                lastCombatStyleMask = cst;
                int atkMode = cst & 3;
                boolean anim = (cst & (1 << 2)) != 0;
                boolean canAmb = (cst & (1 << 3)) != 0 && !anim;
                boolean ambOn = (cst & (1 << 4)) != 0;
                boolean canBrace = (cst & (1 << 5)) != 0 && !anim;
                boolean braceOn = (cst & (1 << 6)) != 0;
                boolean canMed = (cst & (1 << 7)) != 0 && !anim;
                boolean marenAlive = (cst & (1 << 8)) != 0;
                int charges = (cst >> 9) & 7;
                boolean veiled = (cst & (1 << 13)) != 0;
                boolean oranActive = (cst & (1 << 14)) != 0;
                boolean nilaAlive = (cst & (1 << 16)) != 0;
                boolean canEmp = (cst & (1 << 17)) != 0 && !anim;
                boolean multiSquad = (cst & (1 << 18)) != 0;
                boolean hasEnemies = (cst & (1 << 19)) != 0 && !anim;

                prevTgtBtn.setEnabled(hasEnemies);
                nextTgtBtn.setEnabled(hasEnemies);
                styleTacticalBtn(prevTgtBtn,
                        hasEnemies ? Color.argb(232, 34, 48, 66) : BG_DISABLED,
                        hasEnemies ? Color.argb(242, 20, 30, 44) : BG_DISABLED,
                        hasEnemies ? STROKE_CYAN : STROKE_MUTED,
                        BG_CHIP_PRS, hasEnemies ? Color.rgb(198, 240, 255) : Color.rgb(112, 126, 140), 8);
                styleTacticalBtn(nextTgtBtn,
                        hasEnemies ? Color.argb(232, 34, 48, 66) : BG_DISABLED,
                        hasEnemies ? Color.argb(242, 20, 30, 44) : BG_DISABLED,
                        hasEnemies ? STROKE_CYAN : STROKE_MUTED,
                        BG_CHIP_PRS, hasEnemies ? Color.rgb(198, 240, 255) : Color.rgb(112, 126, 140), 8);

                for (int i = 0; i < 3; ++i) {
                    boolean sel = (i == atkMode);
                    atkBtns[i].setEnabled(!anim);
                    styleTacticalBtn(atkBtns[i],
                            sel ? Color.argb(246, 26, 114, 146) : BG_CHIP_TOP,
                            sel ? Color.argb(250, 14, 76, 104) : BG_CHIP_BOT,
                            sel ? STROKE_CYAN : STROKE_SLATE,
                            Color.argb(252, 42, 142, 176),
                            sel ? Color.WHITE : Color.rgb(176, 200, 218), 8);
                }

                ambushBtn.setText(ambOn ? "GUARD ON" : "GUARD · 3");
                ambushBtn.setEnabled(canAmb && !ambOn);
                styleTacticalBtn(ambushBtn,
                        ambOn ? Color.argb(246, 196, 142, 34) : (canAmb ? Color.argb(236, 116, 78, 22) : BG_DISABLED),
                        ambOn ? Color.argb(250, 148, 102, 18) : (canAmb ? Color.argb(244, 76, 50, 14) : BG_DISABLED),
                        (ambOn || canAmb) ? STROKE_AMBER : STROKE_MUTED,
                        Color.argb(248, 168, 116, 28),
                        (ambOn || canAmb) ? Color.WHITE : Color.rgb(118, 130, 142), 9);

                braceBtn.setText(braceOn ? "BRACED" : "BRACE · 2");
                braceBtn.setEnabled(canBrace && !braceOn);
                styleTacticalBtn(braceBtn,
                        braceOn ? Color.argb(246, 30, 126, 162) : (canBrace ? Color.argb(234, 24, 62, 92) : BG_DISABLED),
                        braceOn ? Color.argb(250, 18, 88, 118) : (canBrace ? Color.argb(242, 14, 40, 62) : BG_DISABLED),
                        (braceOn || canBrace) ? STROKE_CYAN : STROKE_MUTED,
                        Color.argb(248, 36, 112, 146),
                        (braceOn || canBrace) ? Color.WHITE : Color.rgb(118, 130, 142), 9);

                medBtn.setVisibility(marenAlive ? View.VISIBLE : View.GONE);
                medBtn.setEnabled(canMed);
                styleTacticalBtn(medBtn,
                        canMed ? Color.argb(236, 26, 118, 82) : BG_DISABLED,
                        canMed ? Color.argb(244, 16, 78, 54) : BG_DISABLED,
                        canMed ? STROKE_EMER : STROKE_MUTED,
                        Color.argb(248, 38, 152, 106),
                        canMed ? Color.WHITE : Color.rgb(118, 130, 142), 9);

                empBtn.setVisibility(nilaAlive ? View.VISIBLE : View.GONE);
                empBtn.setEnabled(canEmp);
                styleTacticalBtn(empBtn,
                        canEmp ? Color.argb(236, 34, 88, 154) : BG_DISABLED,
                        canEmp ? Color.argb(244, 22, 58, 108) : BG_DISABLED,
                        canEmp ? STROKE_BLUE : STROKE_MUTED,
                        Color.argb(248, 50, 118, 194),
                        canEmp ? Color.WHITE : Color.rgb(118, 130, 142), 9);

                if (veiled) {
                    shiftBtn.setText("MASKED");
                    shiftBtn.setEnabled(false);
                    styleTacticalBtn(shiftBtn,
                            Color.argb(244, 178, 132, 34), Color.argb(248, 132, 92, 20),
                            STROKE_AMBER, BG_VEIL, Color.WHITE, 9);
                } else {
                    boolean canUse = (charges > 0) && oranActive && !anim;
                    shiftBtn.setText(charges > 0 ? ("VEIL · " + charges) : "VEIL");
                    shiftBtn.setEnabled(canUse);
                    styleTacticalBtn(shiftBtn,
                            canUse ? Color.argb(236, 28, 102, 124) : BG_DISABLED,
                            canUse ? Color.argb(244, 18, 66, 84) : BG_DISABLED,
                            canUse ? STROKE_CYAN : STROKE_MUTED,
                            Color.argb(248, 42, 136, 160),
                            canUse ? Color.WHITE : Color.rgb(118, 130, 142), 9);
                }

                squadBtn.setVisibility(multiSquad ? View.VISIBLE : View.GONE);
                squadBtn.setEnabled(multiSquad && !anim);
                styleTacticalBtn(squadBtn,
                        !anim ? Color.argb(232, 34, 52, 74) : BG_DISABLED,
                        !anim ? Color.argb(242, 20, 32, 48) : BG_DISABLED,
                        !anim ? STROKE_SLATE : STROKE_MUTED,
                        BG_CHIP_PRS, !anim ? FG_IVORY : Color.rgb(118, 130, 142), 9);

                turnBtn.setEnabled(!anim);
                styleTacticalBtn(turnBtn,
                        !anim ? Color.argb(242, 26, 118, 102) : BG_DISABLED,
                        !anim ? Color.argb(248, 16, 78, 68) : BG_DISABLED,
                        !anim ? STROKE_EMER : STROKE_MUTED,
                        Color.argb(250, 38, 152, 132),
                        !anim ? Color.WHITE : Color.rgb(118, 130, 142), 9);
            }
        } else if (phase == PHASE_ENDED) {
            logText.setVisibility(View.GONE);
            helpOverlay.setVisibility(View.GONE);
            endBody.setText(nativeGetSummaryText());
        }
    }

    private void runGlThenSync(Runnable r) {
        glView.queueEvent(() -> {
            r.run();
            runOnUiThread(() -> {
                syncUi();
                if (labelView != null) labelView.nudge();
            });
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

        SharedPreferences prefs = getSharedPreferences("mw_prefs", MODE_PRIVATE);
        soundBank = new SoundBank(this, prefs.getBoolean("muted", false));
        nativeSetSavePath(new File(getFilesDir(), "maskward_save.bin").getAbsolutePath());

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

        /* Projected 3D world labels, cover/stance chips & floating popups */
        labelView = new LabelView(this);
        root.addView(labelView, new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT));

        // Top-left HUD strip (frosted tactical pill)
        hudText = new TextView(this);
        hudText.setTextColor(FG_IVORY);
        hudText.setBackground(roundBg(BG_DOCK, STROKE_SLATE, 9, 1));
        hudText.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.8f);
        hudText.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        hudText.setLetterSpacing(0.03f);
        hudText.setPadding(dp(13), dp(6), dp(13), dp(6));
        final FrameLayout.LayoutParams hudLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.TOP | Gravity.START);
        hudLp.setMargins(dp(14), dp(10), 0, 0);
        root.addView(hudText, hudLp);

        // Objective strip (top-left during free-stick exploration)
        objStrip = new TextView(this);
        objStrip.setTextColor(Color.rgb(255, 224, 134));
        objStrip.setBackground(roundBg(BG_DOCK, Color.argb(145, 244, 184, 72), 8, 1));
        objStrip.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.0f);
        objStrip.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        objStrip.setPadding(dp(11), dp(5), dp(11), dp(5));
        final FrameLayout.LayoutParams objLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.TOP | Gravity.START);
        objLp.setMargins(dp(14), dp(46), 0, 0);
        objStrip.setVisibility(View.GONE);
        root.addView(objStrip, objLp);

        // District transition literary banner (top-center)
        zoneBannerText = new TextView(this);
        zoneBannerText.setTextColor(FG_IVORY);
        zoneBannerText.setBackground(roundBg(Color.argb(200, 10, 16, 26), Color.argb(130, 224, 232, 240), 9, 1));
        zoneBannerText.setTextSize(TypedValue.COMPLEX_UNIT_SP, 17f);
        zoneBannerText.setTypeface(Typeface.SERIF, Typeface.BOLD);
        zoneBannerText.setLetterSpacing(0.14f);
        zoneBannerText.setShadowLayer(10f, 0f, 2f, Color.argb(230, 0, 0, 0));
        zoneBannerText.setPadding(dp(26), dp(8), dp(26), dp(8));
        final FrameLayout.LayoutParams zbLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.TOP | Gravity.CENTER_HORIZONTAL);
        zbLp.setMargins(0, dp(36), 0, 0);
        zoneBannerText.setVisibility(View.GONE);
        root.addView(zoneBannerText, zbLp);

        // Top-right frosted utility dock (SFX, NOTES, SAVE, LOAD, CAM, ?, RST)
        topBar = new LinearLayout(this);
        topBar.setOrientation(LinearLayout.HORIZONTAL);
        topBar.setGravity(Gravity.CENTER_VERTICAL);
        topBar.setBackground(roundBg(BG_DOCK, STROKE_SLATE, 10, 1));
        topBar.setPadding(dp(5), dp(4), dp(5), dp(4));

        sfxBtn = makeChip("SFX", BG_HUD);
        sfxBtn.setOnClickListener(v -> toggleMute());
        Button whoBtn = makeChip("NOTES", Color.argb(228, 22, 62, 86));
        styleTacticalBtn(whoBtn, Color.argb(234, 24, 72, 98), Color.argb(242, 14, 46, 66),
                STROKE_CYAN, Color.argb(248, 34, 96, 128), Color.rgb(198, 242, 255), 8);
        whoBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeShowDossier));
        saveBtn = makeChip("SAVE", BG_HUD);
        saveBtn.setOnClickListener(v -> doQuickSave());
        loadBtn = makeChip("LOAD", BG_HUD);
        loadBtn.setOnClickListener(v -> doQuickLoad());
        Button camBtn = makeChip("CAM", BG_HUD);
        styleTacticalBtn(camBtn, BG_CHIP_TOP, BG_CHIP_BOT, STROKE_SLATE, BG_CHIP_PRS, FG_IVORY, 8);
        camBtn.setOnClickListener(v -> glView.queueEvent(MainActivity::nativeRecenter));
        helpBtn = makeChip("?", BG_HUD);
        helpBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeToggleHelp));
        Button menuBtn = makeChip("MENU", BG_HUD);
        styleTacticalBtn(menuBtn, Color.argb(238, 124, 92, 34), Color.argb(246, 82, 58, 20),
                STROKE_AMBER, Color.argb(252, 158, 118, 44), Color.rgb(255, 242, 198), 8);
        menuBtn.setOnClickListener(v -> openGameMenu());

        Button[] chips = { sfxBtn, whoBtn, saveBtn, loadBtn, camBtn, helpBtn, menuBtn };
        for (int i = 0; i < chips.length; ++i) {
            chips[i].setTextSize(TypedValue.COMPLEX_UNIT_SP, 9.6f);
            chips[i].setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
            chips[i].setPadding(dp(9), dp(5), dp(9), dp(5));
            LinearLayout.LayoutParams clp = new LinearLayout.LayoutParams(
                    LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
            if (i > 0) clp.setMargins(dp(4), 0, 0, 0);
            topBar.addView(chips[i], clp);
        }
        helpBtn.setMinWidth(dp(30));
        final FrameLayout.LayoutParams topBarLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.TOP | Gravity.END);
        topBarLp.setMargins(0, dp(10), dp(14), 0);
        root.addView(topBar, topBarLp);

        // Context interact prompt button (bottom-center in exploration)
        interactBtn = makeChip("INTERACT", Color.argb(235, 22, 92, 118));
        interactBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.8f);
        interactBtn.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        styleTacticalBtn(interactBtn, Color.argb(242, 24, 98, 126), Color.argb(248, 14, 62, 84),
                STROKE_CYAN, Color.argb(252, 36, 126, 158), Color.WHITE, 10);
        interactBtn.setPadding(dp(22), dp(9), dp(22), dp(9));
        interactBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeInteract));
        final FrameLayout.LayoutParams intLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL);
        intLp.setMargins(0, 0, 0, dp(22));
        interactBtn.setVisibility(View.GONE);
        root.addView(interactBtn, intLp);

        // Lore / NPC / Shop info modal card
        infoCard = new LinearLayout(this);
        infoCard.setOrientation(LinearLayout.VERTICAL);
        infoCard.setBackground(roundBg(BG_CARD, STROKE_CYAN, 11, 1));
        infoCard.setPadding(dp(26), dp(20), dp(26), dp(18));
        infoKicker = new TextView(this);
        infoKicker.setTextColor(Color.rgb(112, 224, 255));
        infoKicker.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.2f);
        infoKicker.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        infoKicker.setLetterSpacing(0.14f);
        infoCard.addView(infoKicker);
        infoTitle = new TextView(this);
        infoTitle.setTextColor(FG_IVORY);
        infoTitle.setTextSize(TypedValue.COMPLEX_UNIT_SP, 19.5f);
        infoTitle.setTypeface(Typeface.SERIF, Typeface.BOLD);
        infoTitle.setPadding(0, dp(4), 0, dp(10));
        infoCard.addView(infoTitle);
        ScrollView infoScroll = new ScrollView(this);
        infoBody = new TextView(this);
        infoBody.setTextColor(FG_PROSE);
        infoBody.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12.8f);
        infoBody.setTypeface(Typeface.SERIF);
        infoBody.setLineSpacing(dp(3), 1.18f);
        infoScroll.addView(infoBody);
        infoCard.addView(infoScroll, new LinearLayout.LayoutParams(dp(460), LinearLayout.LayoutParams.WRAP_CONTENT));
        Button closeInfoBtn = makeChip("CLOSE", BG_ACTION);
        styleTacticalBtn(closeInfoBtn, Color.argb(242, 26, 114, 142), Color.argb(248, 16, 74, 96),
                STROKE_CYAN, Color.argb(252, 38, 142, 174), Color.WHITE, 9);
        closeInfoBtn.setPadding(dp(22), dp(8), dp(22), dp(8));
        closeInfoBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeCloseInfo));
        LinearLayout.LayoutParams ciLp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        ciLp.gravity = Gravity.END;
        ciLp.setMargins(0, dp(14), 0, 0);
        infoCard.addView(closeInfoBtn, ciLp);
        final FrameLayout.LayoutParams infoLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.CENTER);
        infoCard.setVisibility(View.GONE);
        root.addView(infoCard, infoLp);

        // Bottom-left compact event / shot-preview pill
        logText = new TextView(this);
        logText.setTextColor(Color.rgb(236, 244, 248));
        logText.setBackground(roundBg(BG_DOCK, STROKE_SLATE, 9, 1));
        logText.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.4f);
        logText.setTypeface(Typeface.MONOSPACE, Typeface.NORMAL);
        logText.setPadding(dp(13), dp(7), dp(13), dp(7));
        logText.setMaxWidth(dp(390));
        final FrameLayout.LayoutParams logLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.BOTTOM | Gravity.START);
        logLp.setMargins(dp(14), 0, 0, dp(12));
        root.addView(logText, logLp);

        // Bottom-right sleek glass 2-row tactical dock (clean buttons; no inline hint clutter)
        combatBar = new LinearLayout(this);
        combatBar.setOrientation(LinearLayout.VERTICAL);
        combatBar.setGravity(Gravity.END);
        combatBar.setBackground(roundBg(BG_DOCK, STROKE_SLATE, 12, 1));
        combatBar.setPadding(dp(8), dp(7), dp(8), dp(7));

        LinearLayout modeRow = new LinearLayout(this);
        modeRow.setOrientation(LinearLayout.HORIZONTAL);
        modeRow.setGravity(Gravity.CENTER_VERTICAL);

        prevTgtBtn = makeChip("◀", BG_HUD);
        prevTgtBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.5f);
        prevTgtBtn.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        prevTgtBtn.setPadding(dp(10), dp(5), dp(10), dp(5));
        prevTgtBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativePadPrevEnemy));
        modeRow.addView(prevTgtBtn);

        TextView tgtTag = new TextView(this);
        tgtTag.setText("TGT");
        tgtTag.setTextColor(FG_MUTED);
        tgtTag.setTextSize(TypedValue.COMPLEX_UNIT_SP, 8.8f);
        tgtTag.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        tgtTag.setLetterSpacing(0.10f);
        tgtTag.setPadding(dp(6), 0, dp(6), 0);
        modeRow.addView(tgtTag);

        nextTgtBtn = makeChip("▶", BG_HUD);
        nextTgtBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.5f);
        nextTgtBtn.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        nextTgtBtn.setPadding(dp(10), dp(5), dp(10), dp(5));
        nextTgtBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativePadNextEnemy));
        modeRow.addView(nextTgtBtn);

        View modeDiv = new View(this);
        modeDiv.setBackgroundColor(Color.argb(95, 130, 162, 188));
        LinearLayout.LayoutParams divLp = new LinearLayout.LayoutParams(dp(1), dp(18));
        divLp.setMargins(dp(8), 0, dp(8), 0);
        modeRow.addView(modeDiv, divLp);

        String[] modeLabels = { "SNAP · 3", "AIMED · 5", "SUPP · 4" };
        for (int i = 0; i < 3; ++i) {
            final int m = i;
            Button b = makeChip(modeLabels[i], BG_HUD);
            b.setTextSize(TypedValue.COMPLEX_UNIT_SP, 9.4f);
            b.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
            b.setPadding(dp(10), dp(5), dp(10), dp(5));
            b.setOnClickListener(v -> runGlThenSync(() -> nativeSetAtkMode(m)));
            LinearLayout.LayoutParams mlp = new LinearLayout.LayoutParams(
                    LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
            if (i > 0) mlp.setMargins(dp(4), 0, 0, 0);
            modeRow.addView(b, mlp);
            atkBtns[i] = b;
        }
        combatBar.addView(modeRow, new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT));

        LinearLayout actRow = new LinearLayout(this);
        actRow.setOrientation(LinearLayout.HORIZONTAL);
        actRow.setGravity(Gravity.CENTER_VERTICAL);
        ambushBtn = makeChip("GUARD · 3", BG_HUD);
        ambushBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeAmbush));

        braceBtn = makeChip("BRACE · 2", BG_HUD);
        braceBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeBrace));

        medBtn = makeChip("MED +12", BG_HUD);
        medBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeMed));

        empBtn = makeChip("EMP · 3", BG_HUD);
        empBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeEmp));
        empBtn.setVisibility(View.GONE);

        shiftBtn = makeChip("VEIL", BG_HUD);
        shiftBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeShift));

        squadBtn = makeChip("UNIT ↻", BG_HUD);
        squadBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeCycleSquad));
        squadBtn.setVisibility(View.GONE);

        turnBtn = makeChip("END TURN", BG_ACTION);
        turnBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeEndTurn));

        Button[] ab = { ambushBtn, braceBtn, medBtn, empBtn, shiftBtn, squadBtn, turnBtn };
        for (int i = 0; i < ab.length; ++i) {
            ab[i].setTextSize(TypedValue.COMPLEX_UNIT_SP, i == ab.length - 1 ? 9.8f : 9.4f);
            ab[i].setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
            ab[i].setPadding(dp(i == ab.length - 1 ? 13 : 10), dp(7), dp(i == ab.length - 1 ? 13 : 10), dp(7));
            LinearLayout.LayoutParams alp = new LinearLayout.LayoutParams(
                    LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
            if (i > 0) alp.setMargins(dp(4), 0, 0, 0);
            actRow.addView(ab[i], alp);
        }
        LinearLayout.LayoutParams actRowLp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        actRowLp.setMargins(0, dp(5), 0, 0);
        combatBar.addView(actRow, actRowLp);

        final FrameLayout.LayoutParams cBarLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.BOTTOM | Gravity.END);
        cBarLp.setMargins(0, 0, dp(14), dp(12));
        root.addView(combatBar, cBarLp);

        // On-demand Controls & Tactical Field Guide (hidden until user taps '?' or presses SELECT)
        helpOverlay = new FrameLayout(this);
        helpOverlay.setBackgroundColor(BG_SCRIM);
        helpOverlay.setClickable(true);
        helpOverlay.setFocusable(false);
        helpOverlay.setOnClickListener(v -> runGlThenSync(MainActivity::nativeToggleHelp));

        LinearLayout guideCard = new LinearLayout(this);
        guideCard.setOrientation(LinearLayout.VERTICAL);
        guideCard.setBackground(roundBg(BG_CARD, STROKE_CYAN, 12, 1));
        guideCard.setPadding(dp(20), dp(14), dp(20), dp(14));
        guideCard.setClickable(true);
        guideCard.setFocusable(false);

        LinearLayout gHdr = new LinearLayout(this);
        gHdr.setOrientation(LinearLayout.HORIZONTAL);
        gHdr.setGravity(Gravity.CENTER_VERTICAL);
        LinearLayout gTitleCol = new LinearLayout(this);
        gTitleCol.setOrientation(LinearLayout.VERTICAL);
        TextView gKick = new TextView(this);
        gKick.setText("ON-DEMAND REFERENCE  ·  [?] OR [SELECT] TO TOGGLE");
        gKick.setTextColor(Color.rgb(112, 224, 255));
        gKick.setTextSize(TypedValue.COMPLEX_UNIT_SP, 8.8f);
        gKick.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        gKick.setLetterSpacing(0.12f);
        gTitleCol.addView(gKick);
        TextView gTitle = new TextView(this);
        gTitle.setText("Tactical Field Guide & Controls");
        gTitle.setTextColor(FG_IVORY);
        gTitle.setTextSize(TypedValue.COMPLEX_UNIT_SP, 16.5f);
        gTitle.setTypeface(Typeface.SERIF, Typeface.BOLD);
        gTitleCol.addView(gTitle);
        gHdr.addView(gTitleCol, new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1.0f));

        Button closeGuideBtn = makeChip("CLOSE  [B]", BG_ACTION);
        styleTacticalBtn(closeGuideBtn, Color.argb(242, 26, 114, 142), Color.argb(248, 16, 74, 96),
                STROKE_CYAN, Color.argb(252, 38, 142, 174), Color.WHITE, 8);
        closeGuideBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 9.8f);
        closeGuideBtn.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        closeGuideBtn.setPadding(dp(14), dp(6), dp(14), dp(6));
        closeGuideBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeToggleHelp));
        gHdr.addView(closeGuideBtn);
        guideCard.addView(gHdr);

        View gRule = new View(this);
        gRule.setBackgroundColor(Color.argb(90, 92, 214, 242));
        LinearLayout.LayoutParams grLp = new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, dp(1));
        grLp.setMargins(0, dp(8), 0, dp(10));
        guideCard.addView(gRule, grLp);

        ScrollView gScroll = new ScrollView(this);
        gScroll.setVerticalScrollBarEnabled(false);
        LinearLayout gCols = new LinearLayout(this);
        gCols.setOrientation(LinearLayout.HORIZONTAL);

        LinearLayout leftCol = new LinearLayout(this);
        leftCol.setOrientation(LinearLayout.VERTICAL);
        TextView colL = new TextView(this);
        colL.setText("CONTROLLER");
        colL.setTextColor(Color.rgb(154, 232, 255));
        colL.setTextSize(TypedValue.COMPLEX_UNIT_SP, 9.2f);
        colL.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        colL.setLetterSpacing(0.14f);
        colL.setPadding(0, 0, 0, dp(4));
        leftCol.addView(colL);
        leftCol.addView(makeGuideRow("LB / RB", STROKE_CYAN, "Cycle prev / next enemy (Combat) · Snap camera ±45° (Explore)"));
        leftCol.addView(makeGuideRow("L-STICK", STROKE_SLATE, "Move cursor or walk freely · D-Pad steps tile by tile"));
        leftCol.addView(makeGuideRow("A", STROKE_EMER, "Move, Fire, Interact, or Confirm"));
        leftCol.addView(makeGuideRow("B", STROKE_SLATE, "Focus unit · Press again on unit to Brace · Close guide"));
        leftCol.addView(makeGuideRow("X", STROKE_CYAN, "Cycle Shot Mode (Snap / Aimed / Supp) · Notes in Explore"));
        leftCol.addView(makeGuideRow("Y", STROKE_AMBER, "Guard Zone overwatch (3 AP) · Quick Save in Explore"));
        leftCol.addView(makeGuideRow("L3 / R3", STROKE_BLUE, "L3 Signature Skill (Veil/Med/EMP) · R3 Switch Squad Unit"));
        leftCol.addView(makeGuideRow("START", STROKE_EMER, "End Turn (Combat) · Toggle Guide (Explore)"));
        leftCol.addView(makeGuideRow("R-STICK", STROKE_SLATE, "Orbit camera · LT / RT zoom in & out"));

        View colDiv = new View(this);
        colDiv.setBackgroundColor(Color.argb(65, 130, 162, 188));
        LinearLayout.LayoutParams cdLp = new LinearLayout.LayoutParams(dp(1), LinearLayout.LayoutParams.MATCH_PARENT);
        cdLp.setMargins(dp(14), 0, dp(14), 0);

        LinearLayout rightCol = new LinearLayout(this);
        rightCol.setOrientation(LinearLayout.VERTICAL);
        TextView colR = new TextView(this);
        colR.setText("TACTICS & TOUCH");
        colR.setTextColor(Color.rgb(255, 214, 126));
        colR.setTextSize(TypedValue.COMPLEX_UNIT_SP, 9.2f);
        colR.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        colR.setLetterSpacing(0.14f);
        colR.setPadding(0, 0, 0, dp(4));
        rightCol.addView(colR);
        rightCol.addView(makeGuideRow("SHOTS", STROKE_CYAN, "SNAP (3 AP) quick · AIMED (5 AP) accurate & high crit · SUPP (4 AP) pins enemy AP"));
        rightCol.addView(makeGuideRow("COVER", STROKE_AMBER, "Walls, crates & pillars shield against incoming fire; stairs & raised decks grant height advantage"));
        rightCol.addView(makeGuideRow("SQUAD", STROKE_EMER, "Oran uses Veil Mask · Maren heals (+12 HP) · Nila fires EMP to stun & strip AP"));
        rightCol.addView(makeGuideRow("FOES", STROKE_CRIM, "SCOUT flanks · RIFLEMAN holds range/height · SUPPRESSOR drains AP · LEADER targets wounded"));
        rightCol.addView(makeGuideRow("TOUCH", STROKE_SLATE, "Tap tile to move · Tap enemy to target/fire · Tap squadmate to switch · 1-finger drag orbits, 2-finger pan/zoom"));

        gCols.addView(leftCol, new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1.05f));
        gCols.addView(colDiv, cdLp);
        gCols.addView(rightCol, new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 0.95f));
        gScroll.addView(gCols);
        guideCard.addView(gScroll, new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT));

        int guideW = Math.min(dp(660), Math.max(dp(420), getResources().getDisplayMetrics().widthPixels - dp(56)));
        final FrameLayout.LayoutParams gCardLp = new FrameLayout.LayoutParams(
                guideW, FrameLayout.LayoutParams.WRAP_CONTENT, Gravity.CENTER);
        helpOverlay.addView(guideCard, gCardLp);
        helpOverlay.setVisibility(View.GONE);
        root.addView(helpOverlay, new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT));

        // Full-screen literary Prelude / Title Card overlay (drifting 3D cistern visible underneath)
        preludeOverlay = new FrameLayout(this);
        preludeOverlay.setBackgroundColor(BG_PRELUDE);
        preludeOverlay.setClickable(true);
        preludeOverlay.setFocusable(false);
        preludeOverlay.setOnClickListener(v -> runGlThenSync(MainActivity::nativeAdvanceStory));

        final LinearLayout preInner = new LinearLayout(this);
        preInner.setOrientation(LinearLayout.VERTICAL);
        preInner.setPadding(dp(56), dp(22), dp(56), dp(20));

        LinearLayout preTopRow = new LinearLayout(this);
        preTopRow.setOrientation(LinearLayout.HORIZONTAL);
        preTopRow.setGravity(Gravity.CENTER_VERTICAL);
        preKicker = new TextView(this);
        preKicker.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.5f);
        preKicker.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        preKicker.setLetterSpacing(0.18f);
        preTopRow.addView(preKicker, new LinearLayout.LayoutParams(
                0, LinearLayout.LayoutParams.WRAP_CONTENT, 1.0f));
        preLoadBtn = makeChip("LOAD SAVE", Color.argb(190, 26, 78, 92));
        preLoadBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.2f);
        preLoadBtn.setPadding(dp(12), dp(5), dp(12), dp(5));
        preLoadBtn.setOnClickListener(v -> doQuickLoad());
        LinearLayout.LayoutParams plLp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        plLp.setMargins(0, 0, dp(8), 0);
        preTopRow.addView(preLoadBtn, plLp);

        preSkipBtn = makeChip("SKIP  [Y]", Color.argb(150, 26, 38, 52));
        preSkipBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.5f);
        preSkipBtn.setPadding(dp(14), dp(5), dp(14), dp(5));
        preSkipBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeSkipPrelude));
        LinearLayout.LayoutParams preSkipLp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        preSkipLp.setMargins(0, 0, dp(8), 0);
        preTopRow.addView(preSkipBtn, preSkipLp);

        Button preQuitBtn = makeChip("QUIT", BG_WARN);
        styleTacticalBtn(preQuitBtn, Color.argb(232, 134, 42, 50), Color.argb(244, 92, 26, 34),
                STROKE_CRIM, Color.argb(250, 168, 56, 64), Color.rgb(255, 228, 228), 8);
        preQuitBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.5f);
        preQuitBtn.setPadding(dp(14), dp(5), dp(14), dp(5));
        preQuitBtn.setOnClickListener(v -> quitApp());
        preTopRow.addView(preQuitBtn);
        preInner.addView(preTopRow);

        ScrollView preScroll = new ScrollView(this);
        preScroll.setVerticalScrollBarEnabled(false);
        preScroll.setFillViewport(true);
        LinearLayout preBodyCol = new LinearLayout(this);
        preBodyCol.setOrientation(LinearLayout.VERTICAL);
        preBodyCol.setGravity(Gravity.CENTER_VERTICAL);
        preBodyCol.setPadding(0, dp(8), 0, dp(8));

        preTitle = new TextView(this);
        preTitle.setTextColor(FG_IVORY);
        preTitle.setTextSize(TypedValue.COMPLEX_UNIT_SP, 25f);
        preTitle.setTypeface(Typeface.SERIF, Typeface.BOLD);
        preTitle.setLetterSpacing(0.05f);
        preTitle.setShadowLayer(12f, 0f, 3f, Color.argb(235, 0, 0, 0));
        preTitle.setGravity(Gravity.CENTER_HORIZONTAL);
        preBodyCol.addView(preTitle);

        preSub = new TextView(this);
        preSub.setTextColor(FG_MUTED);
        preSub.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12f);
        preSub.setTypeface(Typeface.SERIF, Typeface.ITALIC);
        preSub.setShadowLayer(8f, 0f, 2f, Color.argb(220, 0, 0, 0));
        preSub.setGravity(Gravity.CENTER_HORIZONTAL);
        LinearLayout.LayoutParams psLp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        psLp.setMargins(0, dp(2), 0, dp(10));
        preBodyCol.addView(preSub, psLp);

        preRule = new View(this);
        LinearLayout.LayoutParams ruleLp = new LinearLayout.LayoutParams(dp(76), dp(2));
        ruleLp.gravity = Gravity.CENTER_HORIZONTAL;
        ruleLp.setMargins(0, 0, 0, dp(12));
        preBodyCol.addView(preRule, ruleLp);

        preProse = new TextView(this);
        preProse.setTextColor(FG_PROSE);
        preProse.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13.0f);
        preProse.setTypeface(Typeface.SERIF);
        preProse.setShadowLayer(6f, 0f, 2f, Color.argb(210, 0, 0, 0));
        preProse.setLineSpacing(dp(3), 1.16f);
        LinearLayout.LayoutParams prLp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        prLp.setMargins(dp(24), 0, dp(24), 0);
        preBodyCol.addView(preProse, prLp);

        preScroll.addView(preBodyCol);
        preInner.addView(preScroll, new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, 0, 1.0f));

        LinearLayout preBotRow = new LinearLayout(this);
        preBotRow.setOrientation(LinearLayout.HORIZONTAL);
        preBotRow.setGravity(Gravity.CENTER_VERTICAL);
        LinearLayout dotsRow = new LinearLayout(this);
        dotsRow.setOrientation(LinearLayout.HORIZONTAL);
        dotsRow.setGravity(Gravity.CENTER_VERTICAL);
        for (int i = 0; i < 4; ++i) {
            View dot = new View(this);
            LinearLayout.LayoutParams dlp = new LinearLayout.LayoutParams(dp(8), dp(8));
            dlp.setMargins(0, 0, dp(8), 0);
            dotsRow.addView(dot, dlp);
            preDots[i] = dot;
        }
        preBotRow.addView(dotsRow, new LinearLayout.LayoutParams(
                0, LinearLayout.LayoutParams.WRAP_CONTENT, 1.0f));

        preCtaBtn = makeChip("[A]  CONTINUE  →", BG_ACTION);
        preCtaBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12f);
        preCtaBtn.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        preCtaBtn.setPadding(dp(22), dp(9), dp(22), dp(9));
        preCtaBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeAdvanceStory));
        preBotRow.addView(preCtaBtn);
        preInner.addView(preBotRow);

        preludeOverlay.addView(preInner, new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT));
        root.addView(preludeOverlay, new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT));

        // Lower cinematic Narration / Consequence bridge card (leaves upper live 3D scene open)
        narrCard = new LinearLayout(this);
        narrCard.setOrientation(LinearLayout.HORIZONTAL);
        narrCard.setBackground(roundBg(BG_CARD, Color.argb(90, 210, 224, 238), 6, 1));
        narrCard.setClickable(true);
        narrCard.setFocusable(false);
        narrCard.setOnClickListener(v -> runGlThenSync(MainActivity::nativeAdvanceStory));

        narrAccent = new View(this);
        narrCard.addView(narrAccent, new LinearLayout.LayoutParams(
                dp(5), LinearLayout.LayoutParams.MATCH_PARENT));

        LinearLayout narrBody = new LinearLayout(this);
        narrBody.setOrientation(LinearLayout.VERTICAL);
        narrBody.setPadding(dp(18), dp(12), dp(18), dp(12));

        narrKicker = new TextView(this);
        narrKicker.setTextSize(TypedValue.COMPLEX_UNIT_SP, 9.8f);
        narrKicker.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        narrKicker.setLetterSpacing(0.16f);
        narrBody.addView(narrKicker);

        narrTitle = new TextView(this);
        narrTitle.setTextColor(FG_IVORY);
        narrTitle.setTextSize(TypedValue.COMPLEX_UNIT_SP, 16.5f);
        narrTitle.setTypeface(Typeface.SERIF, Typeface.BOLD);
        narrTitle.setPadding(0, dp(2), 0, dp(6));
        narrBody.addView(narrTitle);

        narrProse = new TextView(this);
        narrProse.setTextColor(FG_PROSE);
        narrProse.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12.2f);
        narrProse.setTypeface(Typeface.SERIF);
        narrProse.setLineSpacing(dp(2.5f), 1.15f);
        narrBody.addView(narrProse);

        LinearLayout narrBot = new LinearLayout(this);
        narrBot.setOrientation(LinearLayout.HORIZONTAL);
        narrBot.setGravity(Gravity.END | Gravity.CENTER_VERTICAL);
        LinearLayout.LayoutParams nbLp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        nbLp.setMargins(0, dp(10), 0, 0);
        narrCtaBtn = makeChip("[A]  CONTINUE  →", BG_ACTION);
        narrCtaBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.2f);
        narrCtaBtn.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        narrCtaBtn.setPadding(dp(18), dp(7), dp(18), dp(7));
        narrCtaBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeAdvanceStory));
        narrBot.addView(narrCtaBtn);
        narrBody.addView(narrBot, nbLp);

        narrCard.addView(narrBody, new LinearLayout.LayoutParams(
                0, LinearLayout.LayoutParams.WRAP_CONTENT, 1.0f));
        final FrameLayout.LayoutParams narrLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.BOTTOM);
        narrLp.setMargins(dp(24), 0, dp(24), dp(12));
        root.addView(narrCard, narrLp);

        // Bottom spoken dialogue / trade-off choice card (CHOICE beats only)
        dlgCard = new LinearLayout(this);
        dlgCard.setOrientation(LinearLayout.VERTICAL);
        dlgCard.setBackground(roundBg(BG_CARD, Color.argb(90, 210, 224, 238), 6, 1));
        dlgCard.setPadding(dp(16), dp(10), dp(16), dp(10));

        LinearLayout hdrRow = new LinearLayout(this);
        hdrRow.setOrientation(LinearLayout.HORIZONTAL);
        hdrRow.setGravity(Gravity.CENTER_VERTICAL);
        dlgAccent = new View(this);
        hdrRow.addView(dlgAccent, new LinearLayout.LayoutParams(dp(4), dp(22)));
        dlgSpeaker = new TextView(this);
        dlgSpeaker.setTextColor(FG_IVORY);
        dlgSpeaker.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13.5f);
        dlgSpeaker.setTypeface(Typeface.SERIF, Typeface.BOLD);
        LinearLayout.LayoutParams spLp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        spLp.setMargins(dp(10), 0, dp(8), 0);
        hdrRow.addView(dlgSpeaker, spLp);
        dlgRole = new TextView(this);
        dlgRole.setTextColor(FG_MUTED);
        dlgRole.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.5f);
        dlgRole.setTypeface(Typeface.SERIF, Typeface.ITALIC);
        LinearLayout.LayoutParams rlLp = new LinearLayout.LayoutParams(
                0, LinearLayout.LayoutParams.WRAP_CONTENT, 1.0f);
        hdrRow.addView(dlgRole, rlLp);
        dlgTitle = new TextView(this);
        dlgTitle.setTextColor(Color.rgb(154, 184, 206));
        dlgTitle.setTextSize(TypedValue.COMPLEX_UNIT_SP, 9.8f);
        dlgTitle.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        hdrRow.addView(dlgTitle);
        dlgCard.addView(hdrRow);

        dlgBody = new TextView(this);
        dlgBody.setTextColor(FG_PROSE);
        dlgBody.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.6f);
        dlgBody.setTypeface(Typeface.SERIF);
        dlgBody.setLineSpacing(dp(2), 1.12f);
        dlgBody.setPadding(0, dp(5), 0, dp(7));
        dlgCard.addView(dlgBody);

        for (int i = 0; i < 3; ++i) {
            final int idx = i;
            LinearLayout row = new LinearLayout(this);
            row.setOrientation(LinearLayout.HORIZONTAL);
            row.setGravity(Gravity.CENTER_VERTICAL);
            row.setBackgroundColor(i == 0 ? BG_CHOICE_SEL : BG_CHOICE);
            row.setPadding(dp(12), dp(7), dp(12), dp(7));
            row.setFocusable(false);
            row.setOnClickListener(v -> runGlThenSync(() -> nativeChoose(idx)));

            TextView mainT = new TextView(this);
            mainT.setTextColor(Color.WHITE);
            mainT.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.2f);
            row.addView(mainT, new LinearLayout.LayoutParams(
                    0, LinearLayout.LayoutParams.WRAP_CONTENT, 1.0f));

            LinearLayout tradeCol = new LinearLayout(this);
            tradeCol.setOrientation(LinearLayout.VERTICAL);
            tradeCol.setGravity(Gravity.END);
            LinearLayout.LayoutParams tcLp = new LinearLayout.LayoutParams(
                    LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
            tcLp.setMargins(dp(14), 0, 0, 0);

            TextView effT = new TextView(this);
            effT.setTextColor(Color.rgb(112, 214, 168));
            effT.setTextSize(TypedValue.COMPLEX_UNIT_SP, 9.6f);
            effT.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
            effT.setGravity(Gravity.END);
            tradeCol.addView(effT);

            TextView badT = new TextView(this);
            badT.setTextColor(Color.rgb(226, 150, 122));
            badT.setTextSize(TypedValue.COMPLEX_UNIT_SP, 9.4f);
            badT.setTypeface(Typeface.MONOSPACE);
            badT.setGravity(Gravity.END);
            tradeCol.addView(badT);

            row.addView(tradeCol, tcLp);

            LinearLayout.LayoutParams rLp = new LinearLayout.LayoutParams(
                    LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT);
            rLp.setMargins(0, i == 0 ? 0 : dp(4), 0, 0);
            dlgCard.addView(row, rLp);
            choiceRows[i] = row;
            choiceTexts[i] = mainT;
            choiceEffects[i] = effT;
            choiceBads[i] = badT;
        }
        final FrameLayout.LayoutParams dlgLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.BOTTOM);
        dlgLp.setMargins(dp(20), 0, dp(20), dp(10));
        root.addView(dlgCard, dlgLp);

        // Ending / aftermath card
        endCard = new LinearLayout(this);
        endCard.setOrientation(LinearLayout.VERTICAL);
        endCard.setBackground(roundBg(BG_CARD, STROKE_CYAN, 12, 1));
        endCard.setPadding(dp(28), dp(20), dp(28), dp(20));
        endCard.setGravity(Gravity.CENTER_HORIZONTAL);
        endBody = new TextView(this);
        endBody.setTextColor(FG_IVORY);
        endBody.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13.5f);
        endBody.setGravity(Gravity.CENTER);
        endBody.setLineSpacing(dp(3), 1.16f);
        endCard.addView(endBody);
        LinearLayout endBtnRow = new LinearLayout(this);
        endBtnRow.setOrientation(LinearLayout.HORIZONTAL);
        endBtnRow.setGravity(Gravity.CENTER);
        Button replayBtn = makeChip("PLAY AGAIN", BG_ACTION);
        styleTacticalBtn(replayBtn, Color.argb(244, 26, 118, 102), Color.argb(250, 16, 78, 68),
                STROKE_EMER, Color.argb(252, 38, 152, 132), Color.WHITE, 9);
        replayBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12.5f);
        replayBtn.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        replayBtn.setPadding(dp(24), dp(10), dp(24), dp(10));
        replayBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeReset));
        endBtnRow.addView(replayBtn);

        Button endQuitBtn = makeChip("QUIT GAME", BG_WARN);
        styleTacticalBtn(endQuitBtn, Color.argb(238, 146, 42, 50), Color.argb(248, 98, 26, 34),
                STROKE_CRIM, Color.argb(252, 178, 56, 66), Color.rgb(255, 232, 232), 9);
        endQuitBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12.5f);
        endQuitBtn.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        endQuitBtn.setPadding(dp(24), dp(10), dp(24), dp(10));
        endQuitBtn.setOnClickListener(v -> quitApp());
        LinearLayout.LayoutParams eqLp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        eqLp.setMargins(dp(12), 0, 0, 0);
        endBtnRow.addView(endQuitBtn, eqLp);

        LinearLayout.LayoutParams rpLp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        rpLp.setMargins(0, dp(14), 0, 0);
        endCard.addView(endBtnRow, rpLp);
        final FrameLayout.LayoutParams endLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.CENTER);
        root.addView(endCard, endLp);

        // Full-screen frosted Game Menu overlay (Resume, Restart Game, Quick Save, Load Save, Quit Game)
        menuOverlay = new FrameLayout(this);
        menuOverlay.setBackgroundColor(Color.argb(190, 4, 8, 14));
        menuOverlay.setClickable(true);
        menuOverlay.setFocusable(false);
        menuOverlay.setOnClickListener(v -> {
            nativePauseDisarm();
            stepPauseInput(0, 0, 0, 0, 0);
        });

        LinearLayout menuCard = new LinearLayout(this);
        menuCard.setOrientation(LinearLayout.VERTICAL);
        menuCard.setBackground(roundBg(BG_CARD, STROKE_AMBER, 12, 2));
        menuCard.setPadding(dp(28), dp(18), dp(28), dp(18));
        menuCard.setGravity(Gravity.CENTER_HORIZONTAL);
        menuCard.setClickable(true);

        menuTitle = new TextView(this);
        menuTitle.setText("GAME MENU");
        menuTitle.setTextColor(Color.rgb(252, 220, 128));
        menuTitle.setTextSize(TypedValue.COMPLEX_UNIT_SP, 18f);
        menuTitle.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        menuTitle.setLetterSpacing(0.12f);
        menuCard.addView(menuTitle);

        menuSub = new TextView(this);
        menuSub.setText("TAP AN OPTION  ·  BACK TO RESUME");
        menuSub.setTextColor(FG_MUTED);
        menuSub.setTextSize(TypedValue.COMPLEX_UNIT_SP, 9.6f);
        menuSub.setTypeface(Typeface.MONOSPACE);
        LinearLayout.LayoutParams msLp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        msLp.setMargins(0, dp(3), 0, dp(12));
        menuCard.addView(menuSub, msLp);

        for (int i = 0; i < menuLabels.length; ++i) {
            final int idx = i;
            Button mb = makeChip(menuLabels[i], BG_HUD);
            mb.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12.2f);
            mb.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
            mb.setPadding(dp(24), dp(10), dp(24), dp(10));
            mb.setMinWidth(dp(240));
            mb.setOnClickListener(v -> triggerMenuItem(idx));
            LinearLayout.LayoutParams mbLp = new LinearLayout.LayoutParams(
                    dp(250), LinearLayout.LayoutParams.WRAP_CONTENT);
            mbLp.setMargins(0, i == 0 ? 0 : dp(7), 0, 0);
            menuCard.addView(mb, mbLp);
            menuBtns[i] = mb;
        }
        menuOverlay.addView(menuCard, new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.CENTER));
        menuOverlay.setVisibility(View.GONE);
        root.addView(menuOverlay, new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT));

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
            hudLp.setMargins(dp(14) + safeLeft, dp(10) + safeTop, 0, 0);
            hudText.setLayoutParams(hudLp);
            objLp.setMargins(dp(14) + safeLeft, dp(46) + safeTop, 0, 0);
            objStrip.setLayoutParams(objLp);
            zbLp.setMargins(0, dp(36) + safeTop, 0, 0);
            zoneBannerText.setLayoutParams(zbLp);
            intLp.setMargins(0, 0, 0, dp(22) + safeBottom);
            interactBtn.setLayoutParams(intLp);
            helpOverlay.setPadding(dp(16) + safeLeft, dp(14) + safeTop, dp(16) + safeRight, dp(14) + safeBottom);
            topBarLp.setMargins(0, dp(10) + safeTop, dp(14) + safeRight, 0);
            topBar.setLayoutParams(topBarLp);
            logLp.setMargins(dp(14) + safeLeft, 0, 0, dp(12) + safeBottom);
            logText.setLayoutParams(logLp);
            cBarLp.setMargins(0, 0, dp(14) + safeRight, dp(12) + safeBottom);
            combatBar.setLayoutParams(cBarLp);
            preInner.setPadding(dp(44) + safeLeft, dp(18) + safeTop, dp(44) + safeRight, dp(16) + safeBottom);
            narrLp.setMargins(dp(24) + safeLeft, 0, dp(24) + safeRight, dp(12) + safeBottom);
            narrCard.setLayoutParams(narrLp);
            dlgLp.setMargins(dp(20) + safeLeft, 0, dp(20) + safeRight, dp(10) + safeBottom);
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
        b.setAllCaps(false);
        b.setSingleLine(true);
        b.setFocusable(false);
        b.setFocusableInTouchMode(false);
        b.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.6f);
        b.setTextColor(FG_IVORY);
        b.setBackground(tacticalBtnBg(bg, BG_CHIP_BOT, STROKE_SLATE, BG_CHIP_PRS, 8));
        b.setPadding(dp(12), dp(6), dp(12), dp(6));
        b.setMinHeight(0);
        b.setMinWidth(0);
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

    private void openGameMenu() {
        nativePauseOpen();
        menuOpen = true;
        menuCursor = 0;
        refreshMenuStyles();
        if (menuOverlay != null) menuOverlay.setVisibility(View.VISIBLE);
    }

    private void closeGameMenu() {
        menuOpen = false;
        if (menuOverlay != null) menuOverlay.setVisibility(View.GONE);
    }

    private void quitApp() {
        finishAndRemoveTask();
    }

    private void performMenuAction(int idx) {
        if (idx == 3 && nativeHasSave() == 0) {
            refreshMenuStyles();
            return;
        }
        closeGameMenu();
        if (idx == 1) {
            runGlThenSync(MainActivity::nativeReset);
        } else if (idx == 2) {
            doQuickSave();
        } else if (idx == 3) {
            if (nativeHasSave() != 0) doQuickLoad();
        } else if (idx == 4) {
            quitApp();
        }
    }

    private void handlePauseResult(int result) {
        if (!menuOpen) return;
        menuCursor = nativePauseCursor();
        if (result == 5) { /* MK_PAUSE_RESUME */
            closeGameMenu();
        } else if (result == 6) { /* MK_PAUSE_TRIGGER */
            performMenuAction(nativePauseAction());
        } else {
            refreshMenuStyles();
        }
    }

    private void stepPauseInput(int up, int down, int confirm, int cancel, int start) {
        if (!menuOpen) return;
        int result = nativePauseStep(up, down, confirm, cancel, start);
        if ((up != 0 || down != 0) && nativePauseCursor() == 3 && nativeHasSave() == 0) {
            /* Skip the disabled LOAD SAVE row in the same direction. */
            result = nativePauseStep(up, down, 0, 0, 0);
        }
        handlePauseResult(result);
    }

    private void refreshMenuStyles() {
        boolean hasSave = (nativeHasSave() != 0);
        int armed = nativePauseConfirmIndex();
        if (menuOpen) menuCursor = nativePauseCursor();
        if (menuTitle != null) {
            menuTitle.setText(armed >= 0 ? "CONFIRM ACTION" : "GAME MENU");
            menuTitle.setTextColor(armed >= 0 ? Color.rgb(255, 210, 96) : Color.rgb(252, 220, 128));
        }
        if (menuSub != null) {
            menuSub.setText(armed >= 0
                    ? "PRESS AGAIN TO CONFIRM  ·  B/BACK TO CANCEL"
                    : "TAP AN OPTION  ·  BACK TO RESUME");
        }
        for (int i = 0; i < menuBtns.length; ++i) {
            Button b = menuBtns[i];
            if (b == null) continue;
            boolean enabled = (i != 3 || hasSave);
            boolean sel = (menuCursor == i);
            b.setEnabled(enabled);
            b.setText(armed == i ? "CONFIRM: " + menuLabels[i] : menuLabels[i]);
            b.setAlpha(armed == i ? (0.70f + 0.30f * nativePauseConfirmFraction()) : 1.0f);
            if (!enabled) {
                styleTacticalBtn(b, BG_DISABLED, Color.argb(148, 16, 22, 32),
                        STROKE_MUTED, BG_DISABLED, Color.rgb(112, 126, 142), 9);
            } else if (armed == i) {
                styleTacticalBtn(b, Color.argb(248, 172, 46, 54), Color.argb(252, 126, 30, 38),
                        STROKE_CRIM, Color.argb(255, 255, 238, 128), Color.WHITE, 9);
            } else if (i == 4) {
                styleTacticalBtn(b, sel ? Color.argb(248, 172, 46, 54) : Color.argb(232, 124, 34, 42),
                        sel ? Color.argb(252, 126, 30, 38) : Color.argb(244, 84, 22, 28),
                        STROKE_CRIM, Color.argb(252, 198, 62, 70), Color.rgb(255, 232, 232), 9);
            } else if (i == 1) {
                styleTacticalBtn(b, sel ? Color.argb(248, 152, 108, 32) : Color.argb(232, 104, 74, 24),
                        sel ? Color.argb(252, 112, 78, 22) : Color.argb(244, 72, 50, 16),
                        STROKE_AMBER, Color.argb(252, 182, 132, 42), Color.rgb(255, 244, 206), 9);
            } else if (i == 0) {
                styleTacticalBtn(b, sel ? Color.argb(248, 28, 128, 108) : Color.argb(232, 20, 92, 80),
                        sel ? Color.argb(252, 18, 86, 74) : Color.argb(244, 14, 64, 56),
                        STROKE_EMER, Color.argb(252, 42, 160, 136), Color.WHITE, 9);
            } else {
                styleTacticalBtn(b, sel ? Color.argb(248, 28, 88, 118) : BG_CHIP_TOP,
                        sel ? Color.argb(252, 18, 60, 84) : BG_CHIP_BOT,
                        sel ? STROKE_CYAN : STROKE_SLATE, BG_CHIP_PRS, FG_IVORY, 9);
            }
        }
    }

    private void triggerMenuItem(int idx) {
        if (!menuOpen || (idx == 3 && nativeHasSave() == 0)) return;
        nativePauseTap(idx);
        stepPauseInput(0, 0, 0, 0, 0);
    }

    private void handleBackAction() {
        if (menuOpen) {
            stepPauseInput(0, 0, 0, 1, 0);
            return;
        }
        if (helpOverlay != null && helpOverlay.getVisibility() == View.VISIBLE) {
            runGlThenSync(MainActivity::nativeToggleHelp);
            return;
        }
        if (infoCard != null && infoCard.getVisibility() == View.VISIBLE) {
            runGlThenSync(MainActivity::nativeCloseInfo);
            return;
        }
        openGameMenu();
    }

    @SuppressWarnings("deprecation")
    @Override
    public void onBackPressed() {
        handleBackAction();
    }

    @Override
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        if (event.getRepeatCount() > 0 &&
            (keyCode == KeyEvent.KEYCODE_BUTTON_A || keyCode == KeyEvent.KEYCODE_BUTTON_B ||
             keyCode == KeyEvent.KEYCODE_BUTTON_X || keyCode == KeyEvent.KEYCODE_BUTTON_Y ||
             keyCode == KeyEvent.KEYCODE_BUTTON_L1 || keyCode == KeyEvent.KEYCODE_BUTTON_R1 ||
             keyCode == KeyEvent.KEYCODE_BUTTON_THUMBL || keyCode == KeyEvent.KEYCODE_BUTTON_THUMBR ||
             keyCode == KeyEvent.KEYCODE_BUTTON_START || keyCode == KeyEvent.KEYCODE_BUTTON_SELECT ||
             keyCode == KeyEvent.KEYCODE_MENU || keyCode == KeyEvent.KEYCODE_BUTTON_MODE)) {
            return true;
        }
        if (menuOpen) {
            switch (keyCode) {
                case KeyEvent.KEYCODE_DPAD_UP:
                    stepPauseInput(1, 0, 0, 0, 0);
                    return true;
                case KeyEvent.KEYCODE_DPAD_DOWN:
                    stepPauseInput(0, 1, 0, 0, 0);
                    return true;
                case KeyEvent.KEYCODE_BUTTON_A:
                case KeyEvent.KEYCODE_ENTER:
                case KeyEvent.KEYCODE_DPAD_CENTER:
                    stepPauseInput(0, 0, 1, 0, 0);
                    return true;
                case KeyEvent.KEYCODE_BUTTON_B:
                case KeyEvent.KEYCODE_BACK:
                case KeyEvent.KEYCODE_MENU:
                    stepPauseInput(0, 0, 0, 1, 0);
                    return true;
                case KeyEvent.KEYCODE_BUTTON_START:
                    stepPauseInput(0, 0, 0, 0, 1);
                    return true;
                default:
                    return true;
            }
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
            case KeyEvent.KEYCODE_BACK:
                handleBackAction();
                return true;
            case KeyEvent.KEYCODE_BUTTON_B: {
                int p = nativeGetPhase();
                if (p == PHASE_CINE) {
                    runGlThenSync(MainActivity::nativeSkipCine);
                    return true;
                }
                if (p == PHASE_COMBAT || p == PHASE_EXPLORE) {
                    runGlThenSync(MainActivity::nativePadCancel);
                    return true;
                }
                runGlThenSync(MainActivity::nativeCloseInfo);
                return true;
            }
            case KeyEvent.KEYCODE_BUTTON_X:
                runGlThenSync(() -> {
                    int p = nativeGetPhase();
                    if (p == PHASE_COMBAT) nativeCycleAtkMode();
                    else if (p == PHASE_EXPLORE) nativeShowDossier();
                });
                return true;
            case KeyEvent.KEYCODE_BUTTON_Y:
                if (lastIsPrelude) {
                    runGlThenSync(MainActivity::nativeSkipPrelude);
                } else if (lastPhase == PHASE_CINE) {
                    runGlThenSync(MainActivity::nativeSkipCine);
                } else if (lastPhase == PHASE_EXPLORE) {
                    doQuickSave();
                } else {
                    runGlThenSync(MainActivity::nativeAmbush);
                }
                return true;
            case KeyEvent.KEYCODE_BUTTON_L1:
                runGlThenSync(() -> {
                    int p = nativeGetPhase();
                    if (p == PHASE_COMBAT) nativePadPrevEnemy();
                    else if (p == PHASE_EXPLORE) nativeOrbit(-0.785398f, 0.0f);
                });
                return true;
            case KeyEvent.KEYCODE_BUTTON_R1:
                runGlThenSync(() -> {
                    int p = nativeGetPhase();
                    if (p == PHASE_COMBAT) nativePadNextEnemy();
                    else if (p == PHASE_EXPLORE) nativeOrbit(0.785398f, 0.0f);
                });
                return true;
            case KeyEvent.KEYCODE_BUTTON_THUMBL:
                runGlThenSync(() -> {
                    int p = nativeGetPhase();
                    if (p == PHASE_COMBAT) nativeActivateSpecial();
                    else if (p == PHASE_EXPLORE) nativeRecenter();
                });
                return true;
            case KeyEvent.KEYCODE_BUTTON_THUMBR:
                runGlThenSync(() -> {
                    int p = nativeGetPhase();
                    if (p == PHASE_COMBAT) nativeCycleSquad();
                    else if (p == PHASE_EXPLORE) nativeRecenter();
                });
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
                    if (p == PHASE_COMBAT) nativeEndTurn();
                    else if (p == PHASE_EXPLORE) nativeToggleHelp();
                    else nativePadConfirm();
                });
                return true;
            case KeyEvent.KEYCODE_MENU:
                openGameMenu();
                return true;
            case KeyEvent.KEYCODE_BUTTON_SELECT:
            case KeyEvent.KEYCODE_BUTTON_MODE:
                runGlThenSync(() -> {
                    int p = nativeGetPhase();
                    if (p == PHASE_ENDED) nativeReset();
                    else if (p == PHASE_COMBAT || p == PHASE_EXPLORE) nativeToggleHelp();
                });
                return true;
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
        return Math.abs(v) < thresh ? 0.0f : v;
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

            if (Math.abs(hatX) > 0.25f || Math.abs(hatY) > 0.25f) {
                stickLx = Math.abs(hatX) > 0.25f ? Math.signum(hatX) : 0.0f;
                stickLy = Math.abs(hatY) > 0.25f ? -Math.signum(hatY) : 0.0f;
            } else {
                stickLx = dz(lx, 0.14f);
                stickLy = -dz(ly, 0.14f);
            }

            if (lastPhase != PHASE_EXPLORE) {
                int dx = 0, dy = 0;
                if (Math.abs(hatX) > 0.5f || Math.abs(hatY) > 0.5f) {
                    dx = hatX > 0.5f ? 1 : (hatX < -0.5f ? -1 : 0);
                    dy = hatY > 0.5f ? -1 : (hatY < -0.5f ? 1 : 0);
                } else if (Math.abs(lx) > 0.42f || Math.abs(ly) > 0.42f) {
                    if (Math.abs(lx) >= Math.abs(ly)) dx = lx > 0f ? 1 : -1;
                    else dy = ly > 0f ? -1 : 1;
                }
                setPadDir(dx, dy);
            }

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
        labelView.setActive(true);
        uiHandler.post(uiTick);
        uiHandler.post(soundTick);
    }

    @Override protected void onPause() {
        labelView.setActive(false);
        uiHandler.removeCallbacks(uiTick);
        uiHandler.removeCallbacks(soundTick);
        uiHandler.removeCallbacks(padRepeat);
        heldDx = heldDy = 0;
        stickLx = stickLy = 0.0f;
        stickRx = stickRy = trigLt = trigRt = 0.0f;
        l2Held = r2Held = false;
        pushAnalog();
        glView.onPause();
        super.onPause();
    }

    @Override protected void onDestroy() {
        if (soundBank != null) {
            soundBank.release();
            soundBank = null;
        }
        super.onDestroy();
    }
}
