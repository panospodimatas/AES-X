/*
 * AES Everywhere
 * nprt: the text screen, keys and mouse of a console program, for gxPascal's
 * Video, Keyboard and Mouse units (Free Vision's Drivers sit on them) and Crt.
 *
 * The screen is Free Pascal's video buffer: a cell a word, the character (code page
 * 437, as the PC's text modes) in the low byte, the colours in the high one (VGA's:
 * foreground in bits 0-3, background in 4-6, bit 7 bright background). Keys come as
 * the PC BIOS gives them, the scan code in the high byte and the character in the low
 * one ($2D00 Alt+X, $3B00 F1, $1C0D Enter), with the shift state above (Free Pascal's
 * TKeyEvent, kbPhys). Windows: the console's own screen buffer and input events.
 * Linux and GemX: the terminal in raw mode, ANSI colours, xterm's mouse reports.
 *
 * NPCON_TEST=<file> runs it without a console, for tests: the screen is 80x25 (or
 * NPCON_SIZE=<cols>x<rows>), keys come from NPCON_KEYS (names separated by spaces:
 * F10 Down Enter Alt+X Ctrl+F5 Tab Esc "text" ...; "dump" writes the screen to the
 * file), and when the script has run out and the program waits for a key, the screen
 * is written to the file and the program ends.
 */

#include "nprt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#endif

/*---------------------------------------------------------------------------*/
/* Code page 437 */

static const uint16_t i_CP437[256] = {
    0x0020, 0x263A, 0x263B, 0x2665, 0x2666, 0x2663, 0x2660, 0x2022, 0x25D8, 0x25CB, 0x25D9, 0x2642, 0x2640, 0x266A, 0x266B, 0x263C,
    0x25BA, 0x25C4, 0x2195, 0x203C, 0x00B6, 0x00A7, 0x25AC, 0x21A8, 0x2191, 0x2193, 0x2192, 0x2190, 0x221F, 0x2194, 0x25B2, 0x25BC,
    0x0020, 0x0021, 0x0022, 0x0023, 0x0024, 0x0025, 0x0026, 0x0027, 0x0028, 0x0029, 0x002A, 0x002B, 0x002C, 0x002D, 0x002E, 0x002F,
    0x0030, 0x0031, 0x0032, 0x0033, 0x0034, 0x0035, 0x0036, 0x0037, 0x0038, 0x0039, 0x003A, 0x003B, 0x003C, 0x003D, 0x003E, 0x003F,
    0x0040, 0x0041, 0x0042, 0x0043, 0x0044, 0x0045, 0x0046, 0x0047, 0x0048, 0x0049, 0x004A, 0x004B, 0x004C, 0x004D, 0x004E, 0x004F,
    0x0050, 0x0051, 0x0052, 0x0053, 0x0054, 0x0055, 0x0056, 0x0057, 0x0058, 0x0059, 0x005A, 0x005B, 0x005C, 0x005D, 0x005E, 0x005F,
    0x0060, 0x0061, 0x0062, 0x0063, 0x0064, 0x0065, 0x0066, 0x0067, 0x0068, 0x0069, 0x006A, 0x006B, 0x006C, 0x006D, 0x006E, 0x006F,
    0x0070, 0x0071, 0x0072, 0x0073, 0x0074, 0x0075, 0x0076, 0x0077, 0x0078, 0x0079, 0x007A, 0x007B, 0x007C, 0x007D, 0x007E, 0x2302,
    0x00C7, 0x00FC, 0x00E9, 0x00E2, 0x00E4, 0x00E0, 0x00E5, 0x00E7, 0x00EA, 0x00EB, 0x00E8, 0x00EF, 0x00EE, 0x00EC, 0x00C4, 0x00C5,
    0x00C9, 0x00E6, 0x00C6, 0x00F4, 0x00F6, 0x00F2, 0x00FB, 0x00F9, 0x00FF, 0x00D6, 0x00DC, 0x00A2, 0x00A3, 0x00A5, 0x20A7, 0x0192,
    0x00E1, 0x00ED, 0x00F3, 0x00FA, 0x00F1, 0x00D1, 0x00AA, 0x00BA, 0x00BF, 0x2310, 0x00AC, 0x00BD, 0x00BC, 0x00A1, 0x00AB, 0x00BB,
    0x2591, 0x2592, 0x2593, 0x2502, 0x2524, 0x2561, 0x2562, 0x2556, 0x2555, 0x2563, 0x2551, 0x2557, 0x255D, 0x255C, 0x255B, 0x2510,
    0x2514, 0x2534, 0x252C, 0x251C, 0x2500, 0x253C, 0x255E, 0x255F, 0x255A, 0x2554, 0x2569, 0x2566, 0x2560, 0x2550, 0x256C, 0x2567,
    0x2568, 0x2564, 0x2565, 0x2559, 0x2558, 0x2552, 0x2553, 0x256B, 0x256A, 0x2518, 0x250C, 0x2588, 0x2584, 0x258C, 0x2590, 0x2580,
    0x03B1, 0x00DF, 0x0393, 0x03C0, 0x03A3, 0x03C3, 0x00B5, 0x03C4, 0x03A6, 0x0398, 0x03A9, 0x03B4, 0x221E, 0x03C6, 0x03B5, 0x2229,
    0x2261, 0x00B1, 0x2265, 0x2264, 0x2320, 0x2321, 0x00F7, 0x2248, 0x00B0, 0x2219, 0x00B7, 0x221A, 0x207F, 0x00B2, 0x25A0, 0x00A0};

