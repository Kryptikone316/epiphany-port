// SPDX-License-Identifier: GPL-2.0-or-later
/* Datafrog SF3500 glue for Epiphany.
 *
 *  - display: SDL runs on its "dummy" video driver (a plain software surface); every flip
 *    hands that surface to the device's display driver through hwdisp.
 *  - input:   the gamepad (joykey) is turned into SDL key events, so the game's own key
 *    handling stays untouched. A thread samples the pad every few milliseconds so a quick
 *    tap is never lost between two polls of the game.
 *  - audio:   the Mix_* calls Epiphany makes are answered here and mixed in software
 *    (sf3500_mixer -> hwaudio). Music is Ogg Vorbis through stb_vorbis.
 */

#include "sf3500_glue.h"
#include "SDL/SDL_mixer.h"

#include "hwdisp.hpp"
#include "joykey.hpp"
#include "sf3500_mixer.hpp"

#define STB_VORBIS_NO_PUSHDATA_API
#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <vector>

/* ------------------------------------------------------------------ helpers */

static char g_err[256] = "";

static void set_err(const char *what, const char *file)
{
    snprintf(g_err, sizeof(g_err), "%s: %s", what, file ? file : "?");
}

static long long now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000LL + ts.tv_nsec / 1000000LL;
}

static bool read_file(const char *file, std::vector<unsigned char> &out)
{
    FILE *f = fopen(file, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); return false; }
    out.resize((size_t)n);
    size_t got = n ? fread(&out[0], 1, (size_t)n, f) : 0;
    fclose(f);
    return got == (size_t)n;
}

/* ------------------------------------------------------------------ audio */

#define MIX_RATE 48000
#define NUM_CHANNELS 32

struct Mix_Chunk {
    std::vector<int16_t> pcm; /* interleaved stereo S16 at MIX_RATE */
};

struct Mix_Music {
    std::vector<unsigned char> raw; /* the whole .ogg file */
};

struct Channel {
    Sf3500Voice *v;
    bool loop;
    int tag;
};

static bool g_audio = false;
static Channel g_chan[NUM_CHANNELS];
static int g_sfx_vol = MIX_MAX_VOLUME; /* 0..128, SDL_mixer's scale */

static void reap_channels(void)
{
    for (int i = 0; i < NUM_CHANNELS; i++) {
        if (g_chan[i].v && !g_chan[i].loop && !sf3500_voice_playing(g_chan[i].v)) {
            sf3500_voice_destroy(g_chan[i].v);
            g_chan[i].v = NULL;
        }
    }
}

static unsigned rd16(const unsigned char *p) { return p[0] | (p[1] << 8); }
static unsigned rd32(const unsigned char *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((unsigned)p[3] << 24); }

