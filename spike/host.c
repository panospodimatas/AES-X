/* AESVCL spike A0 step 1: a Win32 window that shows libvdi's screen.
 * libvdi draws into a framebuffer (gemsys_win.c); this blits it.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <vdi.h>
#include <aes.h>

extern void *aesvcl_win_screen(unsigned *w, unsigned *h);

static unsigned W, H;
static void *FB;
static short vh;

/* A form as an AES object tree, drawn by libaes's own objc_draw (the program's half, no server). */
static char s_name[] = "Name:", s_ok[] = "OK", s_cancel[] = "Cancel", s_check[] = "Check box", s_radio[] = "Radio";
static char s_text[32] = "AESVCL", s_tmplt[] = "________________________", s_valid[] = "X";
static TEDINFO ted = { s_text, s_tmplt, s_valid, 3, 0, 0, 0x1180, 0, 1, 7, 25 };
static OBJECT tree[8];

static void tree_demo(void)
{
    memset(tree, 0, sizeof(tree));
    for (int i = 0; i < 8; i++) { tree[i].ob_next = (short)(i + 1); tree[i].ob_head = tree[i].ob_tail = NIL; }
    tree[0].ob_type = G_BOX;  tree[0].ob_head = 1; tree[0].ob_tail = 7; tree[0].ob_next = NIL;
    tree[0].ob_spec.index = 0x00021100L;           /* a 2 pixel frame, white */
    tree[0].ob_state = OS_OUTLINED;
    tree[0].ob_x = 40; tree[0].ob_y = 200; tree[0].ob_width = 360; tree[0].ob_height = 200;
    tree[1].ob_type = G_STRING; tree[1].ob_spec.free_string = s_name;
    tree[1].ob_x = 16; tree[1].ob_y = 16; tree[1].ob_width = 64; tree[1].ob_height = 16;
    tree[2].ob_type = G_FTEXT; tree[2].ob_spec.tedinfo = &ted; tree[2].ob_flags = OF_EDITABLE;
    tree[2].ob_x = 90; tree[2].ob_y = 14; tree[2].ob_width = 240; tree[2].ob_height = 20;
    tree[3].ob_type = G_BUTTON; tree[3].ob_spec.free_string = s_check; tree[3].ob_flags = OF_SELECTABLE;
    tree[3].ob_state = OS_SELECTED;
    tree[3].ob_x = 16; tree[3].ob_y = 56; tree[3].ob_width = 120; tree[3].ob_height = 24;
    tree[4].ob_type = G_BUTTON; tree[4].ob_spec.free_string = s_radio; tree[4].ob_flags = OF_SELECTABLE | OF_RBUTTON;
    tree[4].ob_x = 150; tree[4].ob_y = 56; tree[4].ob_width = 120; tree[4].ob_height = 24;
    tree[5].ob_type = G_BUTTON; tree[5].ob_spec.free_string = s_ok; tree[5].ob_flags = OF_SELECTABLE | OF_DEFAULT | OF_EXIT;
    tree[5].ob_x = 16; tree[5].ob_y = 150; tree[5].ob_width = 90; tree[5].ob_height = 28;
    tree[6].ob_type = G_BUTTON; tree[6].ob_spec.free_string = s_cancel; tree[6].ob_flags = OF_SELECTABLE | OF_EXIT;
    tree[6].ob_x = 120; tree[6].ob_y = 150; tree[6].ob_width = 90; tree[6].ob_height = 28;
    tree[7].ob_type = G_BUTTON; tree[7].ob_spec.free_string = s_cancel; tree[7].ob_flags = OF_SELECTABLE | OF_EXIT | OF_LASTOB;
    tree[7].ob_state = OS_DISABLED;
    tree[7].ob_x = 224; tree[7].ob_y = 150; tree[7].ob_width = 90; tree[7].ob_height = 28;
    tree[7].ob_next = 0;
    fprintf(stderr, "appl_init -> %d\n", appl_init());
    objc_draw(tree, 0, 8, 0, 0, (short)W, (short)H);
}

static void draw(void)
{
    short in[11] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2 }, out[57];
    v_opnwk(in, &vh, out);
    short cw, ch, a, b;
    vst_load_fonts(vh, 0);
    vsf_interior(vh, 1);
    vsf_color(vh, 0);
    short all[4] = { 0, 0, (short)(W - 1), (short)(H - 1) };
    v_bar(vh, all);
    vsf_color(vh, 12);                       /* light blue */
    short bar[4] = { 20, 20, 300, 60 };
    v_bar(vh, bar);
    vsf_color(vh, 2);
    v_ellipse(vh, 400, 120, 60, 40);
    vsf_perimeter(vh, 1);
    vsf_color(vh, 7);
    short rb[4] = { 20, 100, 200, 160 };
    v_rfbox(vh, rb);
    vst_color(vh, 1);
    vst_point(vh, 12, &cw, &ch, &a, &b);
    v_gtext(vh, 30, 45, "AESVCL spike: libvdi on Windows");
    v_gtext(vh, 30, 135, "cairo + FreeType, no server");
    tree_demo();
}

static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM wp, LPARAM lp)
{
    switch (m) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(w, &ps);
        BITMAPINFO bi = { { sizeof(BITMAPINFOHEADER), (LONG)W, -(LONG)H, 1, 32, BI_RGB, 0, 0, 0, 0, 0 } };
        StretchDIBits(dc, 0, 0, (int)W, (int)H, 0, 0, (int)W, (int)H, FB, &bi, DIB_RGB_COLORS, SRCCOPY);
        EndPaint(w, &ps);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(w, m, wp, lp);
}

int main(int argc, char **argv)
{
    FB = aesvcl_win_screen(&W, &H);
    if (!FB) { fprintf(stderr, "no screen\n"); return 1; }
    draw();
    if (argc > 1 && !strcmp(argv[1], "-png")) {          /* a screenshot, for the build log */
        extern int aesvcl_win_png(const char *path);
        return aesvcl_win_png(argc > 2 ? argv[2] : "spike.png");
    }
    WNDCLASSA wc = { 0 };
    wc.lpfnWndProc = proc;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.lpszClassName = "aesvcl";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassA(&wc);
    RECT r = { 0, 0, (LONG)W, (LONG)H };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    HWND w = CreateWindowA("aesvcl", "AESVCL spike", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 100, 100,
                           r.right - r.left, r.bottom - r.top, NULL, NULL, wc.hInstance, NULL);
    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    (void)w;
    return 0;
}
