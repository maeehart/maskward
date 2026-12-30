#include "maskward.h"
#include "renderer_gles3.h"

#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <stdio.h>
#include <stdlib.h>

static void save_ppm(const char *path, int w, int h) {
    size_t row = (size_t)w * 3u;
    unsigned char *rgb = (unsigned char *)malloc(row * (size_t)h);
    unsigned char *rgba = (unsigned char *)malloc((size_t)w * (size_t)h * 4u);
    FILE *fp;
    if (!rgb || !rgba) { free(rgb); free(rgba); return; }
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    for (int y = 0; y < h; ++y) {
        int sy = h - 1 - y;
        for (int x = 0; x < w; ++x) {
            size_t si = ((size_t)sy * (size_t)w + (size_t)x) * 4u;
            size_t di = ((size_t)y  * (size_t)w + (size_t)x) * 3u;
            rgb[di + 0] = rgba[si + 0];
            rgb[di + 1] = rgba[si + 1];
            rgb[di + 2] = rgba[si + 2];
        }
    }
    fp = fopen(path, "wb");
    if (fp) {
        fprintf(fp, "P6\n%d %d\n255\n", w, h);
        fwrite(rgb, 1u, row * (size_t)h, fp);
        fclose(fp);
    }
    free(rgb); free(rgba);
}

static void snap_zone(MwGame *g, MK_Renderer *ren, MK_Instance *ov, int w, int h,
                      const char *label, const char *path, float px, float py, float tx, float ty, float tz, float yaw, float dist) {
    MK_RenderStats rs;
    uint32_t ov_n;
    g->world.px[g->oran_id] = px; g->world.py[g->oran_id] = py; g->world.pz[g->oran_id] = mk_sample_ground_z(&g->world, px, py);
    g->world.cam.target[0] = tx; g->world.cam.target[1] = ty; g->world.cam.target[2] = tz + 0.5f;
    g->world.cam.yaw = yaw; g->world.cam.pitch = 0.78f; g->world.cam.distance = dist;
    g->follow_cam_dirty = 0;
    mk_cam_update(&g->world.cam);
    mw_game_tick(g, 0.016f);
    if (g->tile_colors_dirty) { mk_renderer_set_tile_colors(ren, g->tile_colors, MW_MAP_SZ); g->tile_colors_dirty = 0; }
    if (g->entity_tints_dirty) { mk_renderer_set_entity_tints(ren, g->entity_tints, MW_MAX_ENTITIES); g->entity_tints_dirty = 0; }
    ov_n = mw_game_build_overlay(g, ov, 256u);
    mk_renderer_set_overlay(ren, ov, ov_n);
    mk_renderer_render(ren, &g->world, w, h, &rs);
    glFinish();
    save_ppm(path, w, h);
    printf("SHOT %-8s | draws=%u tris=%u err=0x%x\n", label, rs.draw_calls, rs.terrain_tris, glGetError());
}