/* RIFF WAVE, PCM, 8 or 16 bit, mono or stereo, any rate -> stereo S16 at MIX_RATE. */
Mix_Chunk *Mix_LoadWAV_RW(SDL_RWops *src, int freesrc)
{
    if (!src) { set_err("no sound source", NULL); return NULL; }
    std::vector<unsigned char> d;
    {
        unsigned char tmp[4096];
        int n;
        while ((n = SDL_RWread(src, tmp, 1, sizeof(tmp))) > 0) d.insert(d.end(), tmp, tmp + n);
    }
    if (freesrc) SDL_RWclose(src);

    if (d.size() < 44 || memcmp(&d[0], "RIFF", 4) != 0 || memcmp(&d[8], "WAVE", 4) != 0) {
        set_err("not a WAV file", NULL);
        return NULL;
    }
    unsigned fmt = 0, chans = 0, rate = 0, bits = 0;
    const unsigned char *data = NULL;
    size_t dlen = 0;
    for (size_t p = 12; p + 8 <= d.size();) {
        unsigned len = rd32(&d[p + 4]);
        const unsigned char *body = &d[p + 8];
        size_t avail = d.size() - (p + 8);
        if (!memcmp(&d[p], "fmt ", 4) && avail >= 16) {
            fmt = rd16(body);
            chans = rd16(body + 2);
            rate = rd32(body + 4);
            bits = rd16(body + 14);
        } else if (!memcmp(&d[p], "data", 4)) {
            data = body;
            dlen = len < avail ? len : avail;
            break;
        }
        p += 8 + len + (len & 1);
    }
    if (fmt != 1 || (bits != 8 && bits != 16) || (chans != 1 && chans != 2) || rate == 0 || !data) {
        set_err("unsupported WAV format", NULL);
        return NULL;
    }

    size_t frames_in = dlen / ((bits / 8) * chans);
    if (frames_in == 0) { set_err("empty WAV", NULL); return NULL; }
    std::vector<int16_t> in(frames_in * 2);
    for (size_t i = 0; i < frames_in; i++) {
        for (unsigned c = 0; c < 2; c++) {
            unsigned sc = (chans == 1) ? 0 : c;
            int v;
            if (bits == 8) v = ((int)data[i * chans + sc] - 128) << 8;
            else v = (int16_t)rd16(data + (i * chans + sc) * 2);
            in[i * 2 + c] = (int16_t)v;
        }
    }

    Mix_Chunk *ch = new Mix_Chunk();
    size_t frames_out = (size_t)((unsigned long long)frames_in * MIX_RATE / rate);
    if (frames_out == 0) frames_out = 1;
    ch->pcm.resize(frames_out * 2);
    for (size_t i = 0; i < frames_out; i++) {
        double pos = (double)i * rate / MIX_RATE;
        size_t i0 = (size_t)pos;
        size_t i1 = i0 + 1 < frames_in ? i0 + 1 : i0;
        double fr = pos - (double)i0;
        for (int c = 0; c < 2; c++) {
            double v = in[i0 * 2 + c] * (1.0 - fr) + in[i1 * 2 + c] * fr;
            ch->pcm[i * 2 + c] = (int16_t)(v + (v < 0 ? -0.5 : 0.5));
        }
    }
    return ch;
}

void Mix_FreeChunk(Mix_Chunk *chunk) { delete chunk; }

int Mix_AllocateChannels(int numchans)
{
    return numchans < 0 ? NUM_CHANNELS : (numchans > NUM_CHANNELS ? NUM_CHANNELS : numchans);
}

int Mix_GroupChannel(int which, int tag)
{
    if (which < 0 || which >= NUM_CHANNELS) return 0;
    g_chan[which].tag = tag;
    return 1;
}

int Mix_GroupChannels(int from, int to, int tag)
{
    int n = 0;
    for (int i = from; i <= to; i++) n += Mix_GroupChannel(i, tag);
    return n;
}

/* First free channel carrying this tag (-1: any channel), or -1 when all are busy. */
int Mix_GroupAvailable(int tag)
{
    reap_channels();
    for (int i = 0; i < NUM_CHANNELS; i++)
        if (!g_chan[i].v && (tag == -1 || g_chan[i].tag == tag)) return i;
    return -1;
}

int Mix_PlayChannel(int channel, Mix_Chunk *chunk, int loops)
{
    if (!g_audio || !chunk || chunk->pcm.empty()) return -1;
    reap_channels();
    if (channel < 0 || channel >= NUM_CHANNELS) {
        channel = -1;
        for (int i = 0; i < NUM_CHANNELS; i++)
            if (!g_chan[i].v) { channel = i; break; }
        if (channel < 0) return -1;
    } else if (g_chan[channel].v) {
        sf3500_voice_destroy(g_chan[channel].v);
        g_chan[channel].v = NULL;
    }
    Sf3500Voice *v = sf3500_voice_create_static(&chunk->pcm[0], (int)(chunk->pcm.size() / 2));
    if (!v) return -1; /* voice pool full: drop the sound */
    sf3500_voice_set_relative(v, true);
    sf3500_voice_set_gain(v, g_sfx_vol / 128.0f);
    sf3500_voice_set_looping(v, loops < 0);
    sf3500_voice_play(v);
    g_chan[channel].v = v;
    g_chan[channel].loop = loops < 0;
    return channel;
}

