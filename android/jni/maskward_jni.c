#include "maskward.h"
#include "mk_pause.h"
#include "renderer_gles3.h"

#include <GLES3/gl3.h>
#include <android/log.h>
#include <jni.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "MASKWARD", __VA_ARGS__)
#define MW_MAX_MM_DOTS 128u

static MwGame         g_game;
static MkPauseMenu    g_pause_menu;
static double         g_pause_last_ms = 0.0;
static int            g_pause_action = -1;
static int            g_game_ready = 0;
static MK_Renderer   *g_ren = NULL;
static MK_RenderCaps  g_caps;
static MK_Instance    g_overlay[256];
static int            g_vw = 1280;
static int            g_vh = 720;
static double         g_last_ms = 0.0;
static double         g_fps_acc = 0.0;
static int            g_fps_n = 0;
static float          g_fps = 0.0f;
static volatile float g_analog_lx = 0.0f;
static volatile float g_analog_ly = 0.0f;
static volatile float g_analog_rx = 0.0f;
static volatile float g_analog_ry = 0.0f;
static volatile float g_analog_lt = 0.0f;
static volatile float g_analog_rt = 0.0f;

static pthread_mutex_t g_lbl_mtx = PTHREAD_MUTEX_INITIALIZER;
static MwLabel         g_lbl_snap[MW_MAX_LABELS];
static uint32_t        g_lbl_count = 0u;
static MwPopupScreen   g_pop_snap[MW_MAX_POPUPS];
static uint32_t        g_pop_count = 0u;
static MwBeamScreen    g_beam_snap[MW_MAX_VFX];
static uint32_t        g_beam_count = 0u;
static MwMinimapDot    g_mm_snap[MW_MAX_MM_DOTS];
static uint32_t        g_mm_count = 0u;
static MwConeScreen    g_cone_snap[MW_MAX_CONES];
static uint32_t        g_cone_count = 0u;
static MwRingScreen    g_ring_snap[MW_MAX_RINGS];
static uint32_t        g_ring_count = 0u;
static MwCursorScreen  g_cursor_snap;

static char            g_save_path[512] = "";
static pthread_mutex_t g_snd_mtx = PTHREAD_MUTEX_INITIALIZER;
static int             g_snd_buf[MW_MAX_SND_Q];
static uint32_t        g_snd_n = 0u;

static volatile int    g_overlay_hint = 1;
static float           g_prev_cam_key[6] = { 0.0f };

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec * 1e-6;
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeInit(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_ren) { mk_renderer_destroy(g_ren); g_ren = NULL; }
    if (!g_game_ready) {
        g_game_ready = mw_game_init(&g_game, (float)g_vw / (float)g_vh, 0x51A7F00Du);
    } else {
        g_game.tile_colors_dirty = 1;
        g_game.entity_tints_dirty = 1;
    }
    g_ren = mk_renderer_create(MW_MAX_INST, MW_MAP_W, MW_MAP_H, &g_caps);
    if (g_ren) {
        mk_renderer_set_flags(g_ren, mk_renderer_get_flags(g_ren) |
                              MK_RF_TOP4_LIGHTS | MK_RF_SHADOWS | MK_RF_SHADOW_THIRD_RATE | MK_RF_NO_COVER_MARKERS);
    }
    g_last_ms = now_ms();
    g_fps_acc = 0.0;
    g_fps_n = 0;
    LOGI("Initialized v0.23.0: %s | map=%ux%u | districts=%u | ready=%d",
         g_caps.renderer_str, MW_MAP_W, MW_MAP_H, MW_ZONE_COUNT, g_game_ready);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeResize(JNIEnv *env, jclass cls, jint w, jint h) {
    (void)env; (void)cls;
    g_vw = w > 1 ? w : 1;
    g_vh = h > 1 ? h : 1;
    if (g_game_ready) {
        g_game.world.cam.aspect = (float)g_vw / (float)g_vh;
        mk_cam_update(&g_game.world.cam);
    }
}

static void drain_game_sounds_locked(void) {
    int s;
    pthread_mutex_lock(&g_snd_mtx);
    while ((s = mw_game_pop_sound(&g_game)) != (int)MW_SND_NONE) {
        if (g_snd_n < MW_MAX_SND_Q) g_snd_buf[g_snd_n++] = s;
    }
    pthread_mutex_unlock(&g_snd_mtx);
}

