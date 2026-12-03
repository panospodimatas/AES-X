/* AESXCL A1a: a plain AES program (no Windows headers): a window, a dialog drawn in it, the event loop.
 * It runs on GemX as it is; here aes_win.c is the AES's server and the window is a native Win32 window.
 * hello.exe -png f.png writes a picture of the screen after half a second and ends. */
#include <stdio.h>
#include <string.h>
#include <aes.h>
#include <vdi.h>

extern int aesw_png(const char *path);

static char s_name[] = "Name:", s_ok[] = "OK", s_cancel[] = "Cancel", s_check[] = "Check box", s_radio[] = "Radio";
static char s_text[32] = "AESXCL", s_tmplt[] = "________________________", s_valid[] = "X";
static TEDINFO ted = { s_text, s_tmplt, s_valid, 3, 0, 0, 0x1180, 0, 1, 7, 25 };
static OBJECT tree[8];
static short vh;

static void build_tree(void)
{
    memset(tree, 0, sizeof(tree));
    for (int i = 0; i < 8; i++) { tree[i].ob_next = (short)(i + 1); tree[i].ob_head = tree[i].ob_tail = NIL; }
    tree[0].ob_type = G_BOX;  tree[0].ob_head = 1; tree[0].ob_tail = 7; tree[0].ob_next = NIL;
    tree[0].ob_spec.index = 0x00021100L;
    tree[0].ob_width = 360; tree[0].ob_height = 200;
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
}

static int inter(const short *a, const short *b, short *r)    /* x, y, w, h */
{
    short x0 = a[0] > b[0] ? a[0] : b[0], y0 = a[1] > b[1] ? a[1] : b[1];
    short x1 = (short)(a[0] + a[2] < b[0] + b[2] ? a[0] + a[2] : b[0] + b[2]);
    short y1 = (short)(a[1] + a[3] < b[1] + b[3] ? a[1] + a[3] : b[1] + b[3]);
    r[0] = x0; r[1] = y0; r[2] = (short)(x1 - x0); r[3] = (short)(y1 - y0);
    return r[2] > 0 && r[3] > 0;
}

/* the window's work area drawn again, inside clip, through the rectangle list */
static void redraw(short h, const short *clip)
{
    short work[4], rc[4], part[4];
    wind_get(h, WF_WORKXYWH, &work[0], &work[1], &work[2], &work[3]);
    tree[0].ob_x = (short)(work[0] + 20);
    tree[0].ob_y = (short)(work[1] + 20);
    wind_update(BEG_UPDATE);
    graf_mouse(M_OFF, 0);
    wind_get(h, WF_FIRSTXYWH, &rc[0], &rc[1], &rc[2], &rc[3]);
    while (rc[2] > 0 && rc[3] > 0) {
        if (inter(rc, clip, part)) {
            short pxy[4] = { part[0], part[1], (short)(part[0] + part[2] - 1), (short)(part[1] + part[3] - 1) };
            vs_clip(vh, 1, pxy);
            vsf_interior(vh, FIS_SOLID);
            vsf_color(vh, 0);
            short all[4] = { work[0], work[1], (short)(work[0] + work[2] - 1), (short)(work[1] + work[3] - 1) };
            v_bar(vh, all);
            objc_draw(tree, 0, 8, part[0], part[1], part[2], part[3]);
            vs_clip(vh, 0, pxy);
        }
        wind_get(h, WF_NEXTXYWH, &rc[0], &rc[1], &rc[2], &rc[3]);
    }
    graf_mouse(M_ON, 0);
    wind_update(END_UPDATE);
}

/* The menu: GEM's tree -- the root; the bar, its active part and the titles; the screen and a drop-down per title */
static char t_hello[] = " Hello ", t_file[] = " File ";
static char m_about[] = "  About AESXCL...", m_line1[] = "--------------------";
static char m_open[] = "  Open...      ^O", m_alert[] = "  Alert", m_dialog[] = "  Dialog", m_popup[] = "  Pop-up",
            m_line2[] = "-----------------", m_quit[] = "  Quit         ^Q";
enum { MN_TITLE_HELLO = 3, MN_TITLE_FILE = 4, MN_ABOUT = 7, MN_FILEBOX = 9, MN_OPEN = 10, MN_ALERT = 11, MN_DIALOG = 12,
       MN_POPUP = 13, MN_QUIT = 15 };