/* The game only ever sets one volume for every channel (-1) and reads it back. */
int Mix_Volume(int channel, int volume)
{
    int prev = g_sfx_vol;
    if (volume >= 0) {
        g_sfx_vol = volume > MIX_MAX_VOLUME ? MIX_MAX_VOLUME : volume;
        for (int i = 0; i < NUM_CHANNELS; i++)
            if (g_chan[i].v && (channel < 0 || channel == i)) sf3500_voice_set_gain(g_chan[i].v, g_sfx_vol / 128.0f);
    }
    return prev;
}

int Mix_HaltChannel(int channel)
{
    if (channel < 0 || channel >= NUM_CHANNELS || !g_chan[channel].v) return 0;
    sf3500_voice_stop(g_chan[channel].v);
    sf3500_voice_destroy(g_chan[channel].v);
    g_chan[channel].v = NULL;
    g_chan[channel].loop = false;
    return 0;
}

/* ---- music ---- */

struct MusicState {
    Sf3500Voice *voice;
    stb_vorbis *vorbis;
    int channels;
    bool loop;
    Mix_Music *cur;
};
static MusicState g_mus = { NULL, NULL, 2, false, NULL };
static int g_music_vol = MIX_MAX_VOLUME; /* 0..128, SDL_mixer's scale */

static int music_fill(void *ud, int16_t *dst, int frames)
{
    MusicState *m = (MusicState *)ud;
    int n = stb_vorbis_get_samples_short_interleaved(m->vorbis, m->channels, dst, frames * m->channels);
    if (n < frames && m->loop) {
        stb_vorbis_seek_start(m->vorbis);
        n += stb_vorbis_get_samples_short_interleaved(m->vorbis, m->channels, dst + n * m->channels,
                                                      (frames - n) * m->channels);
    }
    return n;
}

static void music_stop(void)
{
    if (g_mus.voice) {
        sf3500_voice_stop(g_mus.voice);
        sf3500_voice_destroy(g_mus.voice); /* before closing the decoder it reads from */
        g_mus.voice = NULL;
    }
    if (g_mus.vorbis) {
        stb_vorbis_close(g_mus.vorbis);
        g_mus.vorbis = NULL;
    }
    g_mus.cur = NULL;
}

Mix_Music *Mix_LoadMUS(const char *file)
{
    Mix_Music *m = new Mix_Music();
    if (!read_file(file, m->raw) || m->raw.empty()) {
        set_err("cannot read music", file);
        delete m;
        return NULL;
    }
    return m;
}

void Mix_FreeMusic(Mix_Music *music)
{
    if (!music) return;
    if (g_mus.cur == music) music_stop();
    delete music;
}

int Mix_PlayMusic(Mix_Music *music, int loops)
{
    if (!g_audio || !music) return -1;
    music_stop();
    int err = 0;
    stb_vorbis *vb = stb_vorbis_open_memory(&music->raw[0], (int)music->raw.size(), &err, NULL);
    if (!vb) { set_err("cannot decode music", NULL); return -1; }
    stb_vorbis_info info = stb_vorbis_get_info(vb);
    g_mus.vorbis = vb;
    g_mus.channels = info.channels;
    g_mus.loop = loops < 0;
    g_mus.cur = music;
    g_mus.voice = sf3500_voice_create_stream(music_fill, &g_mus, (int)info.sample_rate, info.channels);
    if (!g_mus.voice) {
        stb_vorbis_close(vb);
        g_mus.vorbis = NULL;
        g_mus.cur = NULL;
        set_err("no free voice for music", NULL);
        return -1;
    }
    sf3500_voice_set_relative(g_mus.voice, true);
    sf3500_voice_set_looping(g_mus.voice, false); /* looping is done in music_fill */
    sf3500_voice_set_gain(g_mus.voice, g_music_vol / 128.0f);
    sf3500_voice_play(g_mus.voice);
    return 0;
}

