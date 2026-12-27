package dev.maskward.game;

import android.content.Context;
import android.media.AudioAttributes;
import android.media.SoundPool;
import android.util.Log;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;

/**
 * Zero-asset procedural PCM synthesizer loaded into SoundPool for low-latency tactical SFX.
 */
final class SoundBank {
    private static final String TAG = "MASKWARD_SFX";
    private static final int SR = 22050;
    private static final int COUNT = 16;

    static final int UI_TICK    = 1;
    static final int UI_CONFIRM = 2;
    static final int SNAP       = 3;
    static final int AIMED      = 4;
    static final int SUPPRESS   = 5;
    static final int AMBUSH     = 6;
    static final int HIT        = 7;
    static final int CRIT       = 8;
    static final int MISS       = 9;
    static final int MOVE       = 10;
    static final int BRACE      = 11;
    static final int SHIFT      = 12;
    static final int HEAL       = 13;
    static final int BREACH     = 14;
    static final int TIDE       = 15;

    private SoundPool pool;
    private final int[] ids = new int[COUNT];
    private volatile boolean ready = false;
    private volatile boolean muted = false;

    SoundBank(Context ctx, boolean startMuted) {
        muted = startMuted;
        AudioAttributes attrs = new AudioAttributes.Builder()
                .setUsage(AudioAttributes.USAGE_GAME)
                .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION)
                .build();
        pool = new SoundPool.Builder()
                .setMaxStreams(8)
                .setAudioAttributes(attrs)
                .build();
        final Context appCtx = ctx.getApplicationContext();
        new Thread(() -> buildAll(appCtx), "mw-sfx-init").start();
    }

    void setMuted(boolean m) {
        muted = m;
    }

    boolean isMuted() {
        return muted;
    }

    void play(int id) {
        if (muted || !ready || pool == null || id <= 0 || id >= COUNT) return;
        int sid = ids[id];
        if (sid != 0) {
            float vol = (id == MOVE) ? 0.18f : (id == UI_TICK ? 0.42f : (id == BREACH ? 0.90f : 0.78f));
            float rate = (id == MOVE) ? (0.90f + (float) Math.random() * 0.22f)
                    : (id == SNAP ? (0.94f + (float) Math.random() * 0.12f) : 1.0f);
            pool.play(sid, vol, vol, 1, 0, rate);
        }
    }

    void release() {
        ready = false;
        if (pool != null) {
            pool.release();
            pool = null;
        }
    }

    private void buildAll(Context ctx) {
        try {
            File dir = new File(ctx.getCacheDir(), "mw_sfx_v2");
            if (!dir.exists() && !dir.mkdirs()) return;
            for (int id = 1; id < COUNT; ++id) {
                File f = new File(dir, "s" + id + ".wav");
                if (!f.exists() || f.length() < 64) {
                    short[] pcm = synth(id);
                    writeWav(f, pcm);
                }
                if (pool != null) {
                    ids[id] = pool.load(f.getAbsolutePath(), 1);
                }
            }
            ready = true;
            Log.i(TAG, "Procedural sound bank ready (" + (COUNT - 1) + " effects)");
        } catch (Throwable t) {
            Log.w(TAG, "SFX init failed: " + t.getMessage());
        }
    }

    private static float clamp(float v) {
        return Math.max(-1.0f, Math.min(1.0f, v));
    }

    private static float softClip(float v) {
        return (float) Math.tanh(v);
    }

    private static float nextNoise(long[] rng) {
        rng[0] = rng[0] * 6364136223846793005L + 1442695040888963407L;
        return ((rng[0] >>> 33) / (float) (1L << 30)) * 2.0f - 1.0f;
    }

    private static void addShotCrack(short[] out, int off, int len, float gain, float pitchMul, long[] rng) {
        float lp = 0f, ph = 0f;
        for (int i = 0; i < len && off + i < out.length; ++i) {
            float t = i / (float) SR;
            float env = (float) Math.exp(-t * 28.0f);
            float n = nextNoise(rng);
            lp += 0.35f * (n - lp);
            float bodyF = (240f * pitchMul) * (float) Math.exp(-t * 14f) + 52f * pitchMul;
            ph += 2.0f * (float) Math.PI * bodyF / SR;
            float s = ((n - lp) * 0.72f + (float) Math.sin(ph) * 0.55f) * env * gain;
            float prev = out[off + i] / 32767.0f;
            out[off + i] = (short) (softClip(prev + s) * 30000.0f);
        }
    }

    private static short[] synth(int id) {
        long[] rng = { 0x123456789ABCDEFL ^ (id * 2654435761L) };
        int n;
        switch (id) {
            case UI_TICK:    n = (int) (SR * 0.045f); break;
            case UI_CONFIRM: n = (int) (SR * 0.095f); break;
            case SNAP:       n = (int) (SR * 0.16f);  break;
            case AIMED:      n = (int) (SR * 0.28f);  break;
            case SUPPRESS:   n = (int) (SR * 0.34f);  break;
            case AMBUSH:     n = (int) (SR * 0.25f);  break;
            case HIT:        n = (int) (SR * 0.14f);  break;
            case CRIT:       n = (int) (SR * 0.24f);  break;
            case MISS:       n = (int) (SR * 0.18f);  break;
            case MOVE:       n = (int) (SR * 0.036f); break;
            case BRACE:      n = (int) (SR * 0.13f);  break;
            case SHIFT:      n = (int) (SR * 0.36f);  break;
            case HEAL:       n = (int) (SR * 0.28f);  break;
            case BREACH:     n = (int) (SR * 0.62f);  break;
            default:         n = (int) (SR * 0.50f);  break;
        }
        short[] pcm = new short[n];
        float ph = 0f, ph2 = 0f, lp = 0f;

        if (id == SNAP) {
            addShotCrack(pcm, 0, n, 1.05f, 1.05f, rng);
            return pcm;
        }
        if (id == AIMED) {
            addShotCrack(pcm, 0, n, 1.35f, 0.72f, rng);
            return pcm;
        }
        if (id == SUPPRESS) {
            int gap = (int) (SR * 0.085f);
            int blen = (int) (SR * 0.11f);
            addShotCrack(pcm, 0, blen, 0.90f, 1.12f, rng);
            addShotCrack(pcm, gap, blen, 0.90f, 1.00f, rng);
            addShotCrack(pcm, gap * 2, blen, 0.95f, 0.92f, rng);
            return pcm;
        }
        if (id == AMBUSH) {
            int pingLen = (int) (SR * 0.08f);
            for (int i = 0; i < pingLen; ++i) {
                float t = i / (float) SR;
                float f = 680f + 780f * (i / (float) pingLen);
                ph += 2.0f * (float) Math.PI * f / SR;
                float s = (float) Math.sin(ph) * (float) Math.exp(-t * 14f) * 0.50f;
                pcm[i] = (short) (clamp(s) * 28000f);
            }
            addShotCrack(pcm, (int) (SR * 0.055f), (int) (SR * 0.18f), 1.15f, 0.98f, rng);
            return pcm;
        }

        for (int i = 0; i < n; ++i) {
            float t = i / (float) SR;
            float u = i / (float) n;
            float s = 0f;
            float noise = nextNoise(rng);
            switch (id) {
                case UI_TICK: {
                    float f = 1150f - 620f * u;
                    ph += 2.0f * (float) Math.PI * f / SR;
                    s = (float) Math.sin(ph) * (float) Math.exp(-t * 68f) * 0.45f;
                    break;
                }
                case UI_CONFIRM: {
                    float f = (u < 0.45f) ? 440f : 587f;
                    ph += 2.0f * (float) Math.PI * f / SR;
                    s = (float) Math.sin(ph) * (float) Math.exp(-t * 22f) * 0.48f;
                    break;
                }
                case HIT: {
                    lp += 0.22f * (noise - lp);
                    float f = 185f * (float) Math.exp(-t * 18f) + 46f;
                    ph += 2.0f * (float) Math.PI * f / SR;
                    s = ((float) Math.sin(ph) * 0.75f + lp * 0.65f) * (float) Math.exp(-t * 24f);
                    break;
                }
                case CRIT: {
                    lp += 0.30f * (noise - lp);
                    float f = 160f * (float) Math.exp(-t * 12f) + 42f;
                    ph += 2.0f * (float) Math.PI * f / SR;
                    ph2 += 2.0f * (float) Math.PI * 880f / SR;
                    s = ((float) Math.sin(ph) * 0.90f + lp * 0.55f + (float) Math.sin(ph2) * 0.32f * (float) Math.exp(-t * 10f))
                            * (float) Math.exp(-t * 14f);
                    break;
                }
                case MISS: {
                    float f = 2200f * (float) Math.exp(-t * 14f) + 420f;
                    ph += 2.0f * (float) Math.PI * f / SR;
                    s = ((float) Math.sin(ph) * 0.45f + noise * 0.14f) * (float) Math.exp(-t * 16f);
                    break;
                }
                case MOVE: {
                    /* Soft crisp damp-stone heel tap (band-passed tick, zero sub-bass boom!) */
                    lp += 0.42f * (noise - lp);
                    float grit = noise - lp;
                    float tapF = 760f - 280f * u;
                    ph += 2.0f * (float) Math.PI * tapF / SR;
                    float env = (float) Math.sin(Math.PI * Math.min(1.0f, u * 5.0f)) * (float) Math.exp(-t * 105f);
                    s = (grit * 0.34f + (float) Math.sin(ph) * 0.24f) * env * 0.55f;
                    break;
                }
                case BRACE: {
                    float f = (u < 0.40f) ? 480f : 720f;
                    ph += 2.0f * (float) Math.PI * f / SR;
                    s = (float) Math.sin(ph) * (float) Math.exp(-t * 22f) * 0.55f + noise * 0.18f * (float) Math.exp(-t * 45f);
                    break;
                }
                case SHIFT: {
                    float mod = (float) Math.sin(2.0f * Math.PI * 19f * t) * 42f;
                    ph += 2.0f * (float) Math.PI * (145f - 55f * u + mod) / SR;
                    s = ((float) Math.sin(ph) * 0.65f + (float) Math.sin(ph * 1.98f) * 0.25f) * (float) Math.sin(Math.PI * u);
                    break;
                }
                case HEAL: {
                    float f = (u < 0.33f) ? 523.25f : (u < 0.66f ? 659.25f : 783.99f);
                    ph += 2.0f * (float) Math.PI * f / SR;
                    s = (float) Math.sin(ph) * (float) Math.sin(Math.PI * u) * 0.55f;
                    break;
                }
                case BREACH: {
                    lp += 0.10f * (noise - lp);
                    float f = 105f * (float) Math.exp(-t * 5.2f) + 28f;
                    ph += 2.0f * (float) Math.PI * f / SR;
                    s = ((float) Math.sin(ph) * 0.95f + lp * 1.15f) * (float) Math.exp(-t * 3.8f);
                    break;
                }
                case TIDE: {
                    lp += 0.08f * (noise - lp);
                    ph += 2.0f * (float) Math.PI * (112f - 28f * u) / SR;
                    float env = (float) Math.sin(Math.PI * u);
                    s = (lp * 0.85f + (float) Math.sin(ph) * 0.42f) * env;
                    break;
                }
                default:
                    break;
            }
            pcm[i] = (short) (softClip(s) * 29000f);
        }
        return pcm;
    }

    private static void writeWav(File f, short[] pcm) throws IOException {
        int dataBytes = pcm.length * 2;
        ByteBuffer buf = ByteBuffer.allocate(44 + dataBytes).order(ByteOrder.LITTLE_ENDIAN);
        buf.put(new byte[] { 'R', 'I', 'F', 'F' });
        buf.putInt(36 + dataBytes);
        buf.put(new byte[] { 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ' });
        buf.putInt(16);
        buf.putShort((short) 1);
        buf.putShort((short) 1);
        buf.putInt(SR);
        buf.putInt(SR * 2);
        buf.putShort((short) 2);
        buf.putShort((short) 16);
        buf.put(new byte[] { 'd', 'a', 't', 'a' });
        buf.putInt(dataBytes);
        for (short s : pcm) buf.putShort(s);
        try (FileOutputStream fos = new FileOutputStream(f)) {
            fos.write(buf.array());
        }
    }
}
