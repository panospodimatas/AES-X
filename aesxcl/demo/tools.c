/* AESXCL A3e: a tool bar (pictures from an image list; a check button; a group of three; separators), speed
 * buttons in a group, bitmap buttons (bkOK, bkClose) and an image (stretched, its shape kept, centred).  It
 * prints what happens (the tests read it). */
#include <stdio.h>
#include <string.h>
#include "aesxcl.h"

static AxControl *Form1, *Images1, *Bar1, *BoldB, *LeftB, *CenterB, *RightB, *Speed1, *Speed2, *OKB, *Image1;
static int speeds;

static void ToolClick(AxControl *s, void *d) { (void)d; printf("tool: %s\n", ax_name(s)); }
static void BoldClick(AxControl *s, void *d) { (void)d; printf("tool: Bold down %d\n", ax_down(s)); }
static void AlignClick(AxControl *s, void *d) { (void)d; printf("align: %s %d\n", ax_name(s), ax_down(s)); }
static void SpeedClick(AxControl *s, void *d) { (void)d; speeds++; printf("speed: %s %d\n", ax_caption(s), ax_down(s)); }
static void OKClick(AxControl *s, void *d) { (void)s, (void)d; printf("bitbtn: OK\n"); }

/* a 16 by 16 picture: a shape of a colour (0 disc, 1 square, 2 triangle, 3 diamond, 4 bar) */
static void icon(uint32_t *px, int shape, uint32_t rgb)
{
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            int dx = x > 7 ? x - 7 : 8 - x, dy = y > 7 ? y - 7 : 8 - y, in = 0;
            switch (shape) {
            case 0: in = dx * dx + dy * dy <= 49; break;
            case 1: in = x >= 2 && x < 14 && y >= 2 && y < 14; break;
            case 2: in = y >= 2 && y < 14 && (x - 8 < (y - 2) / 2 + 1) && (8 - x < (y - 2) / 2 + 1); break;
            case 3: in = dx + dy <= 8; break;
            case 4: in = y >= 6 && y < 10 && x >= 1 && x < 15; break;
            }
            px[y * 16 + x] = in ? 0xFF000000u | rgb : 0;
        }
}

static AxControl *tool(const char *name, int image, int style, AxNotifyEvent fn)
{
    AxControl *b = ax_create(AX_TOOLBUTTON, Bar1, name);
    ax_set_caption(b, name);
    ax_set_image_index(b, image);
    ax_set_button_style(b, style);
    if (fn)
        ax_on_click(b, fn, NULL);
    return b;
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (ax_init(argc, argv))
        return 1;
    Form1 = ax_create(AX_FORM, NULL, "Form1");
    ax_set_caption(Form1, "AESXCL: a tool bar, speed and bitmap buttons, an image");
    ax_set_form_position(Form1, AX_POSCREENCENTER);
    ax_set_client_size(Form1, 520, 300);

    Images1 = ax_create(AX_IMAGELIST, Form1, "Images1");
    static const uint32_t colours[5] = { 0xD03030, 0x30A040, 0x3060D0, 0xE0A020, 0x8040B0 };
    uint32_t px[256];
    for (int i = 0; i < 5; i++) {
        icon(px, i, colours[i]);
        ax_images_add_rgba(Images1, px, 16, 16);
    }
    Bar1 = ax_create(AX_TOOLBAR, Form1, "Bar1");
    ax_set_images(Bar1, Images1);
    tool("New", 0, AX_TBSBUTTON, ToolClick);
    tool("Open", 1, AX_TBSBUTTON, ToolClick);
    tool("Save", 2, AX_TBSBUTTON, ToolClick);
    tool("Sep1", -1, AX_TBSSEPARATOR, NULL);
    BoldB = tool("Bold", 3, AX_TBSCHECK, BoldClick);
    tool("Italic", 4, AX_TBSCHECK, NULL);
    tool("Sep2", -1, AX_TBSSEPARATOR, NULL);
    LeftB = tool("Left", 0, AX_TBSCHECK, AlignClick);
    CenterB = tool("Center", 1, AX_TBSCHECK, AlignClick);
    RightB = tool("Right", 2, AX_TBSCHECK, AlignClick);
    ax_set_grouped(LeftB, 1), ax_set_grouped(CenterB, 1), ax_set_grouped(RightB, 1);
    ax_set_down(LeftB, 1);

    Speed1 = ax_create(AX_SPEEDBUTTON, Form1, "Speed1");
    ax_set_caption(Speed1, "Speed");
    ax_set_bounds(Speed1, 16, 60, 90, 26);
    icon(px, 0, colours[0]);
    ax_set_glyph_rgba(Speed1, px, 16, 16);
    ax_set_group_index(Speed1, 1);
    ax_on_click(Speed1, SpeedClick, NULL);
    Speed2 = ax_create(AX_SPEEDBUTTON, Form1, "Speed2");
    ax_set_caption(Speed2, "Two");
    ax_set_bounds(Speed2, 110, 60, 90, 26);
    icon(px, 1, colours[2]);
    ax_set_glyph_rgba(Speed2, px, 16, 16);
    ax_set_group_index(Speed2, 1);
    ax_on_click(Speed2, SpeedClick, NULL);

    OKB = ax_create(AX_BITBTN, Form1, "OKB");
    ax_set_bitbtn_kind(OKB, AX_BKOK);
    ax_set_bounds(OKB, 16, 100, 90, 28);
    icon(px, 2, colours[1]);
    ax_set_glyph_rgba(OKB, px, 16, 16);
    ax_on_click(OKB, OKClick, NULL);
    AxControl *close = ax_create(AX_BITBTN, Form1, "CloseB");
    ax_set_bitbtn_kind(close, AX_BKCLOSE);
    ax_set_bounds(close, 110, 100, 90, 28);
    icon(px, 4, colours[0]);
    ax_set_glyph_rgba(close, px, 16, 16);

    Image1 = ax_create(AX_IMAGE, Form1, "Image1");
    ax_set_bounds(Image1, 220, 60, 284, 220);
    static uint32_t pic[64 * 48];           /* a gradient with a disc: 64 by 48 */
    for (int y = 0; y < 48; y++)
        for (int x = 0; x < 64; x++) {
            int in = (x - 32) * (x - 32) + (y - 24) * (y - 24) < 300;
            pic[y * 64 + x] = 0xFF000000u | (uint32_t)(x * 4) << 16 | (uint32_t)(y * 5) << 8 | (in ? 0xFF : 0x60);
        }
    ax_set_picture_rgba(Image1, pic, 64, 48);
    ax_set_stretch(Image1, 1), ax_set_proportional(Image1, 1), ax_set_center(Image1, 1);

    ax_run();
    int pw, ph;
    ax_picture_size(Image1, &pw, &ph);
    printf("ended: bold %d, left %d, center %d, speed %d %d, image %dx%d\n", ax_down(BoldB), ax_down(LeftB),
           ax_down(CenterB), ax_down(Speed1), ax_down(Speed2), pw, ph);
    ax_done();
    return 0;
}
