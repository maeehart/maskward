#include "maskward.h"
#include "renderer_gles3.h"

#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    const char *out_dir = (argc > 1) ? argv[1] : "build";
    const int W = 960, H = 540;
    EGLDisplay dpy;
    EGLConfig cfg;
    EGLint ncfg = 0;
    EGLSurface surf = EGL_NO_SURFACE;
    EGLContext ctx;
    GLuint fbo = 0u, col = 0u, dep = 0u;
    int use_fbo = 0;
    MwGame g;
    MK_Renderer *r;
    MK_RenderCaps caps;
    MK_RenderStats rs;
    MK_Instance ov[128];
    char path[256];
    const EGLint pbuf_cfg[] = {
        EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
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

    dpy = eglGetPlatformDisplay(0x31DD /* EGL_PLATFORM_SURFACELESS_MESA */, EGL_DEFAULT_DISPLAY, NULL);
    if (dpy != EGL_NO_DISPLAY && eglInitialize(dpy, NULL, NULL)) {
        use_fbo = 1;
    } else {
        dpy = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        if (dpy == EGL_NO_DISPLAY || !eglInitialize(dpy, NULL, NULL)) {
            fprintf(stderr, "EGL init failed\n");
            return 1;
        }
    }
    eglBindAPI(EGL_OPENGL_ES_API);
    if (!eglChooseConfig(dpy, use_fbo ? sl_cfg : pbuf_cfg, &cfg, 1, &ncfg) || ncfg < 1) {
        if (!use_fbo) {
            fprintf(stderr, "EGL config failed\n");
            return 1;
        }
        cfg = (EGLConfig)0;
    }
    if (!use_fbo) {
        surf = eglCreatePbufferSurface(dpy, cfg, pb_attr);
        if (surf == EGL_NO_SURFACE) return 1;
    }
    ctx = eglCreateContext(dpy, cfg, EGL_NO_CONTEXT, ctx_attr);
    if (ctx == EGL_NO_CONTEXT || !eglMakeCurrent(dpy, surf, surf, ctx)) {
        fprintf(stderr, "EGL context failed\n");
        return 1;
    }
    if (use_fbo) {
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glGenRenderbuffers(1, &col);
        glBindRenderbuffer(GL_RENDERBUFFER, col);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, W, H);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, col);
        glGenRenderbuffers(1, &dep);
        glBindRenderbuffer(GL_RENDERBUFFER, dep);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, W, H);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, dep);
    }

    if (!mw_game_init(&g, (float)W / (float)H, 12345u)) return 1;
    r = mk_renderer_create(MW_MAX_INST, MW_MAP_W, MW_MAP_H, &caps);
    if (!r) return 1;
    printf("RENDERER: %s | %s | profile=%d\n", caps.renderer_str, caps.version_str, (int)caps.profile);

    for (int i = 0; i < 3; ++i) {
        mw_game_tick(&g, 0.016f);
        if (g.tile_colors_dirty) {
            mk_renderer_set_tile_colors(r, g.tile_colors, MW_MAP_W * MW_MAP_H);
            g.tile_colors_dirty = 0;
        }
        if (g.entity_tints_dirty) {
            mk_renderer_set_entity_tints(r, g.entity_tints, MW_MAX_ENTITIES);
            g.entity_tints_dirty = 0;
        }
        mk_renderer_set_overlay(r, ov, mw_game_build_overlay(&g, ov, 128u));
        mk_renderer_render(r, &g.world, W, H, &rs);
    }
    snprintf(path, sizeof(path), "%s/mw_prelude.ppm", out_dir);
    mk_renderer_read_ppm(W, H, path);
    printf("SHOT prelude  | draws=%u tris=%u err=0x%x\n", rs.draw_calls, rs.terrain_tris, (unsigned)glGetError());

    mw_game_skip_prelude(&g);          /* -> 4 (Bootsteps) */
    mw_game_advance_story(&g);         /* -> 5 (Choice 1: Kess) */
    mw_game_choose_dialogue(&g, 0u);   /* BRIBE Kess outcome */
    mw_game_advance_story(&g);         /* -> 6 (Breach narration + flash) */
    mw_game_advance_story(&g);         /* -> 7 (Choice 2: The Breach) */
    for (int i = 0; i < 18; ++i) {
        mw_game_tick(&g, 0.03f);
        if (g.tile_colors_dirty) {
            mk_renderer_set_tile_colors(r, g.tile_colors, MW_MAP_W * MW_MAP_H);
            g.tile_colors_dirty = 0;
        }
        if (g.entity_tints_dirty) {
            mk_renderer_set_entity_tints(r, g.entity_tints, MW_MAX_ENTITIES);
            g.entity_tints_dirty = 0;
        }
        mk_renderer_set_overlay(r, ov, mw_game_build_overlay(&g, ov, 128u));
        mk_renderer_render(r, &g.world, W, H, &rs);
    }
    snprintf(path, sizeof(path), "%s/mw_breach.ppm", out_dir);
    mk_renderer_read_ppm(W, H, path);
    printf("SHOT breach   | draws=%u tris=%u err=0x%x\n", rs.draw_calls, rs.terrain_tris, (unsigned)glGetError());

    mw_game_choose_dialogue(&g, 1u);   /* SAVE MAREN outcome */
    mw_game_advance_story(&g);         /* -> 8 (Engine Dies) */
    mw_game_advance_story(&g);         /* -> 9 (Archon Solis) */
    mw_game_choose_dialogue(&g, 2u);   /* IGNORE outcome */
    mw_game_advance_story(&g);         /* -> COMBAT */
    for (int i = 0; i < 20; ++i) {
        mw_game_tick(&g, 0.03f);
        if (g.tile_colors_dirty) {
            mk_renderer_set_tile_colors(r, g.tile_colors, MW_MAP_W * MW_MAP_H);
            g.tile_colors_dirty = 0;
        }
        if (g.entity_tints_dirty) {
            mk_renderer_set_entity_tints(r, g.entity_tints, MW_MAX_ENTITIES);
            g.entity_tints_dirty = 0;
        }
        mk_renderer_set_overlay(r, ov, mw_game_build_overlay(&g, ov, 128u));
        mk_renderer_render(r, &g.world, W, H, &rs);
    }
    snprintf(path, sizeof(path), "%s/mw_combat.ppm", out_dir);
    mk_renderer_read_ppm(W, H, path);
    printf("SHOT combat   | draws=%u tris=%u err=0x%x\n", rs.draw_calls, rs.terrain_tris, (unsigned)glGetError());

    mk_renderer_destroy(r);
    mw_game_destroy(&g);
    if (use_fbo) {
        glDeleteRenderbuffers(1, &dep);
        glDeleteRenderbuffers(1, &col);
        glDeleteFramebuffers(1, &fbo);
    }
    eglDestroyContext(dpy, ctx);
    if (surf != EGL_NO_SURFACE) eglDestroySurface(dpy, surf);
    eglTerminate(dpy);
    return 0;
}
