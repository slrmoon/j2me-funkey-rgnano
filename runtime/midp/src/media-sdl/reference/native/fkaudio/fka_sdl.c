/*
 * FunKey audio engine: SDL 1.2 output driver.
 *
 * FunKey OS routes the default ALSA device through "monocard", a route
 * plugin that adds left and right into the single (right) channel wired to
 * the speaker amplifier. Writing the same sample to both channels would
 * double it and clip, so on that setup each channel gets half the sample;
 * elsewhere (desktop builds) both channels get the full sample.
 *
 * PHONEME_AUDIO_BUFFER  output buffer in samples (default 1024, ~46 ms)
 * PHONEME_AUDIO_SUM     1/0 forces the halving on/off
 */
#include "fka.h"
#include "fka_resample.h"
#include "fka_config.h"

#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>

static int g_muted;

EMSCRIPTEN_KEEPALIVE void fk_web_set_muted(int muted)
{
    fka_lock();
    g_muted = muted != 0;
    fka_unlock();
}
#endif

static int g_open;
static int g_channels;
static int g_sum;
static int g_rate;
static int16_t *g_buf;
static int g_buf_cap;
/* resampler state when the device refused 22050 Hz */
static uint32_t g_phase, g_step;      /* 16.16 */
static int16_t g_prev, g_next;
static int g_have_next;
/* high quality: the 22050 Hz mix goes to a 44100 Hz (or other) device
 * through a windowed sinc; g_hist holds the last FKA_SINC_TAPS samples */
static const int16_t *g_sinc;
static int16_t g_hist[FKA_SINC_TAPS];

static int detect_monocard(void)
{
    char line[256];
    const char *env = FKA_CONFIG("PHONEME_AUDIO_SUM");
    FILE *f;
    int found = 0;
    if (env != NULL && env[0] != '\0') return atoi(env) != 0;
    f = fopen("/etc/asound.conf", "r");
    if (f == NULL) return 0;
    while (!found && fgets(line, sizeof(line), f) != NULL) {
        if (strstr(line, "pcm.!default") != NULL && strstr(line, "monocard") != NULL) found = 1;
    }
    fclose(f);
    return found;
}

static int16_t next_sample(void)
{
    int16_t s;
    fka_render(&s, 1);
    return s;
}

void PhoneMEProfileThread(void);   /* lfjport_profile.c: sample this thread too */

static void callback(void *user, Uint8 *stream, int bytes)
{
    int16_t *out = (int16_t *) stream;
    int frames = bytes / (int) (sizeof(int16_t) * (size_t) g_channels);
    int i;
    (void) user;
    PhoneMEProfileThread();
    if (frames > g_buf_cap) frames = g_buf_cap;

    if (g_rate == FKA_RATE) {
        fka_render(g_buf, frames);
    } else if (g_sinc != NULL) {
        for (i = 0; i < frames; ++i) {
            g_buf[i] = (int16_t) fka_sinc_eval(g_sinc, g_hist, g_phase & 0xffff);
            g_phase += g_step;
            while (g_phase >= 0x10000) {
                g_phase -= 0x10000;
                memmove(g_hist, g_hist + 1, sizeof(g_hist) - sizeof(g_hist[0]));
                g_hist[FKA_SINC_TAPS - 1] = next_sample();
            }
        }
    } else {
        /* linear interpolation, pulling engine samples one at a time is
         * fine: fka_render keeps a frame carry buffer internally */
        for (i = 0; i < frames; ++i) {
            if (!g_have_next) {
                g_prev = next_sample();
                g_next = next_sample();
                g_have_next = 1;
            }
            g_buf[i] = (int16_t) (g_prev + (((int) g_next - g_prev) * (int) (g_phase & 0xffff) >> 16));
            g_phase += g_step;
            while (g_phase >= 0x10000) {
                g_phase -= 0x10000;
                g_prev = g_next;
                g_next = next_sample();
            }
        }
    }

#ifdef __EMSCRIPTEN__
    /* Keep rendering so muted playback advances and delivers its events. */
    if (g_muted) {
        memset(stream, 0, (size_t) bytes);
        return;
    }
#endif

    if (g_channels == 1) {
        memcpy(out, g_buf, sizeof(int16_t) * (size_t) frames);
    } else {
        for (i = 0; i < frames; ++i) {
            int16_t s = g_sum ? (int16_t) (g_buf[i] / 2) : g_buf[i];
            int c;
            for (c = 0; c < g_channels; ++c) *out++ = s;
        }
    }
}

int fka_output_open(void)
{
    SDL_AudioSpec want, got;
    const char *env = FKA_CONFIG("PHONEME_AUDIO_BUFFER");
    int samples = 1024;
    if (g_open) return 0;
    if (env != NULL && atoi(env) >= 128 && atoi(env) <= 8192) samples = atoi(env);
    /* SDL wants a power of two */
    {
        int p = 128;
        while (p < samples) p <<= 1;
        samples = p;
    }
    if (SDL_WasInit(SDL_INIT_AUDIO) == 0 && SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return -1;
    memset(&want, 0, sizeof(want));
    /* high quality: ask for 44100 Hz and convert here. Left to the device
     * layer, 22050 Hz is doubled by repeating samples (SDL 1.2) or read
     * along straight lines (browsers): a copy of the sound above 11 kHz. */
    want.freq = fka_quality_high() ? 44100 : FKA_RATE;
    if (want.freq > FKA_RATE) samples *= 2;     /* the same ~46 ms */
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = (Uint16) samples;
    want.callback = callback;
    if (SDL_OpenAudio(&want, &got) != 0) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return -2;
    }
    if (got.format != AUDIO_S16SYS || got.channels < 1) {
        SDL_CloseAudio();
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return -3;
    }
    g_channels = got.channels;
    g_rate = got.freq;
    g_step = (uint32_t) (((uint64_t) FKA_RATE << 16) / (uint64_t) g_rate);
    g_phase = 0;
    g_have_next = 0;
    g_sinc = fka_quality_high() && g_rate != FKA_RATE ? fka_sinc_table(FKA_RATE, g_rate) : NULL;
    memset(g_hist, 0, sizeof(g_hist));
    g_sum = g_channels == 2 && detect_monocard();
    g_buf_cap = got.samples > 0 ? got.samples * 2 : 8192;
    g_buf = (int16_t *) malloc(sizeof(int16_t) * (size_t) g_buf_cap);
    if (g_buf == NULL) {
        SDL_CloseAudio();
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return -4;
    }
    g_open = 1;
    SDL_PauseAudio(0);
    if (FKA_CONFIG("PHONEME_AUDIO_TRACE") != NULL)
        fprintf(stderr, "fkaudio: %d Hz, %d ch, %d samples, sum=%d\n",
                g_rate, g_channels, got.samples, g_sum);
    return 0;
}

void fka_output_close(void)
{
    if (!g_open) return;
    SDL_PauseAudio(1);
    SDL_CloseAudio();
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    free(g_buf);
    g_buf = NULL;
    g_open = 0;
}

void fka_lock(void)
{
    if (g_open) SDL_LockAudio();
}

void fka_unlock(void)
{
    if (g_open) SDL_UnlockAudio();
}