/* A character as code page 437 has it, '?' when it has not */
static uint8_t i_to437(uint32_t c)
{
    int i;
    if (c >= 32 && c < 127)
        return (uint8_t)c;
    if (c < 32)
        return (uint8_t)c;
    for (i = 128; i < 256; i++)
    {
        if (i_CP437[i] == c)
            return (uint8_t)i;
    }
    return '?';
}

/* The PC's scan code of an ASCII character's key (US layout), for Alt+letter and the like */
static uint8_t i_scan_of(uint8_t c)
{
    static const char *const rows[] = {"1234567890-=", "qwertyuiop[]", "asdfghjkl;'`", "\\zxcvbnm,./"};
    static const uint8_t first[] = {0x02, 0x10, 0x1E, 0x2B};
    int r;
    if (c >= 'A' && c <= 'Z')
        c = (uint8_t)(c - 'A' + 'a');
    for (r = 0; r < 4; r++)
    {
        const char *p = strchr(rows[r], c);
        if (p != NULL && c != 0)
            return (uint8_t)(first[r] + (p - rows[r]));
    }
    if (c == ' ')
        return 0x39;
    return 0;
}

/* Shifted characters' keys: their unshifted ones */
static uint8_t i_unshift(uint8_t c)
{
    static const char *const from = "!@#$%^&*()_+{}:\"~|<>?";
    static const char *const to = "1234567890-=[];'`\\,./";
    const char *p = c != 0 ? strchr(from, c) : NULL;
    return p != NULL ? (uint8_t)to[p - from] : c;
}

/*---------------------------------------------------------------------------*/
/* Events */

#define i_QSIZE 64

typedef struct
{
    uint32_t key[i_QSIZE];
    int32_t nkeys;
    int32_t mouse[i_QSIZE][4]; /* x, y, buttons, action */
    int32_t nmouse;
    int32_t mx, my, mbuttons;
    int32_t shift;
} Input;

static Input i_in;
static int32_t i_cols = 80, i_rows = 25;
static int i_on = 0;

static void i_push_key(uint32_t code, int32_t shift)
{
    if (i_in.nkeys < i_QSIZE)
        i_in.key[i_in.nkeys++] = (code & 0xFFFF) | ((uint32_t)(shift & 0xFF) << 16) | (3u << 24);
}

static void i_push_mouse(int32_t x, int32_t y, int32_t buttons)
{
    int32_t action;
    if (buttons != i_in.mbuttons)
        action = (buttons & ~i_in.mbuttons) != 0 ? 1 : 2;
    else if (x != i_in.mx || y != i_in.my)
        action = 4;
    else
        return;
    i_in.mx = x;
    i_in.my = y;
    i_in.mbuttons = buttons;
    if (i_in.nmouse < i_QSIZE)
    {
        i_in.mouse[i_in.nmouse][0] = x;
        i_in.mouse[i_in.nmouse][1] = y;
        i_in.mouse[i_in.nmouse][2] = buttons;
        i_in.mouse[i_in.nmouse][3] = action;
        i_in.nmouse++;
    }
}

/* Function and cursor keys with Shift, Ctrl, Alt: the BIOS's scan codes */
static uint32_t i_fkey(int n, int32_t shift)
{
    /* n: 1..12 */
    if (n <= 10)
        return (uint32_t)((shift & 8) ? 0x68 + n - 1 : (shift & 4) ? 0x5E + n - 1 : (shift & 3) ? 0x54 + n - 1 : 0x3B + n - 1) << 8;
    return (uint32_t)((shift & 8) ? 0x8B + n - 11 : (shift & 4) ? 0x89 + n - 11 : (shift & 3) ? 0x87 + n - 11 : 0x85 + n - 11) << 8;
}

/* k: 0 Home, 1 Up, 2 PgUp, 3 Left, 4 Right, 5 End, 6 Down, 7 PgDn, 8 Ins, 9 Del */
static uint32_t i_navkey(int k, int32_t shift)
{
    static const uint8_t plain[] = {0x47, 0x48, 0x49, 0x4B, 0x4D, 0x4F, 0x50, 0x51, 0x52, 0x53};
    static const uint8_t ctrl[] = {0x77, 0x8D, 0x84, 0x73, 0x74, 0x75, 0x91, 0x76, 0x92, 0x93};
    static const uint8_t alt[] = {0x97, 0x98, 0x99, 0x9B, 0x9D, 0x9F, 0xA0, 0xA1, 0xA2, 0xA3};
    return (uint32_t)((shift & 8) ? alt[k] : (shift & 4) ? ctrl[k] : plain[k]) << 8;
}

/* A character key: c in code page 437, with the shift state */
static uint32_t i_charkey(uint8_t c, uint8_t scan, int32_t shift)
{
    if (scan == 0)
        scan = i_scan_of(i_unshift(c));
    if (shift & 8)
    {
        /* Alt: the scan code alone; Alt+digits and - = have their own */
        uint8_t u = i_unshift(c);
        if (u >= '1' && u <= '9')
            return (uint32_t)(0x78 + u - '1') << 8;
        if (u == '0')
            return 0x8100;
        if (u == '-')
            return 0x8200;
        if (u == '=')
            return 0x8300;
        return (uint32_t)scan << 8;
    }
    if ((shift & 4) && c >= 'a' && c <= 'z')
        c = (uint8_t)(c - 'a' + 1);
    else if ((shift & 4) && c >= 'A' && c <= 'Z')
        c = (uint8_t)(c - 'A' + 1);
    return ((uint32_t)scan << 8) | c;
}

