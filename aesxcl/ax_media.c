/* AESXCL (A13): a media player's device (TMediaPlayer), told what to do in the words of Windows' MCI ("play from 0 to
 * 2000", "status position").
 * Windows: its own MCI (ax_media_win.c), all that it plays, sound and video.  A web page: the browser's player.
 * Elsewhere: WAV files (PCM, 8 to 32 bits), by ALSA's library, loaded when something plays, or the BSDs' /dev/audio,
 * /dev/dsp; AX_SOUND=null: with no sound at all, in the same time (a test's).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"

struct AxMedia {
    void *dev;
    char error[256];
};

/* the system's half: opened (NULL: ERROR says why), closed, told (0: ERROR says why), its picture's place */
#ifdef _WIN32
void *axm_open(const char *file, const char *type, int shared, char *error, int size);
void axm_close(void *dev);
int axm_command(void *dev, const char *s, char *answer, int n, char *error, int size);
int axm_display(void *dev, int whandle, int shown, int x, int y, int w, int h);
short axg_window(AxControl *c);
#else

static void say(char *to, int size, const char *s)
{
    if (to && size > 0)
        snprintf(to, (size_t)size, "%s", s);
}

/* a word of the command: 1 it is there, and passed */
static int word(const char **s, const char *w)
{
    size_t n = strlen(w);
    while (**s == ' ')
        ++*s;
    for (size_t i = 0; i < n; i++)
        if (tolower((unsigned char)(*s)[i]) != w[i])
            return 0;
    if ((*s)[n] && (*s)[n] != ' ')
        return 0;
    *s += n;
    return 1;
}

static long number(const char **s)
{
    char *end;
    long n = strtol(*s, &end, 10);
    *s = end;
    return n < 0 ? 0 : n;
}

/* what every one of them knows how to do; the rest of a command is by these */
struct player;
static int p_play(struct player *p, long from, long to, int wait, char *error, int size);   /* -1: from here, to the end */
static void p_hold(struct player *p, const char *mode);
static const char *p_mode(struct player *p);
static long p_length(struct player *p);
static long p_position(struct player *p);
static void p_seek(struct player *p, long ms);

static int axm_command(void *dev, const char *s, char *answer, int n, char *error, int size)
{
    struct player *p = dev;
    char num[32];
    say(answer, n, "");
    if (word(&s, "play")) {
        long from = -1, to = -1;
        int wait = 0;
        for (;;) {
            if (word(&s, "from"))
                from = number(&s);
            else if (word(&s, "to"))
                to = number(&s);
            else if (word(&s, "wait"))
                wait = 1;
            else
                break;
        }
        return p_play(p, from, to, wait, error, size);
    }
    if (word(&s, "pause")) {
        if (!strcmp(p_mode(p), "playing"))
            p_hold(p, "paused");
        return 1;
    }
    if (word(&s, "resume"))
        return strcmp(p_mode(p), "paused") ? 1 : p_play(p, -1, -2, 0, error, size);
    if (word(&s, "stop")) {
        p_hold(p, "stopped");
        return 1;
    }
    if (word(&s, "seek") && word(&s, "to")) {
        p_hold(p, "stopped");
        p_seek(p, word(&s, "start") ? 0 : word(&s, "end") ? p_length(p) : number(&s));
        return 1;
    }
    if (word(&s, "set"))                    /* (the time's format: milliseconds alone) */
        return 1;
    if (word(&s, "status")) {
        long v = -1;
        if (word(&s, "mode")) {
            say(answer, n, p_mode(p));
            return 1;
        }
        if (word(&s, "length"))
            v = p_length(p);
        else if (word(&s, "position"))
            v = word(&s, "track") || word(&s, "start") ? 0 : p_position(p);
        else if (word(&s, "number"))        /* of tracks */
            v = 1;
        if (v >= 0) {
            snprintf(num, sizeof(num), "%ld", v);
            say(answer, n, num);
            return 1;
        }
    }
    if (word(&s, "capability")) {
        say(answer, n, word(&s, "can") && word(&s, "play") ? "true" : "false");
        return 1;
    }
    say(error, size, "The driver does not know this command.");
    return 0;
}

static int axm_display(void *dev, int whandle, int shown, int x, int y, int w, int h)
{
    (void)dev, (void)whandle, (void)shown, (void)x, (void)y, (void)w, (void)h;
    return 0;
}

static short axg_window(AxControl *c) { (void)c; return 0; }