int Mix_HaltMusic(void)
{
    music_stop();
    return 0;
}

int Mix_VolumeMusic(int volume)
{
    int prev = g_music_vol;
    if (volume >= 0) {
        g_music_vol = volume > MIX_MAX_VOLUME ? MIX_MAX_VOLUME : volume;
        if (g_mus.voice) sf3500_voice_set_gain(g_mus.voice, g_music_vol / 128.0f);
    }
    return prev;
}

int Mix_OpenAudio(int, Uint16, int, int)
{
    if (g_audio) return 0;
    for (int i = 0; i < NUM_CHANNELS; i++) g_chan[i].tag = -1;
    g_audio = sf3500_mixer_init();
    fprintf(stderr, "epiphany: audio %s\n", g_audio ? "on" : "FAILED (playing without sound)");
    return 0; /* a missing audio path must not stop the game */
}

const char *Mix_GetError(void) { return g_err; }

void Mix_CloseAudio(void)
{
    if (!g_audio) return;
    music_stop();
    for (int i = 0; i < NUM_CHANNELS; i++) Mix_HaltChannel(i);
    sf3500_mixer_deinit();
    g_audio = false;
}

/* ------------------------------------------------------------------ display + input */

static bool g_hw = false;
static bool g_inited = false;
static int g_in_game = 0;

static unsigned read_pad(void);
static int g_hold[8];
static volatile unsigned g_latch = 0;
static unsigned g_ignore = 0; /* buttons held (or just tapped) when the screen changed: dead until let go */

/* A button that was already down when the screen changed (Start that opened the pause menu, A that
 * started a level) must not act again on the new screen. */
void sf3500_set_in_game(int in_game)
{
    if (in_game != g_in_game) {
        g_ignore = read_pad() | g_latch;
        memset(g_hold, 0, sizeof(g_hold)); /* a press stretched over the switch must not carry into the new screen */
    }
    g_in_game = in_game;
}

#ifdef EPIPHANY_TESTHOOKS
#include <utility>
/* Test builds only. EPIPHANY_PAD="ms:mask,ms:mask,..." scripts the gamepad (mask bits as JK_* in
 * joykey.hpp: Left 1, Right 2, Up 4, Down 8, A 0x10, B 0x20, L1 0x40, R1 0x80, X 0x100, Y 0x200,
 * Start 0x400, Select 0x800; a mask holds until the next entry). EPIPHANY_SHOT="ms,ms,..." saves
 * the screen as shot_<ms>.bmp at those times. Times run from the first read. */
static unsigned scripted_pad(void)
{
    static long long t0 = 0;
    static std::vector<std::pair<long long, unsigned> > plan;
    static bool loaded = false;
    if (!loaded) {
        loaded = true;
        t0 = now_ms();
        const char *e = getenv("EPIPHANY_PAD");
        while (e && *e) {
            long long ms = strtoll(e, (char **)&e, 10);
            if (*e == ':') e++;
            unsigned m = (unsigned)strtoul(e, (char **)&e, 0);
            plan.push_back(std::make_pair(ms, m));
            if (*e == ',') e++;
        }
    }
    unsigned cur = 0;
    long long t = now_ms() - t0;
    for (size_t i = 0; i < plan.size(); i++)
        if (plan[i].first <= t) cur = plan[i].second;
    return cur;
}