/* Enter, Esc, Backspace, Tab */
static uint32_t i_ctlkey(int which, int32_t shift)
{
    switch (which)
    {
    case 0: /* Enter */
        return (shift & 8) ? 0x1C00 : (shift & 4) ? 0x1C0A : 0x1C0D;
    case 1: /* Esc */
        return (shift & 8) ? 0x0100 : 0x011B;
    case 2: /* Backspace */
        return (shift & 8) ? 0x0E00 : (shift & 4) ? 0x0E7F : 0x0E08;
    default: /* Tab */
        return (shift & 8) ? 0xA500 : (shift & 4) ? 0x9400 : (shift & 3) ? 0x0F00 : 0x0F09;
    }
}

/*---------------------------------------------------------------------------*/
/* Hooks: the Graph unit's window (libbgi's bgi_con_*) takes the keys and the mouse while
 * it is open, and a test's "dump" is its frame. A key hook's 0xFFFFFFFF, a mouse hook's
 * -1 (state: 0), a dump's 0: not the window's, npcon's own */

static uint32_t (*i_hook_key)(int32_t wait) = NULL;
static uint32_t (*i_hook_peek)(void) = NULL;
static int32_t (*i_hook_mouse)(int32_t *x, int32_t *y, int32_t *buttons, int32_t *action, int32_t take) = NULL;
static int32_t (*i_hook_mstate)(int32_t *x, int32_t *y, int32_t *buttons) = NULL;
static int32_t (*i_hook_dump)(void) = NULL;

void np_con_hook(void *key, void *peek, void *mouse, void *mousestate, void *dump)
{
    i_hook_key = (uint32_t(*)(int32_t))key;
    i_hook_peek = (uint32_t(*)(void))peek;
    i_hook_mouse = (int32_t(*)(int32_t *, int32_t *, int32_t *, int32_t *, int32_t))mouse;
    i_hook_mstate = (int32_t(*)(int32_t *, int32_t *, int32_t *))mousestate;
    i_hook_dump = (int32_t(*)(void))dump;
}

/*---------------------------------------------------------------------------*/
/* Tests: no console, keys from a script, the screen to a file */

static const char *i_test = NULL;
static const char *i_script = NULL;
static uint16_t *i_shot = NULL;
static int i_idle = 0;

static void i_dump(void)
{
    FILE *f = fopen(i_test, "ab");
    int32_t x, y;
    if (f == NULL || i_shot == NULL)
    {
        if (f != NULL)
            fclose(f);
        return;
    }
    for (y = 0; y < i_rows; y++)
    {
        int32_t end = i_cols;
        while (end > 0 && (i_shot[y * i_cols + end - 1] & 0xFF) == ' ')
            end--;
        for (x = 0; x < end; x++)
        {
            uint32_t u = i_CP437[i_shot[y * i_cols + x] & 0xFF];
            if (u < 0x80)
                fputc((int)u, f);
            else if (u < 0x800)
            {
                fputc((int)(0xC0 | (u >> 6)), f);
                fputc((int)(0x80 | (u & 0x3F)), f);
            }
            else
            {
                fputc((int)(0xE0 | (u >> 12)), f);
                fputc((int)(0x80 | ((u >> 6) & 0x3F)), f);
                fputc((int)(0x80 | (u & 0x3F)), f);
            }
        }
        fputc('\n', f);
    }
    fputs("----\n", f);
    fclose(f);
}

/* The script's next key into the queue: 1, or 0 when it has run out */
static int i_script_next(void)
{
    static const struct
    {
        const char *name;
        uint32_t code; /* 0: computed */
        int kind;      /* 0 code, 1 F-key n, 2 nav key n, 3 ctl key n */
        int n;
    } names[] = {{"F1", 0, 1, 1}, {"F2", 0, 1, 2}, {"F3", 0, 1, 3}, {"F4", 0, 1, 4}, {"F5", 0, 1, 5}, {"F6", 0, 1, 6}, {"F7", 0, 1, 7}, {"F8", 0, 1, 8},
                 {"F9", 0, 1, 9}, {"F10", 0, 1, 10}, {"F11", 0, 1, 11}, {"F12", 0, 1, 12}, {"Home", 0, 2, 0}, {"Up", 0, 2, 1}, {"PgUp", 0, 2, 2},
                 {"Left", 0, 2, 3}, {"Right", 0, 2, 4}, {"End", 0, 2, 5}, {"Down", 0, 2, 6}, {"PgDn", 0, 2, 7}, {"Ins", 0, 2, 8}, {"Del", 0, 2, 9},
                 {"Enter", 0, 3, 0}, {"Esc", 0, 3, 1}, {"Backspace", 0, 3, 2}, {"Tab", 0, 3, 3}, {"Space", 0x3920, 0, 0}};
    char tok[128];
    size_t n = 0;
    int32_t shift = 0;
    const char *t;
    size_t i;
    while (i_script != NULL && *i_script == ' ')
        i_script++;
    if (i_script == NULL || *i_script == '\0')
        return 0;
    if (*i_script == '"')
    {
        /* "text": its characters */
        i_script++;
        while (*i_script != '\0' && *i_script != '"')
        {
            uint8_t c = (uint8_t)*i_script++;
            i_push_key(i_charkey(c, 0, 0), 0);
        }
        if (*i_script == '"')
            i_script++;
        return 1;
    }
    while (*i_script != '\0' && *i_script != ' ' && n + 1 < sizeof(tok))
        tok[n++] = *i_script++;
    tok[n] = '\0';
    if (strcmp(tok, "dump") == 0)
    {
        /* the graph window's frame while it is open, else the screen */
        if (i_hook_dump == NULL || !i_hook_dump())
            i_dump();
        return 1;
    }
    t = tok;
    for (;;)
    {
        if (strncmp(t, "Shift+", 6) == 0)
            shift |= 1, t += 6;
        else if (strncmp(t, "Ctrl+", 5) == 0)
            shift |= 4, t += 5;
        else if (strncmp(t, "Alt+", 4) == 0)
            shift |= 8, t += 4;
        else
            break;
    }
    for (i = 0; i < sizeof(names) / sizeof(names[0]); i++)
    {
        if (strcmp(t, names[i].name) == 0)
        {
            uint32_t code = names[i].kind == 1 ? i_fkey(names[i].n, shift) : names[i].kind == 2 ? i_navkey(names[i].n, shift) : names[i].kind == 3 ? i_ctlkey(names[i].n, shift) : names[i].code;
            i_push_key(code, shift);
            return 1;
        }
    }
    if (t[0] != '\0' && t[1] == '\0')
    {
        uint8_t c = (uint8_t)t[0];
        if ((shift & 3) && c >= 'a' && c <= 'z')
            c = (uint8_t)(c - 'a' + 'A');
        i_push_key(i_charkey(c, 0, shift), shift);
        return 1;
    }
    fprintf(stderr, "npcon: unknown key '%s' in NPCON_KEYS\n", tok);
    return 1;
}