static OBJECT menu[16];
static OBJECT dlg[8];

static void mk(int i, int type, int next, int head, int tail, void *spec, int x, int y, int w, int h)
{
    menu[i].ob_type = (unsigned short)type;
    menu[i].ob_next = (short)next, menu[i].ob_head = (short)head, menu[i].ob_tail = (short)tail;
    menu[i].ob_spec.free_string = spec;
    menu[i].ob_x = (short)x, menu[i].ob_y = (short)y, menu[i].ob_width = (short)w, menu[i].ob_height = (short)h;
}

static void build_menu(void)
{
    memset(menu, 0, sizeof(menu));
    mk(0, G_IBOX, NIL, 1, 5, NULL, 0, 0, 640, 400);
    mk(1, G_BOX, 5, 2, 2, NULL, 0, 0, 640, 19);
    menu[1].ob_spec.index = 0x00001100L;
    mk(2, G_IBOX, 1, 3, 4, NULL, 2, 0, 120, 19);
    mk(3, G_TITLE, 4, NIL, NIL, t_hello, 0, 0, 56, 19);
    mk(4, G_TITLE, 2, NIL, NIL, t_file, 56, 0, 48, 19);
    mk(5, G_IBOX, 0, 6, 9, NULL, 0, 19, 640, 200);
    mk(6, G_BOX, 9, 7, 8, NULL, 2, 0, 168, 32);
    menu[6].ob_spec.index = 0x00FF1100L;
    mk(7, G_STRING, 8, NIL, NIL, m_about, 0, 0, 168, 16);
    mk(8, G_STRING, 6, NIL, NIL, m_line1, 0, 16, 168, 16);
    menu[8].ob_state = OS_DISABLED;
    mk(9, G_BOX, 5, 10, 15, NULL, 58, 0, 144, 96);
    menu[9].ob_spec.index = 0x00FF1100L;
    mk(10, G_STRING, 11, NIL, NIL, m_open, 0, 0, 144, 16);
    mk(11, G_STRING, 12, NIL, NIL, m_alert, 0, 16, 144, 16);
    mk(12, G_STRING, 13, NIL, NIL, m_dialog, 0, 32, 144, 16);
    mk(13, G_STRING, 14, NIL, NIL, m_popup, 0, 48, 144, 16);
    mk(14, G_STRING, 15, NIL, NIL, m_line2, 0, 64, 144, 16);
    menu[14].ob_state = OS_DISABLED;
    mk(15, G_STRING, 9, NIL, NIL, m_quit, 0, 80, 144, 16);
    menu[15].ob_flags = OF_LASTOB;
}

/* the File drop-down as a pop-up at (x, y): the item chosen, or -1 */
static short run_popup(short x, short y)
{
    MENU m = { menu, MN_FILEBOX, MN_OPEN, 0, 0 }, chosen;
    memset(&chosen, 0, sizeof(chosen));
    short r = menu_popup(&m, x, y, &chosen);
    printf("popup: %d, item %d\n", r, r ? chosen.mn_item : -1);
    return r ? chosen.mn_item : -1;
}

/* the same form as a modal dialog: form_center, form_dial, form_do */
static short run_dialog(void)
{
    short x, y, w, h;
    memcpy(dlg, tree, sizeof(dlg));
    dlg[0].ob_state = OS_OUTLINED;
    form_center(dlg, &x, &y, &w, &h);
    form_dial(FMD_START, 0, 0, 0, 0, x, y, w, h);
    objc_draw(dlg, 0, 8, x, y, w, h);
    short r = form_do(dlg, 2);
    form_dial(FMD_FINISH, 0, 0, 0, 0, x, y, w, h);
    short obj = (short)(r & 0x7FFF);
    dlg[obj].ob_state &= (unsigned short)~OS_SELECTED;
    printf("dialog: exit object %d, text \"%s\"\n", obj, s_text);
    return obj;
}