int main(int argc, char **argv) {
    const char *out_dir = (argc > 1) ? argv[1] : "build";
    const int W = 960, H = 540;
    EGLDisplay dpy; EGLConfig cfg; EGLint ncfg = 0;
    EGLSurface surf = EGL_NO_SURFACE; EGLContext ctx;
    GLuint fbo = 0u, col = 0u, dep = 0u; int use_fbo = 0;
    MK_RenderCaps caps; MK_Renderer *ren; MwGame g; MK_Instance ov[256]; char path[256];
    const EGLint pbuf_cfg[] = {
        EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 24, EGL_NONE
    };
    const EGLint sl_cfg[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 24, EGL_NONE
    };
    const EGLint pb_attr[] = { EGL_WIDTH, W, EGL_HEIGHT, H, EGL_NONE };
    const EGLint ctx_attr[] = { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE };

    dpy = eglGetPlatformDisplay(0x31DD, EGL_DEFAULT_DISPLAY, NULL);
    if (dpy != EGL_NO_DISPLAY && eglInitialize(dpy, NULL, NULL)) {
        use_fbo = 1;
    } else {
        dpy = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        if (dpy == EGL_NO_DISPLAY || !eglInitialize(dpy, NULL, NULL)) {
            fprintf(stderr, "EGL init failed\n"); return 1;
        }
    }
    eglBindAPI(EGL_OPENGL_ES_API);
    if (!eglChooseConfig(dpy, use_fbo ? sl_cfg : pbuf_cfg, &cfg, 1, &ncfg) || ncfg < 1) {
        if (!use_fbo) { fprintf(stderr, "EGL config failed\n"); return 1; }
        cfg = (EGLConfig)0;
    }
    if (!use_fbo) {
        surf = eglCreatePbufferSurface(dpy, cfg, pb_attr);
        if (surf == EGL_NO_SURFACE) return 1;
    }
    ctx = eglCreateContext(dpy, cfg, EGL_NO_CONTEXT, ctx_attr);
    if (ctx == EGL_NO_CONTEXT || !eglMakeCurrent(dpy, surf, surf, ctx)) {
        fprintf(stderr, "EGL context failed\n"); return 1;
    }
    if (use_fbo) {
        glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glGenRenderbuffers(1, &col); glBindRenderbuffer(GL_RENDERBUFFER, col);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, W, H);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, col);
        glGenRenderbuffers(1, &dep); glBindRenderbuffer(GL_RENDERBUFFER, dep);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, W, H);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, dep);
        glViewport(0, 0, W, H);
    }

    if (!mw_game_init(&g, (float)W / (float)H, 0x51A7F00Du)) return 1;
    mw_game_skip_prelude(&g);
    mw_game_skip_cine(&g);
    ren = mk_renderer_create(MW_MAX_INST, MW_MAP_W, MW_MAP_H, &caps);
    if (!ren) { fprintf(stderr, "mk_renderer_create failed\n"); return 1; }
    mk_renderer_set_flags(ren, mk_renderer_get_flags(ren) | MK_RF_SHADOWS | MK_RF_NO_COVER_MARKERS);
    printf("RENDERER: %s | map=%ux%u (%u tiles)\n", caps.renderer_str, MW_MAP_W, MW_MAP_H, MW_MAP_SZ);

    {
        int32_t ox, oy;
        snprintf(path, sizeof(path), "%s/v022_cistern.ppm", out_dir);
        snap_zone(&g, ren, ov, W, H, "cistern", path, 7.5f, 6.0f, 12.5f, 10.5f, 0.0f, -1.10f, 22.0f);

        mw_zone_origin(MW_ZONE_CLINIC, &ox, &oy);
        snprintf(path, sizeof(path), "%s/v022_clinic.ppm", out_dir);
        snap_zone(&g, ren, ov, W, H, "clinic", path, (float)ox + 14.0f, (float)oy + 12.0f, (float)ox + 15.0f, (float)oy + 14.5f, 0.18f, -1.10f, 24.0f);

        mw_zone_origin(MW_ZONE_DRYDOCK, &ox, &oy);
        snprintf(path, sizeof(path), "%s/v022_drydock.ppm", out_dir);
        snap_zone(&g, ren, ov, W, H, "drydock", path, (float)ox + 13.0f, (float)oy + 13.0f, (float)ox + 14.5f, (float)oy + 14.5f, 0.18f, -1.10f, 24.0f);

        mw_zone_origin(MW_ZONE_FOUNDRY, &ox, &oy);
        snprintf(path, sizeof(path), "%s/v022_foundry.ppm", out_dir);
        snap_zone(&g, ren, ov, W, H, "foundry", path, (float)ox + 15.0f, (float)oy + 12.0f, (float)ox + 15.0f, (float)oy + 12.0f, 0.72f, -0.95f, 24.0f);

        mw_zone_origin(MW_ZONE_SPIRE, &ox, &oy);
        snprintf(path, sizeof(path), "%s/v022_spire.ppm", out_dir);
        snap_zone(&g, ren, ov, W, H, "spire", path, (float)ox + 12.5f, (float)oy + 13.5f, (float)ox + 14.5f, (float)oy + 14.5f, 1.08f, -1.10f, 25.0f);

        mw_zone_origin(MW_ZONE_VAULT, &ox, &oy);
        snprintf(path, sizeof(path), "%s/v022_vault.ppm", out_dir);
        snap_zone(&g, ren, ov, W, H, "vault", path, (float)ox + 19.0f, (float)oy + 14.5f, (float)ox + 20.5f, (float)oy + 14.5f, 0.36f, -1.05f, 24.0f);

        mw_zone_origin(MW_ZONE_SKYDOCK, &ox, &oy);
        snprintf(path, sizeof(path), "%s/v022_skydock.ppm", out_dir);
        snap_zone(&g, ren, ov, W, H, "skydock", path, (float)ox + 20.0f, (float)oy + 14.5f, (float)ox + 22.0f, (float)oy + 14.5f, 0.72f, -1.05f, 24.0f);

        /* Close-up 1: Oran actively climbing Foundry 3D stairs (mid-stride!) */
        mw_zone_origin(MW_ZONE_FOUNDRY, &ox, &oy);
        g.world.px[g.oran_id] = (float)ox + 15.5f; g.world.py[g.oran_id] = (float)oy + 5.35f;
        g.world.pz[g.oran_id] = mk_sample_ground_z(&g.world, g.world.px[g.oran_id], g.world.py[g.oran_id]);
        mk_anim_snap_pose(&g.world, g.oran_id);
        for (int i = 0; i < 14; ++i) {
            g.world.py[g.oran_id] += 0.045f;
            g.world.pz[g.oran_id] = mk_sample_ground_z(&g.world, g.world.px[g.oran_id], g.world.py[g.oran_id]);
            g.world.yaw[g.oran_id] = 1.5708f;
            mw_game_tick(&g, 0.025f);
        }
        snprintf(path, sizeof(path), "%s/v022_stairs_climb.ppm", out_dir);
        {
            MK_RenderStats rs;
            uint32_t ov_n;
            g.world.cam.target[0] = (float)ox + 15.5f; g.world.cam.target[1] = (float)oy + 6.0f; g.world.cam.target[2] = 0.72f;
            g.world.cam.yaw = -0.62f; g.world.cam.pitch = 0.56f; g.world.cam.distance = 10.5f;
            g.follow_cam_dirty = 0;
            mk_cam_update(&g.world.cam);
            mw_world_stream_lights(&g.world, &g.wdata, g.world.cam.target[0], g.world.cam.target[1], 1);
            ov_n = mw_game_build_overlay(&g, ov, 256u);
            mk_renderer_set_overlay(ren, ov, ov_n);
            mk_renderer_render(ren, &g.world, W, H, &rs);
            glFinish();
            save_ppm(path, W, H);
            printf("SHOT %-8s | draws=%u tris=%u err=0x%x (act=%u slope=%.2f)\n",
                   "stairs", rs.draw_calls, rs.terrain_tris, glGetError(),
                   (g.world.anim[g.oran_id].packed_h >> 14) & 3u, g.world.anim[g.oran_id].climb_slope);
        }

        /* Close-up 2: Oran mid-run across Sunken Market plaza */
        mw_zone_origin(MW_ZONE_MARKET, &ox, &oy);
        g.world.px[g.oran_id] = (float)ox + 5.2f; g.world.py[g.oran_id] = (float)oy + 12.5f;
        g.world.pz[g.oran_id] = mk_sample_ground_z(&g.world, g.world.px[g.oran_id], g.world.py[g.oran_id]);
        mk_anim_snap_pose(&g.world, g.oran_id);
        for (int i = 0; i < 16; ++i) {
            g.world.px[g.oran_id] += 0.088f;
            g.world.pz[g.oran_id] = mk_sample_ground_z(&g.world, g.world.px[g.oran_id], g.world.py[g.oran_id]);
            g.world.yaw[g.oran_id] = 0.0f;
            mw_game_tick(&g, 0.025f);
        }
        snprintf(path, sizeof(path), "%s/v022_run_closeup.ppm", out_dir);
        {
            MK_RenderStats rs;
            uint32_t ov_n;
            g.world.cam.target[0] = g.world.px[g.oran_id];
            g.world.cam.target[1] = g.world.py[g.oran_id];
            g.world.cam.target[2] = 0.85f;
            g.world.cam.yaw = -1.35f; g.world.cam.pitch = 0.48f; g.world.cam.distance = 9.5f;
            g.follow_cam_dirty = 0;
            mk_cam_update(&g.world.cam);
            mw_world_stream_lights(&g.world, &g.wdata, g.world.cam.target[0], g.world.cam.target[1], 1);
            ov_n = mw_game_build_overlay(&g, ov, 256u);
            mk_renderer_set_overlay(ren, ov, ov_n);
            mk_renderer_render(ren, &g.world, W, H, &rs);
            glFinish();
            save_ppm(path, W, H);
            printf("SHOT %-8s | draws=%u tris=%u err=0x%x (spd=%.2f clip=%u)\n",
                   "run", rs.draw_calls, rs.terrain_tris, glGetError(),
                   g.world.anim[g.oran_id].move_speed, g.world.anim[g.oran_id].active_clip);
        }
    }

    mk_renderer_destroy(ren);
    mw_game_destroy(&g);
    if (use_fbo) { glDeleteRenderbuffers(1, &col); glDeleteRenderbuffers(1, &dep); glDeleteFramebuffers(1, &fbo); }
    eglDestroyContext(dpy, ctx);
    if (surf != EGL_NO_SURFACE) eglDestroySurface(dpy, surf);
    eglTerminate(dpy);
    return 0;
}