/*---------------------------------------------------------------------------*/
/* Windows */

#if defined(_WIN32)

static HANDLE i_hin = INVALID_HANDLE_VALUE, i_hout = INVALID_HANDLE_VALUE, i_hold = INVALID_HANDLE_VALUE;
static DWORD i_oldmode = 0;
static CHAR_INFO *i_cells = NULL;

static int i_sys_init(void)
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    COORD size;
    i_hold = CreateFileW(L"CONOUT$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (i_hold == INVALID_HANDLE_VALUE)
    {
        if (!AllocConsole())
            return 0;
        i_hold = CreateFileW(L"CONOUT$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
        if (i_hold == INVALID_HANDLE_VALUE)
            return 0;
    }
    i_hin = CreateFileW(L"CONIN$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (i_hin == INVALID_HANDLE_VALUE || !GetConsoleScreenBufferInfo(i_hold, &info))
        return 0;
    i_cols = info.srWindow.Right - info.srWindow.Left + 1;
    i_rows = info.srWindow.Bottom - info.srWindow.Top + 1;
    /* a screen buffer of our own, the window's size, so the old one comes back at the end */
    i_hout = CreateConsoleScreenBuffer(GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, CONSOLE_TEXTMODE_BUFFER, NULL);
    if (i_hout == INVALID_HANDLE_VALUE)
        return 0;
    size.X = (SHORT)i_cols;
    size.Y = (SHORT)i_rows;
    SetConsoleScreenBufferSize(i_hout, size);
    SetConsoleActiveScreenBuffer(i_hout);
    GetConsoleMode(i_hin, &i_oldmode);
    SetConsoleMode(i_hin, ENABLE_MOUSE_INPUT | ENABLE_WINDOW_INPUT | ENABLE_EXTENDED_FLAGS);
    i_cells = calloc((size_t)i_cols * (size_t)i_rows, sizeof(CHAR_INFO));
    return i_cells != NULL;
}

static void i_sys_done(void)
{
    if (i_hin != INVALID_HANDLE_VALUE)
    {
        SetConsoleMode(i_hin, i_oldmode);
        CloseHandle(i_hin);
    }
    if (i_hold != INVALID_HANDLE_VALUE)
    {
        SetConsoleActiveScreenBuffer(i_hold);
        CloseHandle(i_hold);
    }
    if (i_hout != INVALID_HANDLE_VALUE)
        CloseHandle(i_hout);
    i_hin = i_hout = i_hold = INVALID_HANDLE_VALUE;
    free(i_cells);
    i_cells = NULL;
}

static void i_sys_update(const uint16_t *buf)
{
    COORD size, at = {0, 0};
    SMALL_RECT r;
    int32_t i, n = i_cols * i_rows;
    for (i = 0; i < n; i++)
    {
        i_cells[i].Char.UnicodeChar = (WCHAR)i_CP437[buf[i] & 0xFF];
        i_cells[i].Attributes = (WORD)(buf[i] >> 8);
    }
    size.X = (SHORT)i_cols;
    size.Y = (SHORT)i_rows;
    r.Left = 0;
    r.Top = 0;
    r.Right = (SHORT)(i_cols - 1);
    r.Bottom = (SHORT)(i_rows - 1);
    WriteConsoleOutputW(i_hout, i_cells, size, at, &r);
}

static void i_sys_cursor(int32_t x, int32_t y, int32_t type)
{
    CONSOLE_CURSOR_INFO ci;
    COORD at;
    ci.bVisible = type != 0;
    ci.dwSize = type == 2 ? 99 : type == 3 ? 50 : 15;
    SetConsoleCursorInfo(i_hout, &ci);
    at.X = (SHORT)x;
    at.Y = (SHORT)y;
    SetConsoleCursorPosition(i_hout, at);
}

static int32_t i_winshift(DWORD state)
{
    int32_t s = 0;
    if (state & SHIFT_PRESSED)
        s |= 1;
    if (state & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED))
        s |= 4;
    if (state & (LEFT_ALT_PRESSED | RIGHT_ALT_PRESSED))
        s |= 8;
    /* AltGr is Ctrl+Alt: a character, not a shortcut */
    if ((state & RIGHT_ALT_PRESSED) && (state & LEFT_CTRL_PRESSED))
        s &= ~(4 | 8);
    return s;
}

static void i_winkey(const KEY_EVENT_RECORD *k)
{
    WORD vk = k->wVirtualKeyCode;
    int32_t shift = i_winshift(k->dwControlKeyState);
    uint32_t code = 0;
    int n;
    static const WORD nav[] = {VK_HOME, VK_UP, VK_PRIOR, VK_LEFT, VK_RIGHT, VK_END, VK_DOWN, VK_NEXT, VK_INSERT, VK_DELETE};
    if (!k->bKeyDown)
        return;
    if (vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU || vk == VK_CAPITAL || vk == VK_NUMLOCK || vk == VK_SCROLL || vk == VK_LWIN || vk == VK_RWIN)
        return;
    if (vk >= VK_F1 && vk <= VK_F12)
        code = i_fkey(vk - VK_F1 + 1, shift);
    else if (vk == VK_RETURN)
        code = i_ctlkey(0, shift);
    else if (vk == VK_ESCAPE)
        code = i_ctlkey(1, shift);
    else if (vk == VK_BACK)
        code = i_ctlkey(2, shift);
    else if (vk == VK_TAB)
        code = i_ctlkey(3, shift);
    else
    {
        for (n = 0; n < 10; n++)
        {
            if (vk == nav[n])
            {
                code = i_navkey(n, shift);
                break;
            }
        }
        if (n == 10)
        {
            WCHAR u = k->uChar.UnicodeChar;
            uint8_t scan = (uint8_t)k->wVirtualScanCode;
            if ((shift & 8) || ((shift & 4) && u < 32))
            {
                /* Alt+key and Ctrl+key: from the key, not the character */
                uint8_t c = (vk >= 'A' && vk <= 'Z') ? (uint8_t)(vk - 'A' + 'a') : (vk >= '0' && vk <= '9') ? (uint8_t)vk : vk == VK_OEM_MINUS ? '-' : vk == VK_OEM_PLUS ? '=' : 0;
                if (c == 0 && u == 0)
                    return;
                code = i_charkey(c != 0 ? c : i_to437(u), scan, shift);
            }
            else if (u != 0)
                code = ((uint32_t)scan << 8) | i_to437(u);
            else
                return;
        }
    }
    for (n = 0; n < (k->wRepeatCount ? k->wRepeatCount : 1); n++)
        i_push_key(code, shift);
}

/* Read what the console has; wait for something first when wait */
static void i_sys_pump(int wait)
{
    INPUT_RECORD rec[32];
    DWORD n = 0, i;
    if (wait && i_in.nkeys == 0)
        WaitForSingleObject(i_hin, 50);
    while (GetNumberOfConsoleInputEvents(i_hin, &n) && n > 0)
    {
        if (!ReadConsoleInputW(i_hin, rec, 32, &n))
            break;
        for (i = 0; i < n; i++)
        {
            if (rec[i].EventType == KEY_EVENT)
            {
                i_in.shift = i_winshift(rec[i].Event.KeyEvent.dwControlKeyState);
                i_winkey(&rec[i].Event.KeyEvent);
            }
            else if (rec[i].EventType == MOUSE_EVENT)
            {
                const MOUSE_EVENT_RECORD *m = &rec[i].Event.MouseEvent;
                int32_t b = 0;
                if (m->dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED)
                    b |= 1;
                if (m->dwButtonState & RIGHTMOST_BUTTON_PRESSED)
                    b |= 2;
                if (m->dwButtonState & FROM_LEFT_2ND_BUTTON_PRESSED)
                    b |= 4;
                i_in.shift = i_winshift(m->dwControlKeyState);
                if (m->dwEventFlags & MOUSE_WHEELED)
                {
                    int32_t w = ((int32_t)(int16_t)HIWORD(m->dwButtonState)) > 0 ? 8 : 16;
                    i_push_mouse(m->dwMousePosition.X, m->dwMousePosition.Y, b | w);
                    i_push_mouse(m->dwMousePosition.X, m->dwMousePosition.Y, b);
                }
                else
                    i_push_mouse(m->dwMousePosition.X, m->dwMousePosition.Y, b);
            }
        }
    }
}

static void i_sys_sleep(int ms)
{
    Sleep((DWORD)ms);
}

#else

/*---------------------------------------------------------------------------*/
/* Linux, GemX: a terminal */

static struct termios i_oldtio;
static uint16_t *i_drawn = NULL; /* what the terminal shows */
static int i_cx = -1, i_cy = -1, i_ctype = 1;
static char i_out[65536];
static size_t i_nout = 0;

static void i_flush(void)
{
    size_t done = 0;
    while (done < i_nout)
    {
        ssize_t w = write(1, i_out + done, i_nout - done);
        if (w <= 0)
        {
            if (w < 0 && errno == EINTR)
                continue;
            break;
        }
        done += (size_t)w;
    }
    i_nout = 0;
}

static void i_puts(const char *s)
{
    size_t n = strlen(s);
    if (i_nout + n >= sizeof(i_out))
        i_flush();
    memcpy(i_out + i_nout, s, n);
    i_nout += n;
}

static void i_putu(uint32_t u)
{
    char b[5];
    if (u < 0x80)
        b[0] = (char)u, b[1] = 0;
    else if (u < 0x800)
        b[0] = (char)(0xC0 | (u >> 6)), b[1] = (char)(0x80 | (u & 0x3F)), b[2] = 0;
    else
        b[0] = (char)(0xE0 | (u >> 12)), b[1] = (char)(0x80 | ((u >> 6) & 0x3F)), b[2] = (char)(0x80 | (u & 0x3F)), b[3] = 0;
    i_puts(b);
}

static int i_sys_init(void)
{
    struct termios t;
    struct winsize ws;
    if (!isatty(0) || tcgetattr(0, &i_oldtio) != 0)
        return 0;
    t = i_oldtio;
    t.c_iflag &= ~(tcflag_t)(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    t.c_oflag &= ~(tcflag_t)OPOST;
    t.c_cflag |= CS8;
    t.c_lflag &= ~(tcflag_t)(ECHO | ICANON | IEXTEN | ISIG);
    t.c_cc[VMIN] = 0;
    t.c_cc[VTIME] = 0;
    tcsetattr(0, TCSAFLUSH, &t);
    if (ioctl(1, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0 && ws.ws_row > 0)
    {
        i_cols = ws.ws_col;
        i_rows = ws.ws_row;
    }
    i_drawn = calloc((size_t)i_cols * (size_t)i_rows, sizeof(uint16_t));
    /* the other screen, the mouse's clicks, drags and positions (SGR) */
    i_puts("\033[?1049h\033[H\033[2J\033[?1000h\033[?1002h\033[?1006h");
    i_flush();
    return i_drawn != NULL;
}

static void i_sys_done(void)
{
    i_puts("\033[0m\033[?1006l\033[?1002l\033[?1000l\033[?25h\033[?1049l");
    i_flush();
    tcsetattr(0, TCSAFLUSH, &i_oldtio);
    free(i_drawn);
    i_drawn = NULL;
}

static void i_sys_update(const uint16_t *buf)
{
    static const int ansi[8] = {0, 4, 2, 6, 1, 5, 3, 7}; /* VGA's order (B G R) to ANSI's (R G B) */
    int32_t x, y, attr = -1;
    char b[48];
    for (y = 0; y < i_rows; y++)
    {
        int32_t at = -1;
        for (x = 0; x < i_cols; x++)
        {
            uint16_t c = buf[y * i_cols + x];
            if (i_drawn[y * i_cols + x] == c && i_drawn[y * i_cols + x] != 0)
                continue;
            i_drawn[y * i_cols + x] = c;
            if (at != x)
            {
                snprintf(b, sizeof(b), "\033[%d;%dH", y + 1, x + 1);
                i_puts(b);
            }
            if ((c >> 8) != attr)
            {
                int fg = (c >> 8) & 15, bg = (c >> 12) & 15;
                attr = c >> 8;
                snprintf(b, sizeof(b), "\033[0;%d;%dm", fg >= 8 ? 90 + ansi[fg - 8] : 30 + ansi[fg], bg >= 8 ? 100 + ansi[bg - 8] : 40 + ansi[bg]);
                i_puts(b);
            }
            i_putu(i_CP437[c & 0xFF]);
            at = x + 1;
        }
    }
    if (i_ctype == 0)
        i_puts("\033[?25l");
    else
    {
        snprintf(b, sizeof(b), "\033[%d;%dH\033[?25h", i_cy + 1, i_cx + 1);
        i_puts(b);
    }
    i_flush();
}

static void i_sys_cursor(int32_t x, int32_t y, int32_t type)
{
    char b[32];
    i_cx = x;
    i_cy = y;
    i_ctype = type;
    if (type == 0)
        i_puts("\033[?25l");
    else
    {
        snprintf(b, sizeof(b), "\033[%d;%dH\033[?25h", y + 1, x + 1);
        i_puts(b);
    }
    i_flush();
}

static int i_getbyte(int ms)
{
    unsigned char c;
    fd_set set;
    struct timeval tv;
    FD_ZERO(&set);
    FD_SET(0, &set);
    tv.tv_sec = ms / 1000;
    tv.tv_usec = (ms % 1000) * 1000;
    if (select(1, &set, NULL, NULL, ms < 0 ? NULL : &tv) <= 0)
        return -1;
    if (read(0, &c, 1) != 1)
        return -1;
    return c;
}

/* An escape sequence after ESC */
static void i_escape(void)
{
    int c = i_getbyte(30), params[4] = {0, 0, 0, 0}, np = 0, lt = 0;
    int32_t shift = 0;
    if (c < 0)
    {
        i_push_key(i_ctlkey(1, 0), 0);
        return;
    }
    if (c != '[' && c != 'O')
    {
        /* ESC x: Alt+x */
        if (c == 13)
            i_push_key(i_ctlkey(0, 8), 8);
        else if (c == 127)
            i_push_key(i_ctlkey(2, 8), 8);
        else
            i_push_key(i_charkey((uint8_t)c, 0, 8), 8);
        return;
    }
    if (c == 'O')
    {
        c = i_getbyte(30);
        if (c >= 'P' && c <= 'S')
            i_push_key(i_fkey(c - 'P' + 1, 0), 0);
        else if (c == 'H')
            i_push_key(i_navkey(0, 0), 0);
        else if (c == 'F')
            i_push_key(i_navkey(5, 0), 0);
        return;
    }
    c = i_getbyte(30);
    if (c == '<')
    {
        lt = 1;
        c = i_getbyte(30);
    }
    for (;;)
    {
        if (c >= '0' && c <= '9')
            params[np] = params[np] * 10 + (c - '0');
        else if (c == ';' && np < 3)
            np++;
        else
            break;
        c = i_getbyte(30);
    }
    if (lt && (c == 'M' || c == 'm'))
    {
        /* SGR mouse: button;x;y, M pressed or moved, m released */
        int bcode = params[0], b = i_in.mbuttons;
        int32_t x = params[1] - 1, y = params[2] - 1;
        if (bcode & 64)
        {
            i_push_mouse(x, y, b | ((bcode & 1) ? 16 : 8));
            i_push_mouse(x, y, b);
            return;
        }
        if (!(bcode & 32))
        {
            int which = (bcode & 3) == 0 ? 1 : (bcode & 3) == 1 ? 4 : 2;
            b = c == 'M' ? (b | which) : (b & ~which);
        }
        i_push_mouse(x, y, b);
        return;
    }
    if (np >= 1)
    {
        int m = params[1] - 1;
        if (m & 1)
            shift |= 1;
        if (m & 2)
            shift |= 8;
        if (m & 4)
            shift |= 4;
    }
    switch (c)
    {
    case 'A':
        i_push_key(i_navkey(1, shift), shift);
        return;
    case 'B':
        i_push_key(i_navkey(6, shift), shift);
        return;
    case 'C':
        i_push_key(i_navkey(4, shift), shift);
        return;
    case 'D':
        i_push_key(i_navkey(3, shift), shift);
        return;
    case 'H':
        i_push_key(i_navkey(0, shift), shift);
        return;
    case 'F':
        i_push_key(i_navkey(5, shift), shift);
        return;
    case 'P':
    case 'Q':
    case 'R':
    case 'S':
        i_push_key(i_fkey(c - 'P' + 1, shift), shift);
        return;
    case 'Z':
        i_push_key(i_ctlkey(3, 1), 1);
        return;
    case '~':
        switch (params[0])
        {
        case 1:
        case 7:
            i_push_key(i_navkey(0, shift), shift);
            return;
        case 2:
            i_push_key(i_navkey(8, shift), shift);
            return;
        case 3:
            i_push_key(i_navkey(9, shift), shift);
            return;
        case 4:
        case 8:
            i_push_key(i_navkey(5, shift), shift);
            return;
        case 5:
            i_push_key(i_navkey(2, shift), shift);
            return;
        case 6:
            i_push_key(i_navkey(7, shift), shift);
            return;
        default:
        {
            static const int fk[] = {11, 12, 13, 14, 15, 17, 18, 19, 20, 21, 23, 24};
            int k;
            for (k = 0; k < 12; k++)
            {
                if (params[0] == fk[k])
                {
                    i_push_key(i_fkey(k + 1, shift), shift);
                    return;
                }
            }
            return;
        }
        }
    default:
        return;
    }
}

/* A UTF-8 character's rest */
static uint32_t i_utf8(int c)
{
    int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1, k;
    uint32_t u = (uint32_t)(c & (c >= 0xF0 ? 0x07 : c >= 0xE0 ? 0x0F : 0x1F));
    for (k = 0; k < n; k++)
    {
        int d = i_getbyte(30);
        if (d < 0)
            break;
        u = (u << 6) | (uint32_t)(d & 0x3F);
    }
    return u;
}

static void i_sys_pump(int wait)
{
    int c = i_getbyte(wait && i_in.nkeys == 0 ? 50 : 0);
    while (c >= 0)
    {
        if (c == 27)
            i_escape();
        else if (c == 13 || c == 10)
            i_push_key(i_ctlkey(0, 0), 0);
        else if (c == 9)
            i_push_key(i_ctlkey(3, 0), 0);
        else if (c == 127 || c == 8)
            i_push_key(i_ctlkey(2, 0), 0);
        else if (c >= 1 && c <= 26)
            i_push_key(((uint32_t)i_scan_of((uint8_t)('a' + c - 1)) << 8) | (uint32_t)c, 4);
        else if (c >= 0xC0)
            i_push_key(i_charkey(i_to437(i_utf8(c)), 0, 0), 0);
        else
            i_push_key(i_charkey((uint8_t)c, 0, 0), 0);
        c = i_getbyte(0);
    }
}

static void i_sys_sleep(int ms)
{
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

#endif

/*---------------------------------------------------------------------------*/
/* What the units call */

int32_t np_con_init(int32_t *cols, int32_t *rows)
{
    if (i_on)
    {
        *cols = i_cols;
        *rows = i_rows;
        return 1;
    }
    memset(&i_in, 0, sizeof(i_in));
    i_test = getenv("NPCON_TEST");
    if (i_test != NULL && *i_test != '\0')
    {
        const char *size = getenv("NPCON_SIZE");
        int c = 0, r = 0;
        if (size != NULL && sscanf(size, "%dx%d", &c, &r) == 2 && c > 0 && r > 0)
        {
            i_cols = c;
            i_rows = r;
        }
        i_script = getenv("NPCON_KEYS");
        i_shot = calloc((size_t)i_cols * (size_t)i_rows, sizeof(uint16_t));
        remove(i_test);
    }
    else
    {
        i_test = NULL;
        if (!i_sys_init())
            return 0;
        free(i_shot);
        i_shot = calloc((size_t)i_cols * (size_t)i_rows, sizeof(uint16_t));
    }
    i_on = 1;
    *cols = i_cols;
    *rows = i_rows;
    return 1;
}

void np_con_done(void)
{
    if (!i_on)
        return;
    if (i_test == NULL)
        i_sys_done();
    else
        i_dump();
    i_on = 0;
}

/* After np_con_done: the last screen's lines (down to the last that is not blank) on the
 * standard output, where the program was started (Crt's: what it wrote stays) */
void np_con_echo(void)
{
    int32_t x, y, last = -1;
    if (i_shot == NULL || i_test != NULL)
        return;
    for (y = 0; y < i_rows; y++)
    {
        for (x = 0; x < i_cols; x++)
        {
            if ((i_shot[y * i_cols + x] & 0xFF) != ' ' && (i_shot[y * i_cols + x] & 0xFF) != 0)
                last = y;
        }
    }
    for (y = 0; y <= last; y++)
    {
        int32_t end = i_cols;
        while (end > 0 && ((i_shot[y * i_cols + end - 1] & 0xFF) == ' ' || (i_shot[y * i_cols + end - 1] & 0xFF) == 0))
            end--;
        for (x = 0; x < end; x++)
        {
            uint32_t u = i_CP437[i_shot[y * i_cols + x] & 0xFF];
            char b[4];
            int n;
            if (u < 0x80)
                b[0] = (char)u, n = 1;
            else if (u < 0x800)
                b[0] = (char)(0xC0 | (u >> 6)), b[1] = (char)(0x80 | (u & 0x3F)), n = 2;
            else
                b[0] = (char)(0xE0 | (u >> 12)), b[1] = (char)(0x80 | ((u >> 6) & 0x3F)), b[2] = (char)(0x80 | (u & 0x3F)), n = 3;
            fwrite(b, 1, (size_t)n, stdout);
        }
        fputc('\n', stdout);
    }
    fflush(stdout);
}

void np_con_update(void *buf, int32_t cols, int32_t rows)
{
    if (!i_on || cols != i_cols || rows != i_rows)
        return;
    if (i_shot != NULL)
        memcpy(i_shot, buf, (size_t)cols * (size_t)rows * sizeof(uint16_t));
    if (i_test == NULL)
        i_sys_update((const uint16_t *)buf);
}

void np_con_cursor(int32_t x, int32_t y, int32_t type)
{
    if (i_on && i_test == NULL)
        i_sys_cursor(x, y, type);
}

/* Fills the queues; in a test, the script's next key every other call (the program
 * draws in between), and the end when it has run out */
static void i_pump(int wait)
{
    if (!i_on)
        return;
    if (i_test != NULL)
    {
        if (i_in.nkeys > 0)
            return;
        if (++i_idle < 2)
            return;
        i_idle = 0;
        if (!i_script_next())
        {
            np_con_done();
            exit(0);
        }
        return;
    }
    i_sys_pump(wait);
}

uint32_t np_con_key(int32_t wait)
{
    uint32_t k;
    int32_t i;
    if (i_hook_key != NULL && (k = i_hook_key(wait)) != 0xFFFFFFFFu)
        return k;
    for (;;)
    {
        i_pump(wait);
        if (i_in.nkeys > 0 || !wait)
            break;
    }
    if (i_in.nkeys == 0)
        return 0;
    k = i_in.key[0];
    for (i = 1; i < i_in.nkeys; i++)
        i_in.key[i - 1] = i_in.key[i];
    i_in.nkeys--;
    return k;
}

uint32_t np_con_peekkey(void)
{
    uint32_t k;
    if (i_hook_peek != NULL && (k = i_hook_peek()) != 0xFFFFFFFFu)
        return k;
    i_pump(0);
    return i_in.nkeys > 0 ? i_in.key[0] : 0;
}

int32_t np_con_shift(void)
{
    return i_in.shift;
}

int32_t np_con_mouse(int32_t *x, int32_t *y, int32_t *buttons, int32_t *action, int32_t take)
{
    int32_t i;
    if (i_hook_mouse != NULL && (i = i_hook_mouse(x, y, buttons, action, take)) >= 0)
        return i;
    if (i_in.nmouse == 0)
        i_pump(0);
    if (i_in.nmouse == 0)
        return 0;
    *x = i_in.mouse[0][0];
    *y = i_in.mouse[0][1];
    *buttons = i_in.mouse[0][2];
    *action = i_in.mouse[0][3];
    if (take)
    {
        for (i = 1; i < i_in.nmouse; i++)
            memcpy(i_in.mouse[i - 1], i_in.mouse[i], sizeof(i_in.mouse[0]));
        i_in.nmouse--;
    }
    return 1;
}

void np_con_mousestate(int32_t *x, int32_t *y, int32_t *buttons)
{
    if (i_hook_mstate != NULL && i_hook_mstate(x, y, buttons))
        return;
    *x = i_in.mx;
    *y = i_in.my;
    *buttons = i_in.mbuttons;
}

int32_t np_con_hasmouse(void)
{
    return i_test != NULL ? 0 : 2;
}

void np_con_sleep(int32_t ms)
{
    if (i_test == NULL)
        i_sys_sleep(ms);
}