int main(int argc, char **argv)
{
    int snap = argc > 1 && !strcmp(argv[1], "-png");
    setvbuf(stdout, NULL, _IONBF, 0);
    short cw, ch, bw, bh;
    if (appl_init() < 0)
        return 1;
    vh = graf_handle(&cw, &ch, &bw, &bh);
    build_tree();
    build_menu();
    printf("menu_bar: %d\n", menu_bar(menu, MENU_SHOW));
    short dx, dy, dw, dh, ox, oy, ow, oh;
    wind_get(0, WF_WORKXYWH, &dx, &dy, &dw, &dh);
    int kind = NAME | CLOSER | FULLER | MOVER | SIZER | 0x4000;
    short h = wind_create((short)kind, dx, dy, dw, dh);
    wind_set_str(h, WF_NAME, "AESXCL: AES calls on a native window");
    wind_calc(WC_BORDER, (short)kind, (short)(dx + 80), (short)(dy + 60), 420, 260, &ox, &oy, &ow, &oh);
    fprintf(stderr, "opening %d at %d,%d %dx%d\n", h, ox, oy, ow, oh);
    wind_open(h, ox, oy, ow, oh);
    fprintf(stderr, "opened\n");
    short quit = 0, msg[8];
    while (!quit) {
        short mx, my, mb, ks, key, clk;
        short ev = evnt_multi(MU_MESAG | MU_KEYBD | MU_BUTTON | MU_TIMER, 2, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                              msg, 500, &mx, &my, &mb, &ks, &key, &clk);
        if (ev & MU_MESAG) {
            switch (msg[0]) {
            case WM_REDRAW: redraw(msg[3], msg + 4); break;
            case WM_CLOSED: quit = 1; break;
            case WM_SIZED: case WM_MOVED:
                wind_set(msg[3], WF_CURRXYWH, msg[4], msg[5], msg[6], msg[7]);
                break;
            case WM_TOPPED: case WM_NEWTOP: wind_set(msg[3], WF_TOP, 0, 0, 0, 0); break;
            case MN_SELECTED:
                printf("menu: title %d item %d\n", msg[3], msg[4]);
                if (msg[4] == MN_ABOUT)
                    printf("alert: %d\n", form_alert(1, "[1][AESXCL|AES calls on Windows,|native frames][ OK ]"));
                else if (msg[4] == MN_ALERT)
                    printf("alert: %d\n", form_alert(2, "[2][Save the changes?][ Yes | No | Cancel ]"));
                else if (msg[4] == MN_DIALOG)
                    run_dialog();
                else if (msg[4] == MN_POPUP) {      /* where the mouse chose the item: beside its label */
                    short px, py, pb, pk;
                    graf_mkstate(&px, &py, &pb, &pk);
                    run_popup(px, py);
                }
                else if (msg[4] == MN_OPEN) {
                    char path[128] = "C:\\Windows\\*.ini", file[64] = "", b = 0;
                    short button = 0;
                    fsel_exinput(path, file, &button, "Open a file");
                    printf("fsel: button %d path %s file %s\n", button, path, file);
                    (void)b;
                } else if (msg[4] == MN_QUIT) {
                    /* the scrap: the text this program leaves for others (the Windows clipboard here) */
                    char dir[128], path[160];
                    scrp_read(dir);
                    snprintf(path, sizeof(path), "%sSCRAP.TXT", dir);
                    FILE *f = fopen(path, "wb");
                    if (f) {
                        fputs("AESXCL scrap test", f);
                        fclose(f);
                    }
                    printf("scrap: %s\n", dir);
                    quit = 1;
                }
                menu_tnormal(menu, msg[3], 1);
                break;
            }
        }
        if (ev & MU_KEYBD)
            printf("key %04X\n", (unsigned)(unsigned short)key);
        if (ev & MU_BUTTON) {
            short obj = objc_find(tree, 0, 8, mx, my);
            printf("click at %d,%d: object %d\n", mx, my, obj);
            if (obj == 3 || obj == 4) {
                tree[3].ob_state ^= OS_SELECTED;
                short wk[4];
                wind_get(h, WF_WORKXYWH, &wk[0], &wk[1], &wk[2], &wk[3]);
                redraw(h, wk);
            }
        }
        if ((ev & MU_TIMER) && snap) {
            aesw_png(argc > 2 ? argv[2] : "hello.png");
            quit = 1;
        }
    }
    wind_close(h);
    wind_delete(h);
    menu_bar(menu, MENU_HIDE);
    appl_exit();
    printf("ended\n");
    return 0;
}
