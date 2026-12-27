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

    private static final int BG_HUD        = Color.argb(190, 10, 16, 26);
    private static final int BG_PRELUDE    = Color.argb(214, 6, 10, 18);
    private static final int BG_TITLE      = Color.argb(192, 6, 10, 18);
    private static final int BG_CARD       = Color.argb(234, 8, 13, 21);
    private static final int BG_CHOICE     = Color.argb(230, 20, 32, 46);
    private static final int BG_CHOICE_SEL = Color.argb(248, 28, 86, 114);
    private static final int BG_ACTION     = Color.argb(232, 22, 108, 130);
    private static final int BG_VEIL       = Color.argb(238, 180, 132, 32);
    private static final int BG_WARN       = Color.argb(225, 152, 54, 54);
    private static final int BG_DISABLED   = Color.argb(145, 34, 44, 56);
    private static final int BG_HELP       = Color.argb(214, 12, 24, 38);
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
        private static final int MAX_M = 64;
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
            if (on) postInvalidateOnAnimation();
        }

        void setMinimapState(boolean show, int safeRight, int safeTop) {
            showMinimap = show;
            rightPad = 20 + safeRight;
            topPad = 74 + safeTop;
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
                case 9:  return Color.rgb(255, 126, 78);  /* BOSS DREN */
                case 10: return Color.rgb(112, 224, 255); /* INTERACT */
                default: return Color.rgb(242, 108, 120);
            }
        }

        @Override
        protected void onDraw(Canvas c) {
            int w = getWidth(), h = getHeight();
            if (w <= 1 || h <= 1) return;

            /* 0a. Guard LoS-clipped vision cones (shown only when close by or in opening cine) */
            int cn = nativeFillCones(cCounts, cXs, cYs, cAlphas, cAlerts, cCols);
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
            int rn = nativeFillRings(rCounts, rXs, rYs, rCxs, rCys, rAlphas, rKinds, rAlerts, rLabels);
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
            if (nativeFillCursor(curQuad, curCenter, curPathX, curPathY, curMeta, curLabel,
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
                float[] xs4 = { qx0, qx1, qx2, qx3 };
                float[] ys4 = { qy0, qy1, qy2, qy3 };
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
            int bn = nativeFillBeams(bx0a, by0a, bx1a, by1a, bmx, bmy, balpha, bwidth, bmuz, bcol);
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
            /* 4. Sleek 6-district Minimap (top-right under chip bar during explore/combat) */
            if (showMinimap) {
                float mmW = Math.min(270f, w * 0.145f);
                float mmH = mmW * (56f / 84f);
                float ml = (float) w - rightPad - mmW;
                float mt = (float) topPad;
                mmRect.set(ml, mt, ml + mmW, mt + mmH);
                bgPaint.setColor(Color.argb(188, 8, 13, 22));
                c.drawRoundRect(mmRect, 8f, 8f, bgPaint);

                /* Six district footprints matching world_gen.c coordinates (84x56, Y up) */
                float[][] zones = {
                    { 1, 1, 25, 28, 0x9934606A }, /* Cistern */
                    { 1, 30, 31, 55, 0x99743E28 }, /* Foundry */
                    { 27, 1, 57, 28, 0x996B5836 }, /* Market */
                    { 33, 30, 61, 55, 0x99284C78 }, /* Vault */
                    { 59, 1, 83, 28, 0x9948505C }, /* Yards */
                    { 63, 30, 83, 55, 0x992E6E5E }  /* Sky-Dock */
                };
                for (float[] z : zones) {
                    mmPaint.setStyle(Paint.Style.FILL);
                    mmPaint.setColor((int) z[4]);
                    float x0 = ml + (z[0] / 84f) * mmW;
                    float x1 = ml + (z[2] / 84f) * mmW;
                    float y0 = mt + (1f - z[3] / 56f) * mmH;
                    float y1 = mt + (1f - z[1] / 56f) * mmH;
                    c.drawRect(x0, y0, x1, y1, mmPaint);
                }
                int mn = nativeFillMinimap(mxs, mys, mcols, mkinds);
                for (int i = 0; i < mn; ++i) {
                    float dx = ml + mxs[i] * mmW;
                    float dy = mt + (1f - mys[i]) * mmH;
                    int k = mkinds[i];
                    float rad = (k == 0) ? 5.2f : (k == 3 ? 4.8f : (k == 1 ? 3.8f : 3.0f));
                    mmPaint.setColor(mcols[i]);
                    c.drawCircle(dx, dy, rad, mmPaint);
                }
                borderPaint.setColor(Color.argb(120, 180, 210, 232));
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
            if (active) postInvalidateOnAnimation();
        }
    }

    private GLSurfaceView glView;
    private LabelView labelView;
    private SoundBank soundBank;
    private final int[] sndBuf = new int[16];
    private TextView hudText, logText, helpBanner, objStrip, zoneBannerText;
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
    private Button ambushBtn, braceBtn, medBtn, shiftBtn, turnBtn;
    private boolean lastIsPrelude = true;
    private int lastPhase = PHASE_STORY;
    private final Handler uiHandler = new Handler(Looper.getMainLooper());
    private int viewW = 1, viewH = 1;
    private int safeLeft = 0, safeTop = 0, safeRight = 0, safeBottom = 0;

    private float lastX, lastY, startX, startY, lastSpan, lastMidX, lastMidY;
    private boolean moved = false, twoFinger = false;
    private float targetRefreshHz = 120.0f;

    /* Gamepad directional hold-repeat + continuous left stick + double-Select reset protection */
    private int heldDx = 0, heldDy = 0;
    private boolean l2Held = false, r2Held = false;
    private float trigLt = 0.0f, trigRt = 0.0f, stickRx = 0.0f, stickRy = 0.0f;
    private float stickLx = 0.0f, stickLy = 0.0f;
    private long lastSelectMs = 0L;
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
            uiHandler.postDelayed(this, 160);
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

        hudText.setVisibility((isPre || isCine) ? View.GONE : View.VISIBLE);
        topBar.setVisibility((isPre || isCine) ? View.GONE : View.VISIBLE);
        preludeOverlay.setVisibility(isPre ? View.VISIBLE : View.GONE);
        narrCard.setVisibility((isNarr && !infoOpen) ? View.VISIBLE : View.GONE);
        dlgCard.setVisibility((isChoice && !infoOpen) ? View.VISIBLE : View.GONE);
        combatBar.setVisibility(phase == PHASE_COMBAT ? View.VISIBLE : View.GONE);
        helpBtn.setVisibility(phase == PHASE_COMBAT ? View.VISIBLE : View.GONE);
        endCard.setVisibility(phase == PHASE_ENDED ? View.VISIBLE : View.GONE);
        infoCard.setVisibility(infoOpen ? View.VISIBLE : View.GONE);
        labelView.setMinimapState((isExplore || phase == PHASE_COMBAT) && !infoOpen, safeRight, safeTop);
        if (isCine) {
            logText.setVisibility(View.GONE);
            helpBanner.setVisibility(View.GONE);
        }

        if (sfxBtn != null && soundBank != null) {
            sfxBtn.setText(soundBank.isMuted() ? "MUTE" : "SFX");
            sfxBtn.setBackgroundColor(soundBank.isMuted() ? BG_DISABLED : BG_HUD);
        }
        if (loadBtn != null) {
            loadBtn.setEnabled(hasSave);
            loadBtn.setBackgroundColor(hasSave ? BG_HUD : BG_DISABLED);
            loadBtn.setTextColor(hasSave ? Color.WHITE : Color.rgb(138, 152, 166));
        }
        if (saveBtn != null) {
            boolean canSave = (phase == PHASE_COMBAT || phase == PHASE_EXPLORE || phase == PHASE_STORY);
            saveBtn.setEnabled(canSave);
            saveBtn.setBackgroundColor(canSave ? BG_HUD : BG_DISABLED);
        }

        if (infoOpen) {
            infoKicker.setText(expPack[4]);
            infoTitle.setText(expPack[5]);
            infoBody.setText(expPack[6]);
        }

        if (isExplore) {
            objStrip.setVisibility(infoOpen ? View.GONE : View.VISIBLE);
            objStrip.setText(expPack[0]);
            String prompt = expPack[1];
            interactBtn.setVisibility((!infoOpen && prompt != null && !prompt.isEmpty()) ? View.VISIBLE : View.GONE);
            if (prompt != null && !prompt.isEmpty()) interactBtn.setText(prompt);
            String zban = expPack[2];
            if (!infoOpen && zban != null && !zban.isEmpty()) {
                zoneBannerText.setText(zban);
                zoneBannerText.setVisibility(View.VISIBLE);
            } else {
                zoneBannerText.setVisibility(View.GONE);
            }
            logText.setVisibility((!infoOpen && !lg.isEmpty()) ? View.VISIBLE : View.GONE);
            helpBanner.setVisibility(View.GONE);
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
            preCtaBtn.setBackground(roundBg(isTitle ? BG_ACTION : Color.argb(230, 24, 52, 74), acc, 6, 1));
            for (int i = 0; i < 4; ++i) {
                preDots[i].setBackground(dotDrawable(i == beatIdx ? acc : Color.argb(85, 220, 232, 244)));
            }
            logText.setVisibility(View.GONE);
            helpBanner.setVisibility(View.GONE);
        } else if (isNarr) {
            int acc = nativeGetSpeakerAccent();
            narrAccent.setBackgroundColor(acc);
            narrKicker.setText(pack[1]);
            narrKicker.setTextColor(acc);
            narrTitle.setText(pack[2]);
            narrProse.setText(pack[4]);
            narrCtaBtn.setText("[A]  " + pack[5] + "  →");
            narrCtaBtn.setBackground(roundBg(BG_ACTION, acc, 5, 1));
            logText.setVisibility(View.GONE);
            helpBanner.setVisibility(View.GONE);
        } else if (isChoice) {
            int sel = nativeGetDlgCursor();
            logText.setVisibility(View.GONE);
            helpBanner.setVisibility(View.GONE);
            dlgAccent.setBackgroundColor(nativeGetSpeakerAccent());
            dlgTitle.setText(pack[1]);
            dlgSpeaker.setText(pack[2]);
            dlgRole.setText("·  " + pack[3]);
            dlgBody.setText(pack[4]);
            for (int i = 0; i < 3; ++i) {
                boolean active = (i == sel);
                choiceRows[i].setBackgroundColor(active ? BG_CHOICE_SEL : BG_CHOICE);
                choiceTexts[i].setText((active ? "▶ " : "   ") + pack[7 + i]);
                choiceTexts[i].setTextColor(active ? Color.WHITE : Color.rgb(218, 232, 244));
                choiceEffects[i].setText(pack[10 + i]);
                choiceEffects[i].setTextColor(active ? Color.rgb(154, 255, 200) : Color.rgb(112, 214, 168));
                choiceBads[i].setText(pack[13 + i]);
                choiceBads[i].setTextColor(active ? Color.rgb(255, 196, 152) : Color.rgb(226, 150, 122));
            }
        } else if (phase == PHASE_COMBAT) {
            boolean showH = nativeGetShowHelp() != 0;
            helpBanner.setVisibility(showH ? View.VISIBLE : View.GONE);
            helpBtn.setBackgroundColor(showH ? BG_ACTION : BG_HUD);
            logText.setVisibility(lg.isEmpty() ? View.GONE : View.VISIBLE);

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

            for (int i = 0; i < 3; ++i) {
                boolean sel = (i == atkMode);
                atkBtns[i].setBackgroundColor(sel ? BG_CHOICE_SEL : BG_HUD);
                atkBtns[i].setTextColor(sel ? Color.WHITE : Color.rgb(176, 198, 216));
                atkBtns[i].setEnabled(!anim);
            }

            ambushBtn.setText(ambOn ? "GUARD ON" : "[X] GUARD 3");
            ambushBtn.setBackgroundColor(ambOn ? BG_VEIL : (canAmb ? Color.argb(228, 126, 86, 20) : BG_DISABLED));
            ambushBtn.setEnabled(canAmb && !ambOn);

            braceBtn.setText(braceOn ? "BRACED" : "BRACE 2");
            braceBtn.setBackgroundColor(braceOn ? Color.argb(232, 32, 114, 148) : (canBrace ? BG_CHOICE : BG_DISABLED));
            braceBtn.setEnabled(canBrace && !braceOn);

            medBtn.setVisibility(marenAlive ? View.VISIBLE : View.GONE);
            medBtn.setBackgroundColor(canMed ? Color.argb(228, 28, 120, 78) : BG_DISABLED);
            medBtn.setEnabled(canMed);

            empBtn.setVisibility(nilaAlive ? View.VISIBLE : View.GONE);
            empBtn.setBackgroundColor(canEmp ? Color.argb(228, 36, 98, 160) : BG_DISABLED);
            empBtn.setEnabled(canEmp);

            if (veiled) {
                shiftBtn.setText("MASKED");
                shiftBtn.setBackgroundColor(BG_VEIL);
                shiftBtn.setEnabled(false);
            } else {
                shiftBtn.setText(charges > 0 ? "SHIFT" : "SHIFT (0)");
                boolean canUse = (charges > 0) && oranActive && !anim;
                shiftBtn.setBackgroundColor(canUse ? BG_ACTION : BG_DISABLED);
                shiftBtn.setEnabled(canUse);
            }
            turnBtn.setEnabled(!anim);
            turnBtn.setBackgroundColor(anim ? BG_DISABLED : BG_CHOICE);
        } else if (phase == PHASE_ENDED) {
            logText.setVisibility(View.GONE);
            helpBanner.setVisibility(View.GONE);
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

        // Top-left HUD strip
        hudText = new TextView(this);
        hudText.setTextColor(Color.rgb(232, 242, 250));
        hudText.setBackgroundColor(BG_HUD);
        hudText.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.0f);
        hudText.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        hudText.setPadding(18, 9, 18, 9);
        final FrameLayout.LayoutParams hudLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.TOP | Gravity.START);
        hudLp.setMargins(20, 14, 0, 0);
        root.addView(hudText, hudLp);

        // Objective strip (top-left during free-stick exploration)
        objStrip = new TextView(this);
        objStrip.setTextColor(Color.rgb(255, 224, 128));
        objStrip.setBackgroundColor(Color.argb(185, 14, 22, 34));
        objStrip.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.2f);
        objStrip.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        objStrip.setPadding(16, 7, 16, 7);
        final FrameLayout.LayoutParams objLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.TOP | Gravity.START);
        objLp.setMargins(20, 62, 0, 0);
        objStrip.setVisibility(View.GONE);
        root.addView(objStrip, objLp);

        // District transition literary banner (top-center)
        zoneBannerText = new TextView(this);
        zoneBannerText.setTextColor(FG_IVORY);
        zoneBannerText.setBackground(roundBg(Color.argb(190, 10, 16, 26), Color.argb(120, 224, 232, 240), 6, 1));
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

        // First-turn quick guide right below top HUD (combat)
        helpBanner = new TextView(this);
        helpBanner.setTextColor(Color.rgb(230, 242, 252));
        helpBanner.setBackgroundColor(BG_HELP);
        helpBanner.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.2f);
        helpBanner.setLineSpacing(2.0f, 1.12f);
        helpBanner.setPadding(18, 8, 18, 8);
        helpBanner.setText(
                "COMBAT: Clear active enemies; announced reserves join later. Crates/walls/pillars grant cover.\n" +
                "ENEMIES: SCOUT flanks · RIFLEMAN seeks range/high ground · SUPPRESSOR pins AP · LEADER focuses wounded.\n" +
                "LB = Attack Mode (SNAP 3AP · AIMED 5AP · SUPP 4AP) · X = GUARD ZONE (3AP · this round) · B on unit = BRACE · Y = End Turn");
        final FrameLayout.LayoutParams helpLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.TOP | Gravity.START);
        helpLp.setMargins(20, 74, 24, 0);
        root.addView(helpBanner, helpLp);

        // Top-right mini pills (SFX, WHO, SAV, LD, ?, CAM, RST)
        topBar = new LinearLayout(this);
        topBar.setOrientation(LinearLayout.HORIZONTAL);
        sfxBtn = makeChip("SFX", BG_HUD);
        sfxBtn.setOnClickListener(v -> toggleMute());
        Button whoBtn = makeChip("WHO", Color.argb(215, 22, 62, 86));
        whoBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeShowDossier));
        saveBtn = makeChip("SAV", BG_HUD);
        saveBtn.setOnClickListener(v -> doQuickSave());
        loadBtn = makeChip("LD", BG_HUD);
        loadBtn.setOnClickListener(v -> doQuickLoad());
        helpBtn = makeChip("?", BG_HUD);
        helpBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeToggleHelp));
        Button camBtn = makeChip("CAM", BG_HUD);
        camBtn.setOnClickListener(v -> glView.queueEvent(MainActivity::nativeRecenter));
        Button rstBtn = makeChip("RST", BG_WARN);
        rstBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeReset));
        View[] chips = { sfxBtn, whoBtn, saveBtn, loadBtn, helpBtn, camBtn, rstBtn };
        for (int i = 0; i < chips.length; ++i) {
            LinearLayout.LayoutParams clp = new LinearLayout.LayoutParams(
                    LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
            if (i > 0) clp.setMargins(dp(4), 0, 0, 0);
            topBar.addView(chips[i], clp);
        }
        final FrameLayout.LayoutParams topBarLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.TOP | Gravity.END);
        topBarLp.setMargins(0, 14, 20, 0);
        root.addView(topBar, topBarLp);

        // Context interact prompt button (bottom-center in exploration)
        interactBtn = makeChip("[A]  INTERACT", Color.argb(235, 22, 92, 118));
        interactBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12.2f);
        interactBtn.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        interactBtn.setBackground(roundBg(Color.argb(235, 18, 66, 86), Color.rgb(112, 224, 255), 8, 1));
        interactBtn.setPadding(dp(22), dp(10), dp(22), dp(10));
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
        infoCard.setBackground(roundBg(BG_CARD, Color.rgb(112, 204, 240), 8, 1));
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
        Button closeInfoBtn = makeChip("[A]  CLOSE", BG_ACTION);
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

        // Bottom-left compact event banner
        logText = new TextView(this);
        logText.setTextColor(Color.rgb(236, 244, 248));
        logText.setBackgroundColor(BG_HUD);
        logText.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.6f);
        logText.setPadding(18, 10, 18, 10);
        logText.setMaxWidth(dp(400));
        final FrameLayout.LayoutParams logLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.BOTTOM | Gravity.START);
        logLp.setMargins(20, 0, 0, 16);
        root.addView(logText, logLp);

        // Bottom-right compact 2-row tactical bar
        combatBar = new LinearLayout(this);
        combatBar.setOrientation(LinearLayout.VERTICAL);
        combatBar.setGravity(Gravity.END);

        LinearLayout modeRow = new LinearLayout(this);
        modeRow.setOrientation(LinearLayout.HORIZONTAL);
        String[] modeLabels = { "[LB] SNAP 3", "AIMED 5", "SUPP 4" };
        for (int i = 0; i < 3; ++i) {
            final int m = i;
            Button b = makeChip(modeLabels[i], i == 0 ? BG_CHOICE_SEL : BG_HUD);
            b.setTextSize(TypedValue.COMPLEX_UNIT_SP, 9.6f);
            b.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
            b.setPadding(dp(10), dp(5), dp(10), dp(5));
            b.setOnClickListener(v -> runGlThenSync(() -> nativeSetAtkMode(m)));
            LinearLayout.LayoutParams mlp = new LinearLayout.LayoutParams(
                    LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
            if (i > 0) mlp.setMargins(dp(4), 0, 0, 0);
            modeRow.addView(b, mlp);
            atkBtns[i] = b;
        }
        combatBar.addView(modeRow);

        LinearLayout actRow = new LinearLayout(this);
        actRow.setOrientation(LinearLayout.HORIZONTAL);
        ambushBtn = makeChip("[X] GUARD 3", Color.argb(228, 126, 86, 20));
        ambushBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 9.8f);
        ambushBtn.setPadding(dp(10), dp(7), dp(10), dp(7));
        ambushBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeAmbush));

        braceBtn = makeChip("BRACE 2", BG_CHOICE);
        braceBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 9.8f);
        braceBtn.setPadding(dp(10), dp(7), dp(10), dp(7));
        braceBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeBrace));

        medBtn = makeChip("MED +12", Color.argb(228, 28, 120, 78));
        medBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 9.8f);
        medBtn.setPadding(dp(10), dp(7), dp(10), dp(7));
        medBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeMed));

        empBtn = makeChip("EMP 3", Color.argb(228, 36, 98, 160));
        empBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 9.8f);
        empBtn.setPadding(dp(10), dp(7), dp(10), dp(7));
        empBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeEmp));
        empBtn.setVisibility(View.GONE);

        shiftBtn = makeChip("SHIFT", BG_ACTION);
        shiftBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 9.8f);
        shiftBtn.setPadding(dp(10), dp(7), dp(10), dp(7));
        shiftBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeShift));

        turnBtn = makeChip("[Y] END", BG_CHOICE);
        turnBtn.setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.2f);
        turnBtn.setPadding(dp(14), dp(7), dp(14), dp(7));
        turnBtn.setOnClickListener(v -> runGlThenSync(MainActivity::nativeEndTurn));

        Button[] ab = { ambushBtn, braceBtn, medBtn, empBtn, shiftBtn, turnBtn };
        for (int i = 0; i < ab.length; ++i) {
            LinearLayout.LayoutParams alp = new LinearLayout.LayoutParams(
                    LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
            if (i > 0) alp.setMargins(dp(4), 0, 0, 0);
            actRow.addView(ab[i], alp);
        }
        LinearLayout.LayoutParams actRowLp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        actRowLp.setMargins(0, dp(4), 0, 0);
        combatBar.addView(actRow, actRowLp);

        final FrameLayout.LayoutParams cBarLp = new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                Gravity.BOTTOM | Gravity.END);
        cBarLp.setMargins(0, 0, 18, 12);
        root.addView(combatBar, cBarLp);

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
        preTopRow.addView(preSkipBtn);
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
            objLp.setMargins(20 + safeLeft, 62 + safeTop, 0, 0);
            objStrip.setLayoutParams(objLp);
            zbLp.setMargins(0, dp(36) + safeTop, 0, 0);
            zoneBannerText.setLayoutParams(zbLp);
            intLp.setMargins(0, 0, 0, dp(22) + safeBottom);
            interactBtn.setLayoutParams(intLp);
            helpLp.setMargins(20 + safeLeft, 74 + safeTop, 24 + safeRight, 0);
            helpBanner.setLayoutParams(helpLp);
            topBarLp.setMargins(0, 14 + safeTop, 20 + safeRight, 0);
            topBar.setLayoutParams(topBarLp);
            logLp.setMargins(20 + safeLeft, 0, 0, 18 + safeBottom);
            logText.setLayoutParams(logLp);
            cBarLp.setMargins(0, 0, 20 + safeRight, 16 + safeBottom);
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
            case KeyEvent.KEYCODE_BACK: {
                int p = nativeGetPhase();
                if (p == PHASE_CINE) {
                    runGlThenSync(MainActivity::nativeSkipCine);
                    return true;
                }
                if (p == PHASE_COMBAT || p == PHASE_EXPLORE) {
                    runGlThenSync(MainActivity::nativePadCancel);
                    return true;
                }
                return super.onKeyDown(keyCode, event);
            }
            case KeyEvent.KEYCODE_BUTTON_X:
                runGlThenSync(MainActivity::nativeAmbush);
                return true;
            case KeyEvent.KEYCODE_BUTTON_Y:
                if (lastIsPrelude) {
                    runGlThenSync(MainActivity::nativeSkipPrelude);
                } else if (lastPhase == PHASE_CINE) {
                    runGlThenSync(MainActivity::nativeSkipCine);
                } else {
                    runGlThenSync(MainActivity::nativeEndTurn);
                }
                return true;
            case KeyEvent.KEYCODE_BUTTON_L1:
                runGlThenSync(MainActivity::nativeCycleAtkMode);
                return true;
            case KeyEvent.KEYCODE_BUTTON_R1:
                runGlThenSync(MainActivity::nativePadNextEnemy);
                return true;
            case KeyEvent.KEYCODE_BUTTON_THUMBL:
                runGlThenSync(MainActivity::nativeShift);
                return true;
            case KeyEvent.KEYCODE_BUTTON_THUMBR:
                doQuickSave();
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
                    else nativePadConfirm();
                });
                return true;
            case KeyEvent.KEYCODE_BUTTON_SELECT: {
                long now = SystemClock.uptimeMillis();
                if (nativeGetPhase() == PHASE_ENDED || (now - lastSelectMs) < 1800L) {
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