#if defined(__EMSCRIPTEN__)
/* ---- a web page: an audio element of the file, which is in the page's memory ------------------------------------ */
#include <emscripten.h>

struct player { int id; };

EM_JS(int, js_open, (const char *file), {
    try {
        const bytes = FS.readFile(UTF8ToString(file));
        const all = Module.axMedia = Module.axMedia || [];
        const a = new Audio(URL.createObjectURL(new Blob([bytes])));
        a.axTo = -1;
        a.axMode = 'stopped';
        a.addEventListener('ended', function () { a.axMode = 'stopped'; });
        a.addEventListener('error', function () { a.axMode = 'not ready'; });
        /* the end of a part: looked at when the browser tells of its time, and whenever the mode is asked for */
        a.axLook = function () {
            if (a.axTo >= 0 && a.axMode === 'playing' && a.currentTime * 1000 >= a.axTo) {
                a.pause();
                a.axMode = 'stopped';
                a.currentTime = a.axTo / 1000;
            }
        };
        a.addEventListener('timeupdate', a.axLook);
        all.push(a);
        return all.length;
    } catch (e) { return 0; }
});
/* its length is known a moment after it was opened: waited for, 5 seconds at most; 0 is a file it cannot play */
EM_ASYNC_JS(int, js_ready, (int id), {
    const a = Module.axMedia[id - 1];
    if (a.readyState < 1 && !a.error)
        await new Promise(function (done) {
            a.addEventListener('loadedmetadata', done);
            a.addEventListener('error', done);
            setTimeout(done, 5000);
        });
    return a.readyState >= 1 && !a.error ? 1 : 0;
});
EM_JS(void, js_close, (int id), {
    const a = Module.axMedia[id - 1];
    if (a) { a.pause(); URL.revokeObjectURL(a.src); Module.axMedia[id - 1] = null; }
});
EM_JS(void, js_play, (int id, int from, int to), {
    const a = Module.axMedia[id - 1];
    if (from >= 0) a.currentTime = from / 1000;
    if (to !== -2) a.axTo = to;
    a.axMode = 'playing';
    a.play().catch(function () { a.axMode = 'stopped'; });
});
EM_JS(void, js_hold, (int id, int paused), {
    const a = Module.axMedia[id - 1];
    a.pause();
    a.axMode = paused ? 'paused' : 'stopped';
});
EM_JS(void, js_seek, (int id, int ms), { Module.axMedia[id - 1].currentTime = ms / 1000; });
EM_JS(int, js_mode, (int id), {
    const a = Module.axMedia[id - 1];
    a.axLook();
    return ['stopped', 'playing', 'paused', 'not ready'].indexOf(a.axMode);
});
EM_JS(int, js_time, (int id, int all), {
    const a = Module.axMedia[id - 1], t = all ? a.duration : a.currentTime;
    return isFinite(t) ? Math.round(t * 1000) : 0;
});

static void *axm_open(const char *file, const char *type, int shared, char *error, int size)
{
    struct player *p = calloc(1, sizeof(*p));
    (void)type, (void)shared;
    if (p && !(p->id = js_open(file))) {
        free(p);
        p = NULL;
    }
    if (!p)
        say(error, size, "Cannot find the specified file.");
    else if (!js_ready(p->id)) {
        js_close(p->id);
        free(p);
        p = NULL;
        say(error, size, "There is no player for this file here.");
    }
    return p;
}

static void axm_close(void *dev) { js_close(((struct player *)dev)->id); free(dev); }

static int p_play(struct player *p, long from, long to, int wait, char *error, int size)
{
    (void)error, (void)size;
    js_play(p->id, (int)from, (int)to);
    while (wait && js_mode(p->id) == 1)
        emscripten_sleep(10);
    return 1;
}

static void p_hold(struct player *p, const char *mode) { js_hold(p->id, *mode == 'p'); }
static const char *p_mode(struct player *p)
{
    static const char *const names[] = { "stopped", "playing", "paused", "not ready" };
    int m = js_mode(p->id);
    return names[m < 0 ? 0 : m];
}
static long p_length(struct player *p) { return js_time(p->id, 1); }
static long p_position(struct player *p) { return js_time(p->id, 0); }
static void p_seek(struct player *p, long ms) { js_seek(p->id, (int)ms); }

#elif defined(AESXCL_TOS)
/* ---- an Atari: none ---------------------------------------------------------------------------------------------- */
struct player { int none; };

