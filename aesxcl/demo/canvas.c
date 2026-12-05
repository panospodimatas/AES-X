/* AESXCL (A6a): canvases -- a bitmap drawn by TCanvas's rules and read back pixel by pixel (lines without their last
 * pixel, a rectangle's right and bottom outside it, pen modes, copy modes, alpha, a gradient, a PNG saved and read
 * again, text measured and wrapped); then a form: a paint box drawing shapes, text in rectangles and a picture, a
 * draw grid whose cells OnDrawCell draws, an image drawn on through its canvas.  It prints what it finds (the tests
 * read it). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"

static AxControl *Form1, *Paint1, *Grid1, *Image1;
static int paints, cells, cells_fixed, cells_selected;

static void check(const char *what, int ok)
{
    printf("%s: %s\n", what, ok ? "ok" : "FAIL");
}

static void bitmap_tests(void)
{
    AxCanvas *b = ax_cv_new(40, 30);
    check("new white", ax_cv_pixel(b, 0, 0) == 0xFFFFFF && ax_cv_pixel(b, 39, 29) == 0xFFFFFF);
    check("outside", ax_cv_pixel(b, 40, 0) == AX_CLNONE);
    ax_cv_pen(b, 0xFF0000, 1, AX_PSSOLID);
    ax_cv_line(b, 0, 0, 10, 0);
    check("line last pixel out", ax_cv_pixel(b, 9, 0) == 0xFF0000 && ax_cv_pixel(b, 10, 0) == 0xFFFFFF);
    ax_cv_pen(b, 0x000000, 1, AX_PSSOLID);
    ax_cv_brush(b, 0x0000FF, AX_BSSOLID);
    ax_cv_rectangle(b, 2, 2, 8, 8);
    check("rectangle", ax_cv_pixel(b, 2, 2) == 0x000000 && ax_cv_pixel(b, 7, 7) == 0x000000 &&
                       ax_cv_pixel(b, 4, 4) == 0x0000FF && ax_cv_pixel(b, 8, 8) == 0xFFFFFF);
    ax_cv_pen_mode(b, AX_PMXOR);
    ax_cv_pen(b, 0xFF0000, 1, AX_PSSOLID);
    ax_cv_line(b, 0, 0, 10, 0);
    check("pen mode xor", ax_cv_pixel(b, 5, 0) == 0x000000);
    ax_cv_pen_mode(b, AX_PMCOPY);
    ax_cv_pen(b, 0x00FF00, 1, AX_PSDOT);
    ax_cv_line(b, 0, 12, 12, 12);
    check("dotted", ax_cv_pixel(b, 0, 12) == 0x00FF00 && ax_cv_pixel(b, 1, 12) == 0xFFFFFF &&
                    ax_cv_pixel(b, 3, 12) == 0x00FF00);
    ax_cv_pen(b, 0x000000, 1, AX_PSCLEAR);
    ax_cv_brush(b, 0x808000, AX_BSSOLID);
    ax_cv_ellipse(b, 20, 0, 40, 20);
    check("ellipse", ax_cv_pixel(b, 30, 10) == 0x808000 && ax_cv_pixel(b, 20, 0) == 0xFFFFFF);
    int tri[] = { 10, 20, 20, 20, 15, 29 };
    ax_cv_brush(b, 0xFF00FF, AX_BSSOLID);
    ax_cv_polygon(b, tri, 3);
    check("polygon", ax_cv_pixel(b, 15, 22) == 0xFF00FF && ax_cv_pixel(b, 10, 28) == 0xFFFFFF);
    ax_cv_fill_alpha(b, 0, 25, 5, 30, 0x80000000);
    check("alpha", ax_cv_pixel(b, 1, 26) == 0x7F7F7F);
    ax_cv_gradient(b, 0, 14, 40, 16, 0x000000, 0xFFFFFF, 0);
    check("gradient", ax_cv_pixel(b, 0, 14) == 0x000000 && ax_cv_pixel(b, 39, 15) == 0xFFFFFF);
    ax_cv_clip(b, 0, 0, 5, 5);
    ax_cv_brush(b, 0x123456, AX_BSSOLID);
    ax_cv_fill_rect(b, 0, 0, 40, 30);
    ax_cv_unclip(b);
    check("clip", ax_cv_pixel(b, 4, 4) == 0x123456 && ax_cv_pixel(b, 5, 5) != 0x123456);

    /* copy modes: a source's picture inverted onto it, then copied in */
    AxCanvas *s = ax_cv_new(4, 4);
    ax_cv_brush(s, 0x00FF00, AX_BSSOLID);
    ax_cv_fill_rect(s, 0, 0, 4, 4);
    AxCanvas *d = ax_cv_new(8, 4);
    ax_cv_copy_mode(d, AX_CMSRCINVERT);
    ax_cv_draw(d, 0, 0, s);
    check("copy mode invert", ax_cv_pixel(d, 1, 1) == 0xFF00FF);
    ax_cv_copy_mode(d, AX_CMSRCCOPY);
    ax_cv_stretch_draw(d, 4, 0, 8, 2, s);
    check("stretch draw", ax_cv_pixel(d, 5, 1) == 0x00FF00 && ax_cv_pixel(d, 5, 2) == 0xFFFFFF);
    ax_cv_free(s);
    ax_cv_free(d);

    /* saved and read again */
    int ok = ax_cv_save(b, "t-canvas-bitmap.png");
    AxCanvas *r = ax_cv_new(0, 0);
    ok = ok && ax_cv_load(r, "t-canvas-bitmap.png") && ax_cv_width(r) == 40 && ax_cv_height(r) == 30;
    for (int y = 0; ok && y < 30; y++)
        for (int x = 0; ok && x < 40; x++)
            ok = ax_cv_pixel(r, x, y) == ax_cv_pixel(b, x, y);
    check("png saved and read", ok);
    ax_cv_free(r);

    /* text: measured, drawn, wrapped and trimmed in a rectangle */
    AxCanvas *t = ax_cv_new(120, 60);
    int w1 = ax_cv_text_width(t, "Hello"), h1 = ax_cv_text_height(t, "Hello");
    ax_cv_font(t, "", 0, AX_FSBOLD, 0x000000);
    int w2 = ax_cv_text_width(t, "Hello");
    check("text measured", w1 > 10 && h1 > 8 && w2 >= w1);
    ax_cv_font(t, "", 0, 0, 0x000000);
    ax_cv_brush(t, 0xFFFFFF, AX_BSCLEAR);
    ax_cv_text_out(t, 2, 2, "Hello");
    int ink = 0;
    for (int x = 2; x < 2 + w1; x++)
        for (int y = 2; y < 2 + h1; y++)
            ink += ax_cv_pixel(t, x, y) != 0xFFFFFF;
    check("text drawn", ink > 10);
    /* wrapped: ink in the second and the third line's band, whatever the font's height (a system's own) */
    int lh = ax_cv_text_height(t, "");
    AxCanvas *wr = ax_cv_new(120, 4 * lh);
    ax_cv_font(wr, "", 0, 0, 0x000000);
    ax_cv_brush(wr, 0xFFFFFF, AX_BSCLEAR);
    ax_cv_text_rect(wr, 0, 0, 60, 4 * lh, "one two three four five six", AX_TFWORDBREAK);
    int band[4] = { 0 }, inkright = 0;
    for (int y = 0; y < 4 * lh; y++)
        for (int x = 0; x < 120; x++)
            if (ax_cv_pixel(wr, x, y) != 0xFFFFFF) {
                if (x < 60)
                    band[y / lh]++;
                else
                    inkright++;
            }
    check("text wrapped", band[0] && band[1] && band[2]);
    if (!(band[0] && band[1] && band[2]))
        printf("  (line height %d, ink by line %d %d %d %d, \"one two\" %d wide)\n", lh, band[0], band[1], band[2], band[3],
               ax_cv_text_width(wr, "one two"));
    check("text clipped", inkright == 0);
    ax_cv_free(wr);
    ax_cv_free(t);
    ax_cv_free(b);
}

