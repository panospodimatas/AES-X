/* AESXCL: input in the order it was given -- an edit, a menu's Save (Ctrl+S), a question as the form closes.  Each
 * prints what the edit has: the letters typed before Save was chosen, or the window closed, must be in it, though all
 * of it waited while the program was busy (the tests' "type:abc;&menu:N" is letters and a choice at one moment).
 * On an Atari, order -real puts letters into the keyboard's own buffer and a menu's message into the AES's, with no
 * script. */
#include <stdio.h>
#include <string.h>
#include "aesxcl.h"
#ifdef __mc68000__
#include <osbind.h>
#include <time.h>
#include "ax_int.h"
#endif

static AxControl *Form1, *Edit1, *Save1;

static void SaveClick(AxControl *s, void *d)
{
    (void)s, (void)d;
    printf("save: \"%s\"\n", ax_text(Edit1));
}

static void Form1CloseQuery(AxControl *s, int *can_close, void *d)
{
    (void)s, (void)d;
    printf("close: \"%s\"\n", ax_text(Edit1));
    *can_close = 1;
}

#ifdef __mc68000__
static const char *typed;

static long type_real(void)                 /* (in supervisor mode: the system's memory) */
{
    _IOREC *k = (_IOREC *)Iorec(1);
    for (const char *text = typed; *text; text++) {                 /* as the keyboard's interrupt does: the tail moved, a long put in */
        short at = (short)(k->ibuftl + 4);
        if (at >= k->ibufsiz)
            at = 0;
        *(long *)((char *)k->ibuf + at) = (long)(*text - 'a' + 0x1E) << 16 | *text;
        k->ibuftl = at;
    }
    return 0;
}

static void RealTick(AxControl *t, void *d)
{
    (void)d;
    static int turn;
    ax_set_enabled(t, turn == 0);
    typed = turn ? "def" : "abc";
    Supexec(type_real);
    for (clock_t end = clock() + CLOCKS_PER_SEC / 2; clock() < end;)
        ;                                   /* busy: the AES has the keys meanwhile (MiNT), the menu's message after them */
    short m[8] = { (short)(turn ? WM_CLOSED : MN_SELECTED), aes_global[2], 0, 0, 0, 0, 0, 0 };
    wind_get(0, WF_TOP, &m[3], &m[4], &m[5], &m[6]);
    m[4] = m[5] = m[6] = 0;
    if (!turn)
        m[3] = 0, m[4] = Save1->obj;
    appl_write(aes_global[2], 16, m);
    turn++;
}
#endif

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (ax_init(argc, argv))
        return 1;
    Form1 = ax_create(AX_FORM, NULL, "Form1");
    ax_set_caption(Form1, "AESXCL: input in its order");
    ax_set_client_size(Form1, 320, 80);
    ax_on_close_query(Form1, Form1CloseQuery, NULL);
    AxControl *menu = ax_create(AX_MAINMENU, Form1, "MainMenu1");
    AxControl *file = ax_create(AX_MENUITEM, menu, "FileItem");
    ax_set_caption(file, "&File");
    AxControl *save = Save1 = ax_create(AX_MENUITEM, file, "Save");
    ax_set_caption(save, "&Save");
    ax_set_short_cut(save, "Ctrl+S");
    ax_on_click(save, SaveClick, NULL);
    ax_set_menu(Form1, menu);
    Edit1 = ax_create(AX_EDIT, Form1, "Edit1");
    ax_set_bounds(Edit1, 16, 16, 280, 24);
#ifdef __mc68000__
    if (argc > 1 && !strcmp(argv[1], "-real")) {
        AxControl *t = ax_create(AX_TIMER, Form1, "Timer1");
        ax_set_interval(t, 1500);
        ax_on_timer(t, RealTick, NULL);
    }
#endif
    ax_run();
    printf("ended\n");
    ax_done();
    return 0;
}