static void *axm_open(const char *file, const char *type, int shared, char *error, int size)
{
    (void)file, (void)type, (void)shared;
    say(error, size, "There is no player for this file here.");
    return NULL;
}
static void axm_close(void *dev) { (void)dev; }
static int p_play(struct player *p, long from, long to, int wait, char *error, int size)
{
    (void)p, (void)from, (void)to, (void)wait, (void)error, (void)size;
    return 0;
}
static void p_hold(struct player *p, const char *mode) { (void)p, (void)mode; }
static const char *p_mode(struct player *p) { (void)p; return "not ready"; }
static long p_length(struct player *p) { (void)p; return 0; }
static long p_position(struct player *p) { (void)p; return 0; }
static void p_seek(struct player *p, long ms) { (void)p, (void)ms; }

#else
/* ---- WAV files, by a thread that feeds the sound device ---------------------------------------------------------- */
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <sys/ioctl.h>
#if defined(__NetBSD__) || defined(__OpenBSD__)
#include <sys/audioio.h>
#elif defined(__FreeBSD__) || defined(__DragonFly__)
#include <sys/soundcard.h>
#endif

/* the sound device: 16-bit samples, little-endian */
struct sound {
    int kind;                               /* 0 none, 1 null, 2 ALSA, 3 a BSD's */
    int rate, frame;                        /* frames a second, a frame's bytes */
    void *pcm;
    int fd;
    struct timespec from;                   /* (null) since when it plays, and how much was given */
    int64_t given;
};

static struct {
    void *lib;
    int (*open)(void **, const char *, int, int);
    int (*params)(void *, int, int, unsigned, unsigned, int, unsigned);
    long (*write)(void *, const void *, unsigned long);
    int (*delay)(void *, long *);
    int (*recover)(void *, int, int);
    int (*drop)(void *);
    int (*drain)(void *);
    int (*close)(void *);
} A;

static int alsa(void)
{
    static const char *const names[] = { "open", "set_params", "writei", "delay", "recover", "drop", "drain", "close" };
    void **to[] = { (void **)&A.open, (void **)&A.params, (void **)&A.write, (void **)&A.delay, (void **)&A.recover,
                    (void **)&A.drop, (void **)&A.drain, (void **)&A.close };
    char name[40];
    if (A.lib)
        return 1;
    void *h = dlopen("libasound.so.2", RTLD_NOW | RTLD_LOCAL);
    if (!h)
        return 0;
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        snprintf(name, sizeof(name), "snd_pcm_%s", names[i]);
        if (!(*to[i] = dlsym(h, name))) {
            dlclose(h);
            return 0;
        }
    }
    A.lib = h;
    return 1;
}

static int sound_open(struct sound *s, int rate, int channels)
{
    const char *e = getenv("AX_SOUND");
    memset(s, 0, sizeof(*s));
    s->fd = -1, s->rate = rate, s->frame = 2 * channels;
    if (e && !strcmp(e, "null")) {
        s->kind = 1;
        return 1;
    }
    if (alsa() && A.open(&s->pcm, "default", 0, 0) >= 0) {
        if (A.params(s->pcm, 2 /* S16_LE */, 3 /* interleaved */, (unsigned)channels, (unsigned)rate, 1, 200000) >= 0) {
            s->kind = 2;
            return 1;
        }
        A.close(s->pcm);
        return 0;
    }
#if defined(__NetBSD__) || defined(__OpenBSD__)
    if ((s->fd = open("/dev/audio", O_WRONLY)) >= 0) {
        audio_info_t i;
        AUDIO_INITINFO(&i);
        i.mode = AUMODE_PLAY;
        i.play.sample_rate = (unsigned)rate, i.play.channels = (unsigned)channels;
        i.play.precision = 16, i.play.encoding = AUDIO_ENCODING_SLINEAR_LE;
        if (ioctl(s->fd, AUDIO_SETINFO, &i) == 0) {
            s->kind = 3;
            return 1;
        }
        close(s->fd);
    }
#elif defined(__FreeBSD__) || defined(__DragonFly__)
    if ((s->fd = open("/dev/dsp", O_WRONLY)) >= 0) {
        int format = AFMT_S16_LE, ch = channels, r = rate;
        if (ioctl(s->fd, SNDCTL_DSP_SETFMT, &format) == 0 && format == AFMT_S16_LE &&
            ioctl(s->fd, SNDCTL_DSP_CHANNELS, &ch) == 0 && ch == channels && ioctl(s->fd, SNDCTL_DSP_SPEED, &r) == 0) {
            s->kind = 3;
            return 1;
        }
        close(s->fd);
    }
#endif
    return 0;
}

