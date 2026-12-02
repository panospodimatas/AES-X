/* GemX's sound API, silent here (v_sound only). */
#ifndef AESVCL_WIN_SOUND_H
#define AESVCL_WIN_SOUND_H
#include <stddef.h>
static inline int snd_open(int rate, int ch, int bits) { (void)rate; (void)ch; (void)bits; return -1; }
static inline long snd_write(int s, const void *b, size_t n) { (void)s; (void)b; return (long)n; }
static inline void snd_drain(int s) { (void)s; }
static inline void snd_close(int s) { (void)s; }
#endif