static void test_shot(SDL_Surface *s)
{
    static long long t0 = 0;
    static std::vector<long long> shots;
    static size_t next = 0;
    static bool loaded = false;
    if (!loaded) {
        loaded = true;
        t0 = now_ms();
        const char *e = getenv("EPIPHANY_SHOT");
        while (e && *e) {
            shots.push_back(strtoll(e, (char **)&e, 10));
            if (*e == ',') e++;
        }
    }
    if (next < shots.size() && now_ms() - t0 >= shots[next]) {
        char name[64];
        snprintf(name, sizeof(name), "shot_%lld.bmp", shots[next]);
        SDL_SaveBMP(s, name);
        next++;
    }
}
#endif

static unsigned read_pad(void)
{
#ifdef EPIPHANY_TESTHOOKS
    if (getenv("EPIPHANY_PAD")) return scripted_pad();
#endif
    return joykey_read();
}

int sf3500_flip(SDL_Surface *s)
{
    if (!s || s != SDL_GetVideoSurface()) return 0; /* off-screen surface: nothing to show */
#ifdef EPIPHANY_TESTHOOKS
    test_shot(s);
#endif
    if (g_hw) hwdisp_present(s->pixels, s->w, s->h, s->pitch);
    return 0;
}

/* The game polls once a frame (a menu: ten times a second) while the pad is refreshed by the
 * system fifty times a second. A thread ORs every sample into a latch, so a tap that begins and
 * ends between two polls is still delivered as a key that is down for one whole poll. */
static volatile int g_thread_run = 0;
static pthread_t g_thread;

static void *pad_thread(void *)
{
    while (g_thread_run) {
        unsigned cur = read_pad();
        if (cur) __sync_fetch_and_or(&g_latch, cur);
        usleep(4000);
    }
    return NULL;
}

enum {
    K_UP, K_DOWN, K_LEFT, K_RIGHT, K_RETURN, K_SPACE, K_P, K_ESCAPE, K_COUNT
};

static_assert(K_COUNT <= 8, "g_hold is sized for eight keys");
static const SDLKey g_sym[K_COUNT] = {
    SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT, SDLK_RETURN, SDLK_SPACE, SDLK_p, SDLK_ESCAPE
};

static bool g_key_down[K_COUNT];
static long long g_pulse_start[K_COUNT], g_pulse_next[K_COUNT], g_pulse_last[K_COUNT];
static bool g_sel_held = false;     /* Select is down and nothing else has claimed it yet */
static bool g_esc_tap = false;      /* send one Escape press (a Select tap in a level) */

static void push_key(SDLKey sym, bool down)
{
    static int keylog = -1;
    if (keylog < 0) keylog = getenv("EPIPHANY_KEYLOG") ? 1 : 0;
    if (keylog) fprintf(stderr, "key %d %s in_game=%d t=%lld\n", (int)sym, down ? "down" : "up", g_in_game, now_ms());
    SDL_Event ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = down ? SDL_KEYDOWN : SDL_KEYUP;
    ev.key.type = ev.type;
    ev.key.state = down ? SDL_PRESSED : SDL_RELEASED;
    ev.key.keysym.sym = sym;
    SDL_PushEvent(&ev);
}

/* Buttons -> keys.
 *  Menus:   D-pad moves, A or Start selects (Return), B is Escape.
 *  A level: D-pad walks, A / B / X / Y snap (Space: eat without moving, and "continue" after
 *           a death), Start pauses (P), a tap on Select gives the level up (Escape).
 *  Anywhere: Select + Start saves the settings and exits. */
