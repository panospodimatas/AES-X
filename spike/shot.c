/* A picture of the framebuffer (the whole AES screen), through cairo, for logs and gates. */
#include <cairo.h>

extern void *aesw_screen(unsigned *w, unsigned *h);

int aesw_png(const char *path)
{
    unsigned w, h;
    void *fb = aesw_screen(&w, &h);
    cairo_surface_t *s = cairo_image_surface_create_for_data(fb, CAIRO_FORMAT_RGB24, (int)w, (int)h, (int)w * 4);
    cairo_status_t r = cairo_surface_write_to_png(s, path);
    cairo_surface_destroy(s);
    return r == CAIRO_STATUS_SUCCESS ? 0 : 1;
}