JNIEXPORT jint JNICALL Java_dev_maskward_game_MainActivity_nativeGetOverlayHint(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    return (jint)g_overlay_hint;
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeDraw(JNIEnv *env, jclass cls) {
    double t = now_ms();
    float dt = (float)((t - g_last_ms) * 0.001);
    float lx, ly, rx, ry, lt, rt, cdt;
    MK_RenderStats rs;
    MwLabel tmp_lbl[MW_MAX_LABELS];
    MwPopupScreen tmp_pop[MW_MAX_POPUPS];
    MwBeamScreen tmp_beam[MW_MAX_VFX];
    MwMinimapDot tmp_mm[MW_MAX_MM_DOTS];
    MwConeScreen tmp_cone[MW_MAX_CONES];
    MwRingScreen tmp_ring[MW_MAX_RINGS];
    MwCursorScreen tmp_cur;
    uint32_t ov_n, lbl_n, pop_n, beam_n, mm_n, cone_n, ring_n;
    (void)env; (void)cls;
    if (g_last_ms > 0.0) {
        g_fps_acc += (t - g_last_ms);
        g_fps_n++;
        if (g_fps_acc >= 500.0) {
            g_fps = (float)((double)g_fps_n * 1000.0 / g_fps_acc);
            g_fps_acc = 0.0;
            g_fps_n = 0;
        }
    }
    g_last_ms = t;
    if (!g_game_ready || !g_ren) return;

    cdt = dt < 0.0f ? 0.0f : (dt > 0.05f ? 0.05f : dt);
    lx = g_analog_lx; ly = g_analog_ly;
    rx = g_analog_rx; ry = g_analog_ry; lt = g_analog_lt; rt = g_analog_rt;
    mw_game_set_move_input(&g_game, lx, ly);
    if (g_game.phase != MW_PHASE_CINE) {
        if (rx != 0.0f || ry != 0.0f) {
            mk_cam_orbit(&g_game.world.cam, -rx * 2.2f * cdt, ry * 1.4f * cdt);
        }
        if (lt > 0.05f || rt > 0.05f) {
            float dz = (lt - rt) * 1.15f * cdt;
            mk_cam_zoom(&g_game.world.cam, 1.0f + dz);
        }
    }

    {
        static double s_sim_acc = 0.0, s_ren_acc = 0.0, s_snap_acc = 0.0;
        static int s_perf_n = 0;
        static double s_perf_t0 = 0.0;
        double t0, t1, t2, t3;

        t0 = now_ms();
        mw_game_tick(&g_game, dt);
        if (g_game.save_dirty && g_game.phase != MW_PHASE_CINE && g_save_path[0] != '\0') {
            g_game.save_dirty = 0;
            (void)mw_game_save_file(&g_game, g_save_path);
            LOGI("Auto-saved v4 -> %s", g_save_path);
        }
        drain_game_sounds_locked();
        t1 = now_ms();

        if (g_game.tile_colors_dirty) {
            mk_renderer_set_tile_colors(g_ren, g_game.tile_colors, MW_MAP_SZ);
            g_game.tile_colors_dirty = 0;
        }
        if (g_game.entity_tints_dirty) {
            mk_renderer_set_entity_tints(g_ren, g_game.entity_tints, MW_MAX_ENTITIES);
            g_game.entity_tints_dirty = 0;
        }
        ov_n = mw_game_build_overlay(&g_game, g_overlay, 256u);
        mk_renderer_set_overlay(g_ren, g_overlay, ov_n);
        mk_renderer_render(g_ren, &g_game.world, g_vw, g_vh, &rs);
        t2 = now_ms();

        lbl_n  = mw_game_build_labels(&g_game, tmp_lbl, MW_MAX_LABELS);
        pop_n  = mw_game_build_popups(&g_game, tmp_pop, MW_MAX_POPUPS);
        beam_n = mw_game_build_beams(&g_game, tmp_beam, MW_MAX_VFX);
        mm_n   = mw_game_build_minimap(&g_game, tmp_mm, MW_MAX_MM_DOTS);
        cone_n = mw_game_build_cones(&g_game, tmp_cone, MW_MAX_CONES);
        ring_n = mw_game_build_rings(&g_game, tmp_ring, MW_MAX_RINGS);
        (void)mw_game_build_cursor(&g_game, &tmp_cur);
        {
            const MK_Camera3D *cam = &g_game.world.cam;
            int cam_moved = (fabsf(cam->target[0] - g_prev_cam_key[0]) > 0.002f ||
                             fabsf(cam->target[1] - g_prev_cam_key[1]) > 0.002f ||
                             fabsf(cam->target[2] - g_prev_cam_key[2]) > 0.002f ||
                             fabsf(cam->yaw - g_prev_cam_key[3]) > 0.0005f ||
                             fabsf(cam->pitch - g_prev_cam_key[4]) > 0.0005f ||
                             fabsf(cam->distance - g_prev_cam_key[5]) > 0.002f);
            g_prev_cam_key[0] = cam->target[0]; g_prev_cam_key[1] = cam->target[1];
            g_prev_cam_key[2] = cam->target[2]; g_prev_cam_key[3] = cam->yaw;
            g_prev_cam_key[4] = cam->pitch;     g_prev_cam_key[5] = cam->distance;
            int fast_dyn = (cam_moved || pop_n > 0u || beam_n > 0u || g_game.phase == MW_PHASE_CINE ||
                            g_game.alert_active > 0.01f || g_game.combat_move.active ||
                            g_game.explore_vault.active || fabsf(lx) > 0.05f || fabsf(ly) > 0.05f);
            g_overlay_hint = (fast_dyn ? 1 : 0) | ((g_game.phase == MW_PHASE_COMBAT) ? 2 : 0) |
                             ((cone_n > 0u) ? 4 : 0) | (((int)g_game.phase & 7) << 4) |
                             (((int)g_game.last_zone & 31) << 8);
        }
        pthread_mutex_lock(&g_lbl_mtx);
        g_lbl_count = lbl_n;
        if (lbl_n > 0u) memcpy(g_lbl_snap, tmp_lbl, (size_t)lbl_n * sizeof(MwLabel));
        g_pop_count = pop_n;
        if (pop_n > 0u) memcpy(g_pop_snap, tmp_pop, (size_t)pop_n * sizeof(MwPopupScreen));
        g_beam_count = beam_n;
        if (beam_n > 0u) memcpy(g_beam_snap, tmp_beam, (size_t)beam_n * sizeof(MwBeamScreen));
        g_mm_count = mm_n;
        if (mm_n > 0u) memcpy(g_mm_snap, tmp_mm, (size_t)mm_n * sizeof(MwMinimapDot));
        g_cone_count = cone_n;
        if (cone_n > 0u) memcpy(g_cone_snap, tmp_cone, (size_t)cone_n * sizeof(MwConeScreen));
        g_ring_count = ring_n;
        if (ring_n > 0u) memcpy(g_ring_snap, tmp_ring, (size_t)ring_n * sizeof(MwRingScreen));
        g_cursor_snap = tmp_cur;
        pthread_mutex_unlock(&g_lbl_mtx);
        t3 = now_ms();

        s_sim_acc  += (t1 - t0);
        s_ren_acc  += (t2 - t1);
        s_snap_acc += (t3 - t2);
        s_perf_n++;
        if (s_perf_t0 <= 0.0) s_perf_t0 = t3;
        if (t3 - s_perf_t0 >= 1000.0 && s_perf_n > 0) {
            double inv = 1.0 / (double)s_perf_n;
            double fms = (t3 - s_perf_t0) * inv;
            LOGI("PERF ph=%u fps=%.1f fms=%.2f sim=%.2f ren=%.2f snap=%.2f draws=%u tris=%u inst=%u ov=%u path=%u",
                 (unsigned)g_game.phase, 1000.0 / (fms > 0.01 ? fms : 0.01), fms,
                 s_sim_acc * inv, s_ren_acc * inv, s_snap_acc * inv,
                 rs.draw_calls, rs.terrain_tris, rs.instances_drawn, ov_n, (unsigned)rs.active_path);
            s_sim_acc = s_ren_acc = s_snap_acc = 0.0;
            s_perf_n = 0;
            s_perf_t0 = t3;
        }
    }
}

JNIEXPORT jint JNICALL Java_dev_maskward_game_MainActivity_nativeFillLabels(
    JNIEnv *env, jclass cls,
    jfloatArray outX, jfloatArray outY, jfloatArray outHp,
    jintArray outKind, jintArray outAct, jintArray outCov, jintArray outSt, jobjectArray outText
) {
    MwLabel snap[MW_MAX_LABELS];
    uint32_t n;
    jsize cap;
    (void)cls;
    pthread_mutex_lock(&g_lbl_mtx);
    n = g_lbl_count;
    if (n > 0u) memcpy(snap, g_lbl_snap, (size_t)n * sizeof(MwLabel));
    pthread_mutex_unlock(&g_lbl_mtx);

    cap = (*env)->GetArrayLength(env, outX);
    if (cap < 0) return 0;
    if (n > (uint32_t)cap) n = (uint32_t)cap;
    if (n == 0u) return 0;
    {
        jfloat xs[MW_MAX_LABELS], ys[MW_MAX_LABELS], hps[MW_MAX_LABELS];
        jint kinds[MW_MAX_LABELS], acts[MW_MAX_LABELS], covs[MW_MAX_LABELS], sts[MW_MAX_LABELS];
        for (uint32_t i = 0u; i < n; ++i) {
            xs[i] = snap[i].sx; ys[i] = snap[i].sy; hps[i] = snap[i].hp_frac;
            kinds[i] = (jint)snap[i].kind; acts[i] = (jint)snap[i].is_active;
            covs[i] = (jint)(snap[i].cover_tier | (snap[i].cover_mask << 2)); sts[i] = (jint)snap[i].stance;
            jstring s = (*env)->NewStringUTF(env, snap[i].text);
            (*env)->SetObjectArrayElement(env, outText, (jsize)i, s);
            (*env)->DeleteLocalRef(env, s);
        }
        (*env)->SetFloatArrayRegion(env, outX, 0, (jsize)n, xs);
        (*env)->SetFloatArrayRegion(env, outY, 0, (jsize)n, ys);
        (*env)->SetFloatArrayRegion(env, outHp, 0, (jsize)n, hps);
        (*env)->SetIntArrayRegion(env, outKind, 0, (jsize)n, kinds);
        (*env)->SetIntArrayRegion(env, outAct, 0, (jsize)n, acts);
        (*env)->SetIntArrayRegion(env, outCov, 0, (jsize)n, covs);
        (*env)->SetIntArrayRegion(env, outSt, 0, (jsize)n, sts);
    }
    return (jint)n;
}

JNIEXPORT jint JNICALL Java_dev_maskward_game_MainActivity_nativeFillPopups(
    JNIEnv *env, jclass cls,
    jfloatArray outX, jfloatArray outY, jfloatArray outAlpha,
    jintArray outCol, jobjectArray outText
) {
    MwPopupScreen snap[MW_MAX_POPUPS];
    uint32_t n;
    jsize cap;
    (void)cls;
    pthread_mutex_lock(&g_lbl_mtx);
    n = g_pop_count;
    if (n > 0u) memcpy(snap, g_pop_snap, (size_t)n * sizeof(MwPopupScreen));
    pthread_mutex_unlock(&g_lbl_mtx);

    cap = (*env)->GetArrayLength(env, outX);
    if (cap < 0) return 0;
    if (n > (uint32_t)cap) n = (uint32_t)cap;
    if (n == 0u) return 0;
    {
        jfloat xs[MW_MAX_POPUPS], ys[MW_MAX_POPUPS], as[MW_MAX_POPUPS];
        jint cols[MW_MAX_POPUPS];
        for (uint32_t i = 0u; i < n; ++i) {
            xs[i] = snap[i].sx; ys[i] = snap[i].sy; as[i] = snap[i].alpha;
            cols[i] = (jint)snap[i].argb;
            jstring s = (*env)->NewStringUTF(env, snap[i].text);
            (*env)->SetObjectArrayElement(env, outText, (jsize)i, s);
            (*env)->DeleteLocalRef(env, s);
        }
        (*env)->SetFloatArrayRegion(env, outX, 0, (jsize)n, xs);
        (*env)->SetFloatArrayRegion(env, outY, 0, (jsize)n, ys);
        (*env)->SetFloatArrayRegion(env, outAlpha, 0, (jsize)n, as);
        (*env)->SetIntArrayRegion(env, outCol, 0, (jsize)n, cols);
    }
    return (jint)n;
}

JNIEXPORT jint JNICALL Java_dev_maskward_game_MainActivity_nativeFillBeams(
    JNIEnv *env, jclass cls,
    jfloatArray outX0, jfloatArray outY0, jfloatArray outX1, jfloatArray outY1,
    jfloatArray outMx, jfloatArray outMy, jfloatArray outAlpha, jfloatArray outW,
    jintArray outMuz, jintArray outCol
) {
    MwBeamScreen snap[MW_MAX_VFX];
    uint32_t n;
    jsize cap;
    (void)cls;
    pthread_mutex_lock(&g_lbl_mtx);
    n = g_beam_count;
    if (n > 0u) memcpy(snap, g_beam_snap, (size_t)n * sizeof(MwBeamScreen));
    pthread_mutex_unlock(&g_lbl_mtx);

    cap = (*env)->GetArrayLength(env, outX0);
    if (cap < 0) return 0;
    if (n > (uint32_t)cap) n = (uint32_t)cap;
    if (n == 0u) return 0;
    {
        jfloat x0[MW_MAX_VFX], y0[MW_MAX_VFX], x1[MW_MAX_VFX], y1[MW_MAX_VFX];
        jfloat mx[MW_MAX_VFX], my[MW_MAX_VFX], al[MW_MAX_VFX], wd[MW_MAX_VFX];
        jint mz[MW_MAX_VFX], cl[MW_MAX_VFX];
        for (uint32_t i = 0u; i < n; ++i) {
            x0[i] = snap[i].x0; y0[i] = snap[i].y0; x1[i] = snap[i].x1; y1[i] = snap[i].y1;
            mx[i] = snap[i].mx; my[i] = snap[i].my; al[i] = snap[i].alpha; wd[i] = snap[i].width;
            mz[i] = (jint)snap[i].has_muzzle; cl[i] = (jint)snap[i].argb;
        }
        (*env)->SetFloatArrayRegion(env, outX0, 0, (jsize)n, x0);
        (*env)->SetFloatArrayRegion(env, outY0, 0, (jsize)n, y0);
        (*env)->SetFloatArrayRegion(env, outX1, 0, (jsize)n, x1);
        (*env)->SetFloatArrayRegion(env, outY1, 0, (jsize)n, y1);
        (*env)->SetFloatArrayRegion(env, outMx, 0, (jsize)n, mx);
        (*env)->SetFloatArrayRegion(env, outMy, 0, (jsize)n, my);
        (*env)->SetFloatArrayRegion(env, outAlpha, 0, (jsize)n, al);
        (*env)->SetFloatArrayRegion(env, outW, 0, (jsize)n, wd);
        (*env)->SetIntArrayRegion(env, outMuz, 0, (jsize)n, mz);
        (*env)->SetIntArrayRegion(env, outCol, 0, (jsize)n, cl);
    }
    return (jint)n;
}

JNIEXPORT jint JNICALL Java_dev_maskward_game_MainActivity_nativeFillMinimap(
    JNIEnv *env, jclass cls,
    jfloatArray outX, jfloatArray outY, jintArray outCol, jintArray outKind
) {
    MwMinimapDot snap[MW_MAX_MM_DOTS];
    uint32_t n;
    jsize cap;
    (void)cls;
    pthread_mutex_lock(&g_lbl_mtx);
    n = g_mm_count;
    if (n > 0u) memcpy(snap, g_mm_snap, (size_t)n * sizeof(MwMinimapDot));
    pthread_mutex_unlock(&g_lbl_mtx);

    cap = (*env)->GetArrayLength(env, outX);
    if (cap < 0) return 0;
    if (n > (uint32_t)cap) n = (uint32_t)cap;
    if (n == 0u) return 0;
    {
        jfloat xs[MW_MAX_MM_DOTS], ys[MW_MAX_MM_DOTS];
        jint cols[MW_MAX_MM_DOTS], kinds[MW_MAX_MM_DOTS];
        for (uint32_t i = 0u; i < n; ++i) {
            xs[i] = snap[i].nx; ys[i] = snap[i].ny;
            cols[i] = (jint)snap[i].argb; kinds[i] = (jint)snap[i].kind;
        }
        (*env)->SetFloatArrayRegion(env, outX, 0, (jsize)n, xs);
        (*env)->SetFloatArrayRegion(env, outY, 0, (jsize)n, ys);
        (*env)->SetIntArrayRegion(env, outCol, 0, (jsize)n, cols);
        (*env)->SetIntArrayRegion(env, outKind, 0, (jsize)n, kinds);
    }
    return (jint)n;
}

JNIEXPORT jint JNICALL Java_dev_maskward_game_MainActivity_nativeDrainSounds(JNIEnv *env, jclass cls, jintArray outIds) {
    int tmp[MW_MAX_SND_Q];
    uint32_t n;
    jsize cap;
    (void)cls;
    if (g_game_ready) drain_game_sounds_locked();
    cap = (*env)->GetArrayLength(env, outIds);
    if (cap <= 0) return 0;
    pthread_mutex_lock(&g_snd_mtx);
    n = g_snd_n;
    if (n > (uint32_t)cap) n = (uint32_t)cap;
    if (n > 0u) {
        memcpy(tmp, g_snd_buf, (size_t)n * sizeof(int));
        if (n < g_snd_n) memmove(g_snd_buf, g_snd_buf + n, (size_t)(g_snd_n - n) * sizeof(int));
        g_snd_n -= n;
    }
    pthread_mutex_unlock(&g_snd_mtx);
    if (n > 0u) (*env)->SetIntArrayRegion(env, outIds, 0, (jsize)n, tmp);
    return (jint)n;
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeSetAnalog(JNIEnv *env, jclass cls, jfloat rx, jfloat ry, jfloat lt, jfloat rt) {
    (void)env; (void)cls;
    g_analog_rx = rx; g_analog_ry = ry; g_analog_lt = lt; g_analog_rt = rt;
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeSetExploreMove(JNIEnv *env, jclass cls, jfloat lx, jfloat ly) {
    (void)env; (void)cls;
    g_analog_lx = lx; g_analog_ly = ly;
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeOrbit(JNIEnv *env, jclass cls, jfloat dyaw, jfloat dpitch) {
    (void)env; (void)cls;
    if (g_game_ready) mk_cam_orbit(&g_game.world.cam, dyaw, dpitch);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeZoom(JNIEnv *env, jclass cls, jfloat factor) {
    (void)env; (void)cls;
    if (g_game_ready) mk_cam_zoom(&g_game.world.cam, factor);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativePan(JNIEnv *env, jclass cls, jfloat dr, jfloat df) {
    (void)env; (void)cls;
    if (!g_game_ready) return;
    g_game.follow_cam_dirty = 0;
    mk_cam_pan_local(&g_game.world.cam, dr, df, (float)MW_MAP_W, (float)MW_MAP_H);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeTap(JNIEnv *env, jclass cls, jfloat nx, jfloat ny) {
    (void)env; (void)cls;
    if (g_game_ready) (void)mw_game_tap_world(&g_game, nx, ny);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeInteract(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) (void)mw_game_interact(&g_game);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeCloseInfo(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) mw_game_close_info(&g_game);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeAdvanceStory(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) (void)mw_game_advance_story(&g_game);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeSkipPrelude(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) mw_game_skip_prelude(&g_game);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeToggleHelp(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) mw_game_toggle_help(&g_game);
}

JNIEXPORT jint JNICALL Java_dev_maskward_game_MainActivity_nativeGetShowHelp(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    return (g_game_ready && g_game.show_help) ? 1 : 0;
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativePadMove(JNIEnv *env, jclass cls, jint dx, jint dy) {
    (void)env; (void)cls;
    if (!g_game_ready) return;
    if (g_game.phase == MW_PHASE_STORY) {
        const MwStoryBeat *b = mw_story_current(&g_game.story);
        if (!g_game.story.showing_outcome && b && b->kind == MW_BEAT_CHOICE && dy != 0) {
            mw_game_dlg_move(&g_game, dy < 0 ? 1 : -1);
        }
    } else if (g_game.phase == MW_PHASE_COMBAT) {
        mw_game_cursor_move(&g_game, dx, dy);
    }
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativePadConfirm(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) (void)mw_game_cursor_confirm(&g_game);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativePadCancel(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) mw_game_cursor_cancel(&g_game);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativePadFocusUnit(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) mw_game_cursor_focus_unit(&g_game);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativePadNextEnemy(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) mw_game_cursor_next_enemy(&g_game);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativePadPrevEnemy(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) mw_game_cursor_prev_enemy(&g_game);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeCycleSquad(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) (void)mw_game_cycle_squad_unit(&g_game);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeActivateSpecial(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) (void)mw_game_activate_special(&g_game);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeChoose(JNIEnv *env, jclass cls, jint idx) {
    (void)env; (void)cls;
    if (g_game_ready) (void)mw_game_choose_dialogue(&g_game, (uint32_t)idx);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeShift(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) (void)mw_game_activate_shift(&g_game);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeSetAtkMode(JNIEnv *env, jclass cls, jint mode) {
    (void)env; (void)cls;
    if (g_game_ready) mw_game_set_attack_mode(&g_game, (MwAttackMode)mode);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeCycleAtkMode(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) mw_game_cycle_attack_mode(&g_game);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeAmbush(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) (void)mw_game_activate_ambush(&g_game);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeBrace(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) (void)mw_game_activate_brace(&g_game);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeMed(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) (void)mw_game_activate_med(&g_game);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeEmp(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) (void)mw_game_activate_emp(&g_game);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeSetSavePath(JNIEnv *env, jclass cls, jstring path) {
    const char *p;
    (void)cls;
    if (!path) return;
    p = (*env)->GetStringUTFChars(env, path, NULL);
    if (p) {
        snprintf(g_save_path, sizeof(g_save_path), "%s", p);
        (*env)->ReleaseStringUTFChars(env, path, p);
    }
}

JNIEXPORT jint JNICALL Java_dev_maskward_game_MainActivity_nativeSaveGame(JNIEnv *env, jclass cls) {
    int ok;
    (void)env; (void)cls;
    if (!g_game_ready || g_save_path[0] == '\0') return 0;
    ok = mw_game_save_file(&g_game, g_save_path);
    LOGI("SaveGame v2 -> %d (%s)", ok, g_save_path);
    return ok ? 1 : 0;
}

JNIEXPORT jint JNICALL Java_dev_maskward_game_MainActivity_nativeLoadGame(JNIEnv *env, jclass cls) {
    int ok;
    (void)env; (void)cls;
    if (!g_game_ready || g_save_path[0] == '\0') return 0;
    ok = mw_game_load_file(&g_game, g_save_path);
    LOGI("LoadGame v2 -> %d (%s)", ok, g_save_path);
    return ok ? 1 : 0;
}

JNIEXPORT jint JNICALL Java_dev_maskward_game_MainActivity_nativeHasSave(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_save_path[0] == '\0') return 0;
    return mw_game_has_save_file(g_save_path) ? 1 : 0;
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeEndTurn(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) (void)mw_game_end_turn(&g_game);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeReset(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) mw_game_reset(&g_game, 0x51A7F00Du);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativePauseOpen(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    mk_pause_open(&g_pause_menu);
    g_pause_action = -1;
    g_pause_last_ms = now_ms();
}

JNIEXPORT jint JNICALL Java_dev_maskward_game_MainActivity_nativePauseStep(
    JNIEnv *env, jclass cls, jint up, jint down, jint confirm, jint cancel, jint start) {
    double t = now_ms();
    float dt = (g_pause_last_ms > 0.0) ? (float)((t - g_pause_last_ms) * 0.001) : 0.0f;
    int act = -1;
    MkPauseResult res;
    (void)env; (void)cls;
    /* RESUME and QUICK SAVE are immediate; RESTART, LOAD and QUIT need confirmation. */
    res = mk_pause_step(&g_pause_menu, dt, 5, (1u << 1) | (1u << 3) | (1u << 4),
                        up, down, confirm, cancel, start, &act);
    g_pause_action = act;
    g_pause_last_ms = t;
    return (jint)res;
}

JNIEXPORT jint JNICALL Java_dev_maskward_game_MainActivity_nativePauseAction(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    return (jint)g_pause_action;
}

JNIEXPORT jint JNICALL Java_dev_maskward_game_MainActivity_nativePauseCursor(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    return (jint)g_pause_menu.cursor;
}

JNIEXPORT jint JNICALL Java_dev_maskward_game_MainActivity_nativePauseConfirmIndex(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    return (jint)g_pause_menu.confirm_idx;
}

JNIEXPORT jfloat JNICALL Java_dev_maskward_game_MainActivity_nativePauseConfirmFraction(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    return (jfloat)mk_pause_confirm_frac(&g_pause_menu);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativePauseTap(JNIEnv *env, jclass cls, jint idx) {
    (void)env; (void)cls;
    mk_pause_queue_tap(&g_pause_menu, (int)idx);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativePauseDisarm(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    mk_pause_queue_disarm(&g_pause_menu);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeRecenter(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) mw_game_recenter_cam(&g_game);
}

JNIEXPORT jint JNICALL Java_dev_maskward_game_MainActivity_nativeGetPhase(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    return g_game_ready ? (jint)g_game.phase : 0;
}

JNIEXPORT jint JNICALL Java_dev_maskward_game_MainActivity_nativeGetDlgCursor(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    return g_game_ready ? (jint)g_game.dlg_cursor : 0;
}

JNIEXPORT jint JNICALL Java_dev_maskward_game_MainActivity_nativeGetCombatState(JNIEnv *env, jclass cls) {
    int st = 0;
    (void)env; (void)cls;
    if (!g_game_ready) return 0;
    {
        uint32_t act = mk_tactical_active_unit(&g_game.world);
        float ap = (act != UINT32_MAX) ? g_game.world.cold[act].ap : 0.0f;
        int maren_alive = (g_game.maren_id != UINT32_MAX &&
                           g_game.world.team[g_game.maren_id] == MK_TEAM_SQUAD &&
                           (g_game.world.flags[g_game.maren_id] & MK_ENT_ALIVE)) ? 1 : 0;
        int nila_alive  = (g_game.nila_id  != UINT32_MAX &&
                           g_game.world.team[g_game.nila_id] == MK_TEAM_SQUAD &&
                           (g_game.world.flags[g_game.nila_id]  & MK_ENT_ALIVE)) ? 1 : 0;
        int sq_alive = 0, en_alive = 0;
        for (uint32_t i = 0u; i < g_game.world.entity_count; ++i) {
            if (!(g_game.world.flags[i] & MK_ENT_ALIVE)) continue;
            if (g_game.world.team[i] == MK_TEAM_SQUAD) sq_alive++;
            else if (g_game.world.team[i] == MK_TEAM_ENEMY) en_alive++;
        }
        st |= ((int)g_game.atk_mode & 3);
        if (mw_game_is_animating(&g_game)) st |= (1 << 2);
        if (act != UINT32_MAX && g_game.world.team[act] == MK_TEAM_SQUAD && ap >= MW_AMBUSH_AP_COST) st |= (1 << 3);
        if (act < MW_MAX_ENTITIES && (g_game.unit_stance[act] & MW_ST_AMBUSH)) st |= (1 << 4);
        if (act != UINT32_MAX && g_game.world.team[act] == MK_TEAM_SQUAD && ap >= MW_BRACE_AP_COST) st |= (1 << 5);
        if (act < MW_MAX_ENTITIES && (g_game.unit_stance[act] & MW_ST_BRACE)) st |= (1 << 6);
        if (maren_alive && ap >= MW_MED_AP_COST) st |= (1 << 7);
        if (maren_alive) st |= (1 << 8);
        st |= ((int)(g_game.shift_charges & 7u) << 9);
        if (g_game.disguised_turns > 0u) st |= (1 << 13);
        if (act == g_game.oran_id) st |= (1 << 14);
        if (g_save_path[0] != '\0' && mw_game_has_save_file(g_save_path)) st |= (1 << 15);
        if (nila_alive) st |= (1 << 16);
        if (nila_alive && ap >= MW_EMP_AP_COST) st |= (1 << 17);
        if (sq_alive > 1) st |= (1 << 18);
        if (en_alive > 0) st |= (1 << 19);
    }
    return (jint)st;
}

JNIEXPORT jobjectArray JNICALL Java_dev_maskward_game_MainActivity_nativeGetExplorePack(JNIEnv *env, jclass cls) {
    jclass strCls = (*env)->FindClass(env, "java/lang/String");
    jobjectArray arr = (*env)->NewObjectArray(env, 8, strCls, NULL);
    char obj[128], obuf[180], bbuf[48];
    float ox = 0.0f, oy = 0.0f, dist = 0.0f;
    (void)cls;
    for (int i = 0; i < 8; ++i) (*env)->SetObjectArrayElement(env, arr, i, (*env)->NewStringUTF(env, ""));
    if (!g_game_ready) return arr;

    mw_game_get_objective(&g_game, &ox, &oy, obj, sizeof(obj));
    if (g_game.oran_id != UINT32_MAX) {
        float dx = ox - g_game.world.px[g_game.oran_id];
        float dy = oy - g_game.world.py[g_game.oran_id];
        dist = sqrtf(dx * dx + dy * dy);
    }
    snprintf(obuf, sizeof(obuf), "OBJ: %s (%.0fm)", obj, dist);
    snprintf(bbuf, sizeof(bbuf), "%s", g_game.zone_banner_timer > 0.0f ? g_game.zone_banner : "");

    (*env)->SetObjectArrayElement(env, arr, 0, (*env)->NewStringUTF(env, obuf));
    if (g_game.nearest_interact >= 0 && (uint32_t)g_game.nearest_interact < g_game.interact_count) {
        char pr[64];
        snprintf(pr, sizeof(pr), "[A]  %s", g_game.interacts[g_game.nearest_interact].label);
        (*env)->SetObjectArrayElement(env, arr, 1, (*env)->NewStringUTF(env, pr));
    }
    (*env)->SetObjectArrayElement(env, arr, 2, (*env)->NewStringUTF(env, bbuf));
    (*env)->SetObjectArrayElement(env, arr, 3, (*env)->NewStringUTF(env, g_game.info_open ? "1" : "0"));
    (*env)->SetObjectArrayElement(env, arr, 4, (*env)->NewStringUTF(env, g_game.info_kicker));
    (*env)->SetObjectArrayElement(env, arr, 5, (*env)->NewStringUTF(env, g_game.info_title));
    (*env)->SetObjectArrayElement(env, arr, 6, (*env)->NewStringUTF(env, g_game.info_body));
    {
        char zc[16];
        snprintf(zc, sizeof(zc), "0x%08x", mw_zone_accent_argb((MwZoneId)g_game.last_zone));
        (*env)->SetObjectArrayElement(env, arr, 7, (*env)->NewStringUTF(env, zc));
    }
    return arr;
}

JNIEXPORT jint JNICALL Java_dev_maskward_game_MainActivity_nativeGetSpeakerAccent(JNIEnv *env, jclass cls) {
    const MwStoryBeat *b;
    (void)env; (void)cls;
    if (!g_game_ready) return (jint)0xFF56B8D8u;
    if (g_game.story.showing_outcome) {
        if (strstr(g_game.story.outcome_title, "WALKS OUT") || strstr(g_game.story.outcome_title, "BREAKS RANKS")) {
            return (jint)0xFFE0525Cu;
        }
        if (strstr(g_game.story.outcome_title, "STEWARDSHIP")) {
            return (jint)0xFF6AB8FFu;
        }
    }
    b = mw_story_current(&g_game.story);
    return b ? (jint)b->accent_argb : (jint)0xFF60E0A8u;
}

JNIEXPORT jstring JNICALL Java_dev_maskward_game_MainActivity_nativeGetHud(JNIEnv *env, jclass cls) {
    char buf[240], core[196];
    (void)cls;
    if (!g_game_ready) return (*env)->NewStringUTF(env, "Loading Maskward...");
    mw_game_build_hud_text(&g_game, core, sizeof(core));
    snprintf(buf, sizeof(buf), "%s  |  %.0f fps", core, g_fps);
    return (*env)->NewStringUTF(env, buf);
}

JNIEXPORT jstring JNICALL Java_dev_maskward_game_MainActivity_nativeGetLog(JNIEnv *env, jclass cls) {
    (void)cls;
    return (*env)->NewStringUTF(env, g_game_ready ? g_game.event_log : "");
}

JNIEXPORT jobjectArray JNICALL Java_dev_maskward_game_MainActivity_nativeGetStoryPack(JNIEnv *env, jclass cls) {
    jclass strCls = (*env)->FindClass(env, "java/lang/String");
    jobjectArray arr = (*env)->NewObjectArray(env, 16, strCls, NULL);
    const MwStoryBeat *b;
    const char *mode = "", *kicker = "", *title = "", *subtitle = "", *prose = "", *cta = "";
    char kbuf[128], pbuf[16], cbuf[192];
    (void)cls;
    for (int i = 0; i < 16; ++i) (*env)->SetObjectArrayElement(env, arr, i, (*env)->NewStringUTF(env, ""));
    if (!g_game_ready || g_game.phase != MW_PHASE_STORY) return arr;
    b = mw_story_current(&g_game.story);
    if (!b) return arr;

    snprintf(pbuf, sizeof(pbuf), "%u", g_game.story.beat_in_scene);
    if (g_game.story.showing_outcome) {
        mode = "OUTCOME";
        snprintf(kbuf, sizeof(kbuf), "CONSEQUENCE  ·  %s", b->title);
        kicker = kbuf;
        title = g_game.story.outcome_title;
        prose = g_game.story.outcome_prose;
        cta = "CONTINUE";
    } else {
        switch (b->kind) {
            case MW_BEAT_PRELUDE:   mode = "PRELUDE";   break;
            case MW_BEAT_TITLE:     mode = "TITLE";     break;
            case MW_BEAT_NARRATION: mode = "NARRATION"; break;
            default:                mode = "CHOICE";    break;
        }
        kicker = b->kicker; title = b->title; subtitle = b->subtitle; prose = b->prose; cta = b->cta;
    }
    (*env)->SetObjectArrayElement(env, arr, 0, (*env)->NewStringUTF(env, mode));
    (*env)->SetObjectArrayElement(env, arr, 1, (*env)->NewStringUTF(env, kicker ? kicker : ""));
    (*env)->SetObjectArrayElement(env, arr, 2, (*env)->NewStringUTF(env, title ? title : ""));
    (*env)->SetObjectArrayElement(env, arr, 3, (*env)->NewStringUTF(env, subtitle ? subtitle : ""));
    (*env)->SetObjectArrayElement(env, arr, 4, (*env)->NewStringUTF(env, prose ? prose : ""));
    (*env)->SetObjectArrayElement(env, arr, 5, (*env)->NewStringUTF(env, cta ? cta : ""));
    (*env)->SetObjectArrayElement(env, arr, 6, (*env)->NewStringUTF(env, pbuf));
    if (!g_game.story.showing_outcome && b->kind == MW_BEAT_CHOICE) {
        for (int i = 0; i < 3; ++i) {
            snprintf(cbuf, sizeof(cbuf), "[%s]  %s", b->choices[i].tag, b->choices[i].label);
            (*env)->SetObjectArrayElement(env, arr, 7 + i, (*env)->NewStringUTF(env, cbuf));
            (*env)->SetObjectArrayElement(env, arr, 10 + i, (*env)->NewStringUTF(env, b->choices[i].good_side));
            (*env)->SetObjectArrayElement(env, arr, 13 + i, (*env)->NewStringUTF(env, b->choices[i].bad_side));
        }
    }
    return arr;
}

JNIEXPORT jstring JNICALL Java_dev_maskward_game_MainActivity_nativeGetSummaryText(JNIEnv *env, jclass cls) {
    char flags[384], squad[240], buf[1536];
    int pos = 0;
    float hp = (g_game_ready && g_game.oran_id != UINT32_MAX) ? g_game.world.hp[g_game.oran_id] : 0.0f;
    (void)cls;
    if (!g_game_ready) return (*env)->NewStringUTF(env, "");
    squad[0] = '\0';
    if (g_game.story.flags & MW_FLAG_ALLY_TAREK) {
        pos += snprintf(squad + pos, sizeof(squad) - (size_t)pos, "%sTarek: %s", pos ? " · " : "",
                        (g_game.story.flags & MW_FLAG_TAREK_LEFT) ? "walked out" :
                        (g_game.tarek_id != UINT32_MAX && (g_game.world.flags[g_game.tarek_id] & MK_ENT_ALIVE) ? "survived" : "fell"));
    }
    if (g_game.story.flags & MW_FLAG_ALLY_MAREN) {
        pos += snprintf(squad + pos, sizeof(squad) - (size_t)pos, "%sMaren: %s", pos ? " · " : "",
                        (g_game.story.flags & MW_FLAG_MAREN_LEFT) ? "walked out" :
                        (g_game.maren_id != UINT32_MAX && (g_game.world.flags[g_game.maren_id] & MK_ENT_ALIVE) ? "survived" : "fell"));
    }
    if (g_game.story.flags & MW_FLAG_ALLY_NILA) {
        pos += snprintf(squad + pos, sizeof(squad) - (size_t)pos, "%sNila: %s", pos ? " · " : "",
                        (g_game.nila_id != UINT32_MAX && (g_game.world.flags[g_game.nila_id] & MK_ENT_ALIVE) ? "survived" : "fell"));
    }
    if (g_game.story.flags & MW_FLAG_ALLY_SOREN) {
        pos += snprintf(squad + pos, sizeof(squad) - (size_t)pos, "%sSoren: %s", pos ? " · " : "",
                        (g_game.soren_id != UINT32_MAX && (g_game.world.flags[g_game.soren_id] & MK_ENT_ALIVE) ? "survived" : "fell"));
    }
    if (pos == 0) snprintf(squad, sizeof(squad), "Solo run");

    mw_story_flag_summary(g_game.story.flags, flags, sizeof(flags));
    if (g_game.outcome == MW_OUTCOME_CAPTURED) {
        snprintf(buf, sizeof(buf),
                 "CAPTURED IN %s\n"
                 "Districts cleared: %u/%u  ·  Lore: %u/%u  ·  Enemies down: %u\n"
                 "Squad: %s\n"
                 "Stance: %s  (Autonomy %+d · Conscience %+d · Alert %+d)\n"
                 "Decisions: %s",
                 mw_zone_name((MwZoneId)g_game.last_zone),
                 g_game.enc_cleared_count, MW_ENC_COUNT,
                 mw_story_lore_count(&g_game.story), MW_LORE_COUNT, g_game.enemies_killed,
                 squad, mw_story_stance_label(g_game.story.autonomy),
                 g_game.story.autonomy, g_game.story.conscience, g_game.story.alert,
                 flags[0] ? flags : "None");
    } else {
        MwEndingId eid = (MwEndingId)g_game.story.ending_id;
        snprintf(buf, sizeof(buf),
                 "%s\n\n%s\n\n"
                 "Oran HP: %.0f  ·  Districts: %u/%u  ·  Lore: %u/%u  ·  Enemies down: %u  ·  Upgrades: %u\n"
                 "Squad: %s\n"
                 "Stance: %s  (Autonomy %+d · Conscience %+d · Alert %+d)\n"
                 "Choices: %s",
                 mw_story_ending_title(eid),
                 mw_story_ending_prose(eid, g_game.story.flags),
                 hp, g_game.enc_cleared_count, MW_ENC_COUNT,
                 mw_story_lore_count(&g_game.story), MW_LORE_COUNT,
                 g_game.enemies_killed, g_game.voss_tier,
                 squad, mw_story_stance_label(g_game.story.autonomy),
                 g_game.story.autonomy, g_game.story.conscience, g_game.story.alert,
                 flags[0] ? flags : "None");
    }
    return (*env)->NewStringUTF(env, buf);
}

JNIEXPORT jint JNICALL Java_dev_maskward_game_MainActivity_nativeFillCones(
    JNIEnv *env, jclass cls,
    jintArray outCounts, jfloatArray outX, jfloatArray outY,
    jfloatArray outAlpha, jfloatArray outAlert, jintArray outCol
) {
    MwConeScreen snap[MW_MAX_CONES];
    uint32_t n;
    jsize cap;
    (void)cls;
    pthread_mutex_lock(&g_lbl_mtx);
    n = g_cone_count;
    if (n > 0u) memcpy(snap, g_cone_snap, (size_t)n * sizeof(MwConeScreen));
    pthread_mutex_unlock(&g_lbl_mtx);
    cap = (*env)->GetArrayLength(env, outCounts);
    if (cap < 0) return 0;
    if (n > (uint32_t)cap) n = (uint32_t)cap;
    if (n == 0u) return 0;
    {
        jint counts[MW_MAX_CONES], cols[MW_MAX_CONES];
        jfloat xs[MW_MAX_CONES * MW_CONE_PTS], ys[MW_MAX_CONES * MW_CONE_PTS];
        jfloat alphas[MW_MAX_CONES], alerts[MW_MAX_CONES];
        for (uint32_t i = 0u; i < n; ++i) {
            uint32_t pc = snap[i].pt_count <= MW_CONE_PTS ? snap[i].pt_count : MW_CONE_PTS;
            counts[i] = (jint)pc;
            alphas[i] = snap[i].alpha;
            alerts[i] = snap[i].alert;
            cols[i] = (jint)snap[i].argb;
            for (uint32_t p = 0u; p < MW_CONE_PTS; ++p) {
                uint32_t dst = i * MW_CONE_PTS + p;
                xs[dst] = p < pc ? snap[i].sx[p] : 0.0f;
                ys[dst] = p < pc ? snap[i].sy[p] : 0.0f;
            }
        }
        (*env)->SetIntArrayRegion(env, outCounts, 0, (jsize)n, counts);
        (*env)->SetFloatArrayRegion(env, outX, 0, (jsize)(n * MW_CONE_PTS), xs);
        (*env)->SetFloatArrayRegion(env, outY, 0, (jsize)(n * MW_CONE_PTS), ys);
        (*env)->SetFloatArrayRegion(env, outAlpha, 0, (jsize)n, alphas);
        (*env)->SetFloatArrayRegion(env, outAlert, 0, (jsize)n, alerts);
        (*env)->SetIntArrayRegion(env, outCol, 0, (jsize)n, cols);
    }
    return (jint)n;
}

JNIEXPORT jint JNICALL Java_dev_maskward_game_MainActivity_nativeFillRings(
    JNIEnv *env, jclass cls,
    jintArray outCounts, jfloatArray outX, jfloatArray outY,
    jfloatArray outCx, jfloatArray outCy, jfloatArray outAlpha,
    jintArray outKind, jfloatArray outAlert, jobjectArray outLabels
) {
    MwRingScreen snap[MW_MAX_RINGS];
    uint32_t n;
    jsize cap;
    (void)cls;
    pthread_mutex_lock(&g_lbl_mtx);
    n = g_ring_count;
    if (n > 0u) memcpy(snap, g_ring_snap, (size_t)n * sizeof(MwRingScreen));
    pthread_mutex_unlock(&g_lbl_mtx);
    cap = (*env)->GetArrayLength(env, outCounts);
    if (cap < 0) return 0;
    if (n > (uint32_t)cap) n = (uint32_t)cap;
    if (n == 0u) return 0;
    {
        jint counts[MW_MAX_RINGS], kinds[MW_MAX_RINGS];
        jfloat xs[MW_MAX_RINGS * MW_RING_SEG], ys[MW_MAX_RINGS * MW_RING_SEG];
        jfloat cxs[MW_MAX_RINGS], cys[MW_MAX_RINGS], alphas[MW_MAX_RINGS], alerts[MW_MAX_RINGS];
        for (uint32_t i = 0u; i < n; ++i) {
            uint32_t pc = snap[i].pt_count <= MW_RING_SEG ? snap[i].pt_count : MW_RING_SEG;
            counts[i] = (jint)pc;
            cxs[i] = snap[i].cx; cys[i] = snap[i].cy;
            alphas[i] = snap[i].alpha;
            kinds[i] = (jint)snap[i].kind;
            alerts[i] = snap[i].alert;
            for (uint32_t p = 0u; p < MW_RING_SEG; ++p) {
                uint32_t dst = i * MW_RING_SEG + p;
                xs[dst] = p < pc ? snap[i].sx[p] : 0.0f;
                ys[dst] = p < pc ? snap[i].sy[p] : 0.0f;
            }
            jstring s = (*env)->NewStringUTF(env, snap[i].label);
            (*env)->SetObjectArrayElement(env, outLabels, (jsize)i, s);
            (*env)->DeleteLocalRef(env, s);
        }
        (*env)->SetIntArrayRegion(env, outCounts, 0, (jsize)n, counts);
        (*env)->SetFloatArrayRegion(env, outX, 0, (jsize)(n * MW_RING_SEG), xs);
        (*env)->SetFloatArrayRegion(env, outY, 0, (jsize)(n * MW_RING_SEG), ys);
        (*env)->SetFloatArrayRegion(env, outCx, 0, (jsize)n, cxs);
        (*env)->SetFloatArrayRegion(env, outCy, 0, (jsize)n, cys);
        (*env)->SetFloatArrayRegion(env, outAlpha, 0, (jsize)n, alphas);
        (*env)->SetIntArrayRegion(env, outKind, 0, (jsize)n, kinds);
        (*env)->SetFloatArrayRegion(env, outAlert, 0, (jsize)n, alerts);
    }
    return (jint)n;
}

JNIEXPORT jobjectArray JNICALL Java_dev_maskward_game_MainActivity_nativeGetCinePack(JNIEnv *env, jclass cls) {
    jclass strCls = (*env)->FindClass(env, "java/lang/String");
    jobjectArray arr = (*env)->NewObjectArray(env, 5, strCls, NULL);
    char lb[16], col[16];
    (void)cls;
    for (int i = 0; i < 5; ++i) (*env)->SetObjectArrayElement(env, arr, i, (*env)->NewStringUTF(env, ""));
    if (!g_game_ready) return arr;
    snprintf(lb, sizeof(lb), "%.3f", g_game.cine_letterbox);
    snprintf(col, sizeof(col), "%u", g_game.cine_strap_argb);
    (*env)->SetObjectArrayElement(env, arr, 0, (*env)->NewStringUTF(env, g_game.phase == MW_PHASE_CINE ? "1" : "0"));
    (*env)->SetObjectArrayElement(env, arr, 1, (*env)->NewStringUTF(env, lb));
    (*env)->SetObjectArrayElement(env, arr, 2, (*env)->NewStringUTF(env, g_game.cine_strap_title));
    (*env)->SetObjectArrayElement(env, arr, 3, (*env)->NewStringUTF(env, g_game.cine_strap_sub));
    (*env)->SetObjectArrayElement(env, arr, 4, (*env)->NewStringUTF(env, col));
    return arr;
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeSkipCine(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) mw_game_skip_cine(&g_game);
}

JNIEXPORT void JNICALL Java_dev_maskward_game_MainActivity_nativeShowDossier(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    if (g_game_ready) mw_game_show_dossier(&g_game);
}

JNIEXPORT jint JNICALL Java_dev_maskward_game_MainActivity_nativeFillCursor(
    JNIEnv *env, jclass cls,
    jfloatArray outQuad, jfloatArray outCenter,
    jfloatArray outPathX, jfloatArray outPathY,
    jintArray outMeta, jobjectArray outLabel,
    jintArray outEdges, jfloatArray outSightPts, jintArray outSightMeta
) {
    MwCursorScreen snap;
    (void)cls;
    pthread_mutex_lock(&g_lbl_mtx);
    snap = g_cursor_snap;
    pthread_mutex_unlock(&g_lbl_mtx);
    if (!snap.active) return 0;
    {
        jfloat quad[8] = {
            snap.qx[0], snap.qy[0], snap.qx[1], snap.qy[1],
            snap.qx[2], snap.qy[2], snap.qx[3], snap.qy[3]
        };
        jfloat cen[2] = { snap.cx, snap.cy };
        uint32_t pc = snap.path_count <= MW_MAX_PATH_PTS ? snap.path_count : MW_MAX_PATH_PTS;
        uint32_t sc = snap.sight_count <= MW_MAX_SIGHT_LINES ? snap.sight_count : MW_MAX_SIGHT_LINES;
        jint meta[6] = {
            (jint)snap.action, (jint)snap.cover_tier, (jint)snap.affordable,
            (jint)snap.argb, (jint)pc, (jint)sc
        };
        jint edges[4] = {
            (jint)snap.edge_cov[0], (jint)snap.edge_cov[1],
            (jint)snap.edge_cov[2], (jint)snap.edge_cov[3]
        };
        (*env)->SetFloatArrayRegion(env, outQuad, 0, 8, quad);
        (*env)->SetFloatArrayRegion(env, outCenter, 0, 2, cen);
        if (pc > 0u) {
            (*env)->SetFloatArrayRegion(env, outPathX, 0, (jsize)pc, snap.px);
            (*env)->SetFloatArrayRegion(env, outPathY, 0, (jsize)pc, snap.py);
        }
        (*env)->SetIntArrayRegion(env, outMeta, 0, 6, meta);
        (*env)->SetIntArrayRegion(env, outEdges, 0, 4, edges);
        if (sc > 0u) {
            jfloat spts[MW_MAX_SIGHT_LINES * 4u];
            jint smeta[MW_MAX_SIGHT_LINES];
            for (uint32_t i = 0u; i < sc; ++i) {
                spts[i * 4u + 0u] = snap.sight[i].x0;
                spts[i * 4u + 1u] = snap.sight[i].y0;
                spts[i * 4u + 2u] = snap.sight[i].x1;
                spts[i * 4u + 3u] = snap.sight[i].y1;
                smeta[i] = (jint)((snap.sight[i].clear ? 1 : 0) |
                                  (snap.sight[i].flank ? 2 : 0) |
                                  (((int)snap.sight[i].cov_tier & 3) << 2) |
                                  (snap.sight[i].primary ? 16 : 0) |
                                  (((int)snap.sight[i].dir & 7) << 5) |
                                  (((int)snap.sight[i].lean & 3) << 8));
            }
            (*env)->SetFloatArrayRegion(env, outSightPts, 0, (jsize)(sc * 4u), spts);
            (*env)->SetIntArrayRegion(env, outSightMeta, 0, (jsize)sc, smeta);
        }
        {
            jstring s = (*env)->NewStringUTF(env, snap.label);
            (*env)->SetObjectArrayElement(env, outLabel, 0, s);
            (*env)->DeleteLocalRef(env, s);
        }
    }
    return 1;
}