void sf3500_pad_update(void)
{
    if (!g_inited) return;
    unsigned cur = read_pad();
    unsigned eff = cur | __sync_fetch_and_and(&g_latch, 0);
    unsigned dead = g_ignore;
    g_ignore &= cur;
    eff &= ~dead;

    bool sel = (eff & (1u << JK_SELECT)) != 0;
    bool start = (eff & (1u << JK_START)) != 0;
    if (sel && start) sf3500_game_exit();

    bool want[K_COUNT];
    memset(want, 0, sizeof(want));
    want[K_UP]    = (eff & (1u << JK_UP)) != 0;
    want[K_DOWN]  = (eff & (1u << JK_DOWN)) != 0;
    want[K_LEFT]  = (eff & (1u << JK_LEFT)) != 0;
    want[K_RIGHT] = (eff & (1u << JK_RIGHT)) != 0;
    bool a = (eff & (1u << JK_A)) != 0;
    bool b = (eff & (1u << JK_B)) != 0;
    bool xy = (eff & ((1u << JK_X) | (1u << JK_Y))) != 0;
    if (g_in_game) {
        want[K_SPACE] = a || b || xy;
        want[K_P] = start;
    } else {
        want[K_RETURN] = a || start;
        want[K_ESCAPE] = b;
    }

    /* Select tap -> Escape, sent when Select is let go (so it can still become Select + Start). */
    if (g_esc_tap) {
        g_esc_tap = false;
        want[K_ESCAPE] = true;
    }
    if (sel) g_sel_held = true;
    else if (g_sel_held) {
        g_sel_held = false;
        if (g_in_game) g_esc_tap = true;
    }

    /* In a level the game looks at the keys once per half tick, and a short tap is down for a single
     * poll. Every press is stretched to two polls so that one of them is always seen. */
    if (g_in_game) {
        for (int k = 0; k < K_COUNT; k++) {
            if (want[k] && !g_key_down[k]) g_hold[k] = 2;
            if (g_hold[k] > 0) { want[k] = true; g_hold[k]--; }
        }
    }

    /* In a menu every key is a pulse: down for one poll, up on the next, whatever the button does in
     * between, so a tap that lasts a little over one menu frame (a tenth of a second) moves one entry,
     * not two. Holding a direction repeats it. In a level the keys follow the buttons. */
    if (!g_in_game) {
        long long t = now_ms();
        for (int k = K_UP; k <= K_RETURN; k++) {
            bool held = want[k];
            want[k] = false;
            if (g_key_down[k]) { /* it was down for the last poll: up now */
                if (!held) g_pulse_start[k] = 0;
            } else if (held) {
                if (!g_pulse_start[k]) {
                    if (t - g_pulse_last[k] >= 180) { /* a second press this soon is contact bounce */
                        g_pulse_start[k] = t;
                        g_pulse_next[k] = t + 600;
                        g_pulse_last[k] = t;
                        want[k] = true;
                    }
                } else if (k != K_RETURN && t >= g_pulse_next[k]) {
                    g_pulse_next[k] = t + 250;
                    g_pulse_last[k] = t;
                    want[k] = true;
                }
            } else {
                g_pulse_start[k] = 0;
            }
        }
    }

    for (int k = 0; k < K_COUNT; k++) {
        if (want[k] != g_key_down[k]) {
            g_key_down[k] = want[k];
            push_key(g_sym[k], want[k]);
        }
    }
}

void sf3500_shutdown(void)
{
    if (!g_inited) return;
    g_inited = false;
    if (g_thread_run) {
        g_thread_run = 0;
        pthread_join(g_thread, NULL);
    }
    Mix_CloseAudio();
    if (g_hw) hwdisp_deinit();
    g_hw = false;
}

void sf3500_init(void)
{
    if (g_inited) return;
    setvbuf(stdout, NULL, _IOLBF, 0);
    setvbuf(stderr, NULL, _IOLBF, 0);
    setenv("SDL_VIDEODRIVER", "dummy", 1);
    setenv("SDL_NOMOUSE", "1", 1);

    g_hw = (hwdisp_init() == 0);
    if (!g_hw) fprintf(stderr, "epiphany: display driver not available, nothing will be shown\n");
    joykey_init();
    g_thread_run = 1;
    pthread_create(&g_thread, NULL, pad_thread, NULL);
    g_inited = true;
    atexit(sf3500_shutdown);
}