static void Paint(AxControl *s, void *data)
{
    (void)data;
    AxCanvas *cv = ax_canvas(s);
    int w = ax_width(s), h = ax_height(s);
    paints++;
    ax_cv_gradient(cv, 0, 0, w, h, 0xE8F0FF, 0xFFFFFF, 1);
    ax_cv_pen(cv, 0x204080, 2, AX_PSSOLID);
    ax_cv_brush(cv, 0xA0C0F0, AX_BSSOLID);
    ax_cv_round_rect(cv, 10, 10, 120, 70, 16, 16);
    ax_cv_pen(cv, 0x802020, 1, AX_PSDASH);
    ax_cv_brush(cv, 0xF0C0A0, AX_BSSOLID);
    ax_cv_ellipse(cv, 130, 10, 230, 70);
    int star[] = { 290, 10, 300, 40, 330, 40, 305, 58, 315, 88, 290, 70, 265, 88, 275, 58, 250, 40, 280, 40 };
    ax_cv_pen(cv, 0x000000, 1, AX_PSSOLID);
    ax_cv_brush(cv, 0xF0D040, AX_BSSOLID);
    ax_cv_polygon(cv, star, 10);
    ax_cv_brush(cv, 0, AX_BSCLEAR);
    ax_cv_font(cv, "", 0, AX_FSBOLD, 0x204080);
    ax_cv_text_out(cv, 14, 80, "TCanvas on AESXCL");
    ax_cv_font(cv, "", 0, 0, AX_CLWINDOWTEXT);
    ax_cv_pen(cv, AX_CLBTNSHADOW, 1, AX_PSSOLID);
    ax_cv_rectangle(cv, 10, 104, 170, 160);
    ax_cv_text_rect(cv, 14, 106, 166, 158, "Text in a rectangle, wrapped at its width and centred.",
                    AX_TFWORDBREAK | AX_TFCENTER);
    ax_cv_rectangle(cv, 180, 104, 330, 130);
    ax_cv_text_rect(cv, 184, 104, 326, 130, "A line too long for its rectangle ends with dots", AX_TFENDELLIPSIS |
                    AX_TFVCENTER | AX_TFSINGLELINE);
    ax_cv_fill_alpha(cv, 200, 30, 260, 120, 0x60008000);
    ax_cv_pen(cv, 0x008000, 3, AX_PSSOLID);
    ax_cv_arc(cv, 180, 132, 230, 182, 230, 157, 180, 157);
    ax_cv_brush(cv, 0x80C080, AX_BSSOLID);
    ax_cv_pie(cv, 240, 132, 290, 182, 290, 157, 265, 132);
}

