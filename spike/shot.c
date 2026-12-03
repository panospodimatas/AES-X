/* A picture of the framebuffer (the whole AES screen) as a PNG, for logs and tests: stb_image_write (public
 * domain, as GemX carries it), so neither build needs cairo for it. */
#include <stdlib.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STBI_WRITE_NO_STDIO_LOCALE
#include "stb_image_write.h"

extern void *aesw_screen(unsigned *w, unsigned *h);
extern void aesw_sync(void);

/* BGRX pixels (a DIB's, top row first) as a PNG */
int aesw_png_bgrx(const char *path, const unsigned char *fb, unsigned w, unsigned h)
{
    unsigned char *rgb = malloc((size_t)w * h * 3);
    if (!rgb)
        return 1;
    for (size_t i = 0; i < (size_t)w * h; i++) {
        rgb[i * 3] = fb[i * 4 + 2];
        rgb[i * 3 + 1] = fb[i * 4 + 1];
        rgb[i * 3 + 2] = fb[i * 4];
    }
    int ok = stbi_write_png(path, (int)w, (int)h, 3, rgb, (int)w * 3);
    free(rgb);
    return ok ? 0 : 1;
}

int aesw_png(const char *path)
{
    unsigned w, h;
    const unsigned char *fb = aesw_screen(&w, &h);
    unsigned char *rgb = malloc((size_t)w * h * 3);
    if (!rgb)
        return 1;
    aesw_sync();
    for (size_t i = 0; i < (size_t)w * h; i++) {    /* BGRX -> RGB */
        rgb[i * 3] = fb[i * 4 + 2];
        rgb[i * 3 + 1] = fb[i * 4 + 1];
        rgb[i * 3 + 2] = fb[i * 4];
    }
    int ok = stbi_write_png(path, (int)w, (int)h, 3, rgb, (int)w * 3);
    free(rgb);
    return ok ? 0 : 1;
}