static int64_t null_played(struct sound *s)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    int64_t us = (int64_t)(t.tv_sec - s->from.tv_sec) * 1000000 + (t.tv_nsec - s->from.tv_nsec) / 1000;
    int64_t n = us * s->rate / 1000000;
    return n < s->given ? n : s->given;
}

/* frames that were given and have not been heard yet */
static long sound_delay(struct sound *s)
{
    long d = 0;
    if (s->kind == 1)
        return (long)(s->given ? s->given - null_played(s) : 0);
    if (s->kind == 2)
        return A.delay(s->pcm, &d) < 0 || d < 0 ? 0 : d;
#if defined(__NetBSD__) || defined(__OpenBSD__)
    audio_info_t i;
    if (s->kind == 3 && ioctl(s->fd, AUDIO_GETBUFINFO, &i) == 0)
        d = (long)i.play.seek / s->frame;
#elif defined(__FreeBSD__) || defined(__DragonFly__)
    int b = 0;
    if (s->kind == 3 && ioctl(s->fd, SNDCTL_DSP_GETODELAY, &b) == 0)
        d = b / s->frame;
#endif
    return d;
}

static void nap(long us)
{
    struct timespec t = { us / 1000000, us % 1000000 * 1000 };
    nanosleep(&t, NULL);
}

static int sound_write(struct sound *s, const unsigned char *b, int frames)
{
    if (s->kind == 1) {
        if (!s->given)
            clock_gettime(CLOCK_MONOTONIC, &s->from);
        s->given += frames;
        while (sound_delay(s) > s->rate / 5)
            nap(5000);
        return 1;
    }
    while (frames > 0) {
        long n = -1;
        if (s->kind == 2) {
            n = A.write(s->pcm, b, (unsigned long)frames);
            if (n < 0 && A.recover(s->pcm, (int)n, 1) >= 0)
                continue;
        } else {
            n = (long)write(s->fd, b, (size_t)frames * (size_t)s->frame);
            if (n < 0 && errno == EINTR)
                continue;
            n = n < 0 ? n : n / s->frame;
        }
        if (n <= 0)
            return 0;
        b += n * s->frame, frames -= (int)n;
    }
    return 1;
}

static void sound_close(struct sound *s)    /* what was not heard yet is not any more */
{
    if (s->kind == 2)
        A.drop(s->pcm), A.close(s->pcm);
    if (s->kind == 3) {
#if defined(__NetBSD__) || defined(__OpenBSD__)
        ioctl(s->fd, AUDIO_FLUSH, NULL);
#elif defined(__FreeBSD__) || defined(__DragonFly__)
        ioctl(s->fd, SNDCTL_DSP_RESET, NULL);
#endif
        close(s->fd);
    }
    s->kind = 0;
}

struct player {
    FILE *f;
    long data;                              /* where the samples begin in the file */
    int64_t frames;                         /* how many there are */
    int rate, channels, bytes;              /* a sample's bytes in the file */
    int real;                               /* they are floating-point numbers */
    pthread_t thread;
    pthread_mutex_t lock;
    pthread_cond_t change;
    int made, quit, playing, paused, want;  /* want: what playing should be */
    int64_t at, end;                        /* the next frame that is given; where it ends */
    struct sound out;
};

#define CHUNK 1024

/* N of the file's frames as 16-bit samples */
static int samples(struct player *p, unsigned char *to, int n)
{
    unsigned char in[CHUNK * 2 * 4];
    int size = p->bytes * p->channels;
    if (fseek(p->f, p->data + (long)(p->at * size), SEEK_SET))
        return 0;
    n = (int)fread(in, (size_t)size, (size_t)n, p->f);
    for (int i = 0; i < n * p->channels; i++) {
        const unsigned char *s = in + i * p->bytes;
        if (p->bytes == 1)                  /* (without a sign) */
            to[2 * i] = 0, to[2 * i + 1] = (unsigned char)(s[0] ^ 0x80);
        else if (p->real) {
            uint32_t u = (uint32_t)s[0] | (uint32_t)s[1] << 8 | (uint32_t)s[2] << 16 | (uint32_t)s[3] << 24;
            float v;
            memcpy(&v, &u, 4);
            int k = v >= 1 ? 32767 : v > -1 ? (int)(v * 32767) : -32767;
            to[2 * i] = (unsigned char)k, to[2 * i + 1] = (unsigned char)((unsigned)k >> 8);
        } else
            to[2 * i] = s[p->bytes - 2], to[2 * i + 1] = s[p->bytes - 1];
    }
    return n;
}