static void DrawCell(AxControl *s, int col, int row, int x1, int y1, int x2, int y2, int state, void *data)
{
    (void)data;
    AxCanvas *cv = ax_canvas(s);
    char t[16];
    cells++;
    if (state & AX_GDFIXED) {
        cells_fixed++;
        return;                             /* (the grid's own headers) */
    }
    if (state & AX_GDSELECTED)
        cells_selected++;
    ax_cv_brush(cv, (col + row) % 2 ? 0xFFF0D0 : 0xD0E8FF, AX_BSSOLID);
    ax_cv_fill_rect(cv, x1, y1, x2 - 1, y2 - 1);
    ax_cv_pen(cv, 0x404040, 1, AX_PSSOLID);
    ax_cv_brush(cv, (col * 40) << 16 | (row * 50) << 8 | 0x80, AX_BSSOLID);
    ax_cv_ellipse(cv, x1 + 4, y1 + 4, x1 + 16, y1 + 16);
    snprintf(t, sizeof(t), "%c%d", 'A' + col - 1, row);
    ax_cv_brush(cv, 0, AX_BSCLEAR);
    ax_cv_font(cv, "", 0, 0, 0x000000);
    ax_cv_text_rect(cv, x1, y1, x2 - 4, y2, t, AX_TFRIGHT | AX_TFVCENTER | AX_TFSINGLELINE);
    ax_cv_pen(cv, 0xFF0000, 1, AX_PSSOLID);
    ax_cv_line(cv, x1 - 50, y1 - 50, x2 + 50, y2 + 50);    /* (clipped to the cell) */
}

static void Click(AxControl *s, void *data)
{
    (void)s, (void)data;
    printf("painted: %s; cells: %s, fixed %s, selected %s\n", paints ? "yes" : "no", cells >= 9 ? "yes" : "no",
           cells_fixed ? "yes" : "no", cells_selected ? "yes" : "no");
    ax_close(Form1);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (ax_init(argc, argv))
        return 1;
    bitmap_tests();
    Form1 = ax_create(AX_FORM, NULL, "Form1");
    ax_set_caption(Form1, "AESXCL: canvases");
    ax_set_client_size(Form1, 600, 400);
    ax_set_form_position(Form1, AX_POSCREENCENTER);
    Paint1 = ax_create(AX_PAINTBOX, Form1, "Paint1");
    ax_set_bounds(Paint1, 10, 10, 340, 190);
    ax_on_paint(Paint1, Paint, NULL);
    Grid1 = ax_create(AX_DRAWGRID, Form1, "Grid1");
    ax_set_bounds(Grid1, 10, 210, 340, 150);
    ax_set_col_count(Grid1, 4);
    ax_set_row_count(Grid1, 4);
    ax_on_draw_cell(Grid1, DrawCell, NULL);
    Image1 = ax_create(AX_IMAGE, Form1, "Image1");
    ax_set_bounds(Image1, 370, 10, 200, 150);
    AxCanvas *ic = ax_canvas(Image1);       /* an image's canvas: its picture, kept and shown */
    ax_cv_set_size(ic, 200, 150);
    ax_cv_gradient(ic, 0, 0, 200, 150, 0x203060, 0x6080C0, 1);
    ax_cv_brush(ic, 0xF0F0F0, AX_BSSOLID);
    ax_cv_pen(ic, 0xFFFFFF, 2, AX_PSSOLID);
    ax_cv_ellipse(ic, 60, 30, 140, 110);
    ax_cv_font(ic, "Consolas", 12, 0, 0xFFFFFF);
    ax_cv_brush(ic, 0, AX_BSCLEAR);
    ax_cv_text_out(ic, 8, 120, "an image's canvas");
    int w, h;
    const uint32_t *px = ax_picture_pixels(Image1, &w, &h);
    check("image picture", px && w == 200 && h == 150 && (px[75 * 200 + 100] & 0xFFFFFF) == 0xF0F0F0);
    AxControl *b = ax_create(AX_BUTTON, Form1, "Done");
    ax_set_caption(b, "Done");
    ax_set_bounds(b, 480, 360, 100, 28);
    ax_on_click(b, Click, NULL);
    ax_run();
    printf("ended\n");
    ax_done();
    return 0;
}