/* (locked) where it is: what has been heard */
static int64_t heard(struct player *p)
{
    int64_t n = p->at - (p->playing ? sound_delay(&p->out) : 0);
    return n < 0 ? 0 : n;
}

static void *feeds(void *data)
{
    struct player *p = data;
    unsigned char b[CHUNK * 2 * 2];
    pthread_mutex_lock(&p->lock);
    while (!p->quit) {
        if (!p->want && p->playing) {       /* held: it is where it was heard */
            p->at = heard(p);
            sound_close(&p->out);
            p->playing = 0;
            pthread_cond_broadcast(&p->change);
        }
        if (!p->playing) {
            pthread_cond_wait(&p->change, &p->lock);
            continue;
        }
        int64_t left = p->end - p->at;
        int n = left > CHUNK ? CHUNK : (int)left;
        if (n > 0 && (n = samples(p, b, n)) > 0) {
            p->at += n;
            pthread_mutex_unlock(&p->lock);
            int ok = sound_write(&p->out, b, n);
            pthread_mutex_lock(&p->lock);
            if (!ok)
                p->want = 0;
            continue;
        }
        if (sound_delay(&p->out) > 0) {     /* all is given: till it has been heard */
            if (p->out.kind == 2 && sound_delay(&p->out) < p->rate / 4) {
                pthread_mutex_unlock(&p->lock);
                A.drain(p->out.pcm);        /* (ALSA begins a short sound only when its buffer is full) */
                pthread_mutex_lock(&p->lock);
            } else {
                pthread_mutex_unlock(&p->lock);
                nap(10000);
                pthread_mutex_lock(&p->lock);
                continue;
            }
        }
        sound_close(&p->out);
        p->playing = p->want = 0;
        pthread_cond_broadcast(&p->change);
    }
    if (p->playing)
        sound_close(&p->out);
    pthread_mutex_unlock(&p->lock);
    return NULL;
}

static uint32_t le(const unsigned char *b, int n)
{
    uint32_t v = 0;
    while (n-- > 0)
        v = v << 8 | b[n];
    return v;
}

static int wav(struct player *p)
{
    unsigned char b[40];
    long at = 12;
    if (fread(b, 1, 12, p->f) != 12 || memcmp(b, "RIFF", 4) || memcmp(b + 8, "WAVE", 4))
        return 0;
    while (!fseek(p->f, at, SEEK_SET) && fread(b, 1, 8, p->f) == 8) {
        uint32_t n = le(b + 4, 4);
        if (!memcmp(b, "fmt ", 4) && n >= 16) {
            size_t got = fread(b, 1, n < 40 ? n : 40, p->f);
            uint32_t kind = le(b, 2);
            if (got < 16)
                return 0;
            if (kind == 0xFFFE && got >= 26)
                kind = le(b + 24, 2);
            p->channels = (int)le(b + 2, 2), p->rate = (int)le(b + 4, 4);
            p->bytes = (int)(le(b + 14, 2) + 7) / 8;
            p->real = kind == 3;
            if ((kind != 1 && kind != 3) || (p->real && p->bytes != 4) || p->bytes < 1 || p->bytes > 4)
                return 0;
        } else if (!memcmp(b, "data", 4)) {
            long all;
            if (p->channels < 1 || p->channels > 2 || p->rate < 1000 || p->rate > 384000)
                return 0;
            p->data = at + 8;
            fseek(p->f, 0, SEEK_END);
            all = ftell(p->f) - p->data;
            p->frames = (all < 0 ? 0 : (uint32_t)all < n ? (int64_t)all : (int64_t)n) / (p->bytes * p->channels);
            return 1;
        }
        if (n > 0x7FFFFF00u || at > 0x7FFFFF00 - (long)n)
            return 0;
        at += 8 + (long)n + (long)(n & 1);
    }
    return 0;
}

static void *axm_open(const char *file, const char *type, int shared, char *error, int size)
{
    struct player *p = calloc(1, sizeof(*p));
    (void)type, (void)shared;
    if (!p)
        return NULL;
    if (!(p->f = fopen(file, "rb")))
        say(error, size, "Cannot find the specified file.");
    else if (!wav(p))
        say(error, size, "There is no player for this file here.");
    else {
        pthread_mutex_init(&p->lock, NULL);
        pthread_cond_init(&p->change, NULL);
        p->end = p->frames;
        return p;
    }
    if (p->f)
        fclose(p->f);
    free(p);
    return NULL;
}

static void axm_close(void *dev)
{
    struct player *p = dev;
    pthread_mutex_lock(&p->lock);
    p->quit = 1;
    pthread_cond_broadcast(&p->change);
    pthread_mutex_unlock(&p->lock);
    if (p->made)
        pthread_join(p->thread, NULL);
    pthread_cond_destroy(&p->change);
    pthread_mutex_destroy(&p->lock);
    fclose(p->f);
    free(p);
}

/* (locked) it does not play any more */
static void held(struct player *p)
{
    p->want = 0;
    while (p->playing) {
        pthread_cond_broadcast(&p->change);
        pthread_cond_wait(&p->change, &p->lock);
    }
}

static int64_t frame_of(struct player *p, long ms)
{
    int64_t n = (int64_t)ms * p->rate / 1000;
    return n > p->frames ? p->frames : n;
}

static int p_play(struct player *p, long from, long to, int wait, char *error, int size)
{
    int ok = 1;
    pthread_mutex_lock(&p->lock);
    held(p);
    p->paused = 0;
    if (from >= 0)
        p->at = frame_of(p, from);
    if (to != -2)                           /* (-2: where it was to end before) */
        p->end = to >= 0 ? frame_of(p, to) : p->frames;
    if (p->at < p->end) {
        if (!(ok = sound_open(&p->out, p->rate, p->channels)))
            say(error, size, "There is no sound device that can play this file.");
        else if (!p->made && pthread_create(&p->thread, NULL, feeds, p)) {
            sound_close(&p->out);
            say(error, size, "Not enough memory for this task.");
            ok = 0;
        } else {
            p->made = p->playing = p->want = 1;
            pthread_cond_broadcast(&p->change);
            while (wait && p->playing)
                pthread_cond_wait(&p->change, &p->lock);
        }
    }
    pthread_mutex_unlock(&p->lock);
    return ok;
}

static void p_hold(struct player *p, const char *mode)
{
    pthread_mutex_lock(&p->lock);
    held(p);
    p->paused = *mode == 'p' && p->at < p->end;
    pthread_mutex_unlock(&p->lock);
}

static const char *p_mode(struct player *p)
{
    pthread_mutex_lock(&p->lock);
    const char *s = p->playing ? "playing" : p->paused ? "paused" : "stopped";
    pthread_mutex_unlock(&p->lock);
    return s;
}

static long p_length(struct player *p) { return (long)(p->frames * 1000 / p->rate); }

static long p_position(struct player *p)
{
    pthread_mutex_lock(&p->lock);
    int64_t n = heard(p);
    pthread_mutex_unlock(&p->lock);
    return (long)(n * 1000 / p->rate);
}

static void p_seek(struct player *p, long ms)
{
    pthread_mutex_lock(&p->lock);
    p->at = frame_of(p, ms);
    p->end = p->frames;
    pthread_mutex_unlock(&p->lock);
}
#endif
#endif

/* ---- the component's side ----------------------------------------------------------------------------------------- */

AxMedia *ax_media_open(const char *file, const char *type, int shared, char *error, int size)
{
    AxMedia *m = calloc(1, sizeof(*m));
    if (error && size > 0)
        *error = 0;
    if (m && !(m->dev = axm_open(file ? file : "", type ? type : "", shared, error, size))) {
        free(m);
        m = NULL;
    }
    return m;
}

void ax_media_close(AxMedia *m)
{
    if (!m)
        return;
    axm_close(m->dev);
    free(m);
}

int ax_media_command(AxMedia *m, const char *command, char *answer, int size)
{
    if (answer && size > 0)
        *answer = 0;
    if (!m)
        return 0;
    m->error[0] = 0;
    return axm_command(m->dev, command, answer, size, m->error, (int)sizeof(m->error));
}

const char *ax_media_error(const AxMedia *m) { return m ? m->error : ""; }

int ax_media_display(AxMedia *m, AxControl *c)
{
    short x = 0, y = 0;
    if (!m)
        return 0;
    if (!c)
        return axm_display(m->dev, 0, 0, 0, 0, 0, 0);
    int w = axg_window(c);
    if (w > 0)
        ax_abs_xy(c, &x, &y);
    return axm_display(m->dev, w, w > 0 && ax_effectively_visible(c), x, y, c->width, c->height);
}
