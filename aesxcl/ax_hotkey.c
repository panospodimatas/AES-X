/* AESXCL (A13): a hot key field (THotKey) -- an edit field that shows the keys pressed in it ("Ctrl + Shift + S") and keeps
 * them as a shortcut; on Windows, its own control (msctls_hotkey32) over it.  And GEM's keys as virtual keys.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"

/* a key of GEM's (scan << 8 | ASCII) as a virtual key; 0 none */
int ax_key_vk(uint16_t key)
{
    int ascii = key & 0xFF, scan = key >> 8;
    if (ascii >= 'a' && ascii <= 'z')
        return ascii - 32;
    if ((ascii >= 'A' && ascii <= 'Z') || (ascii >= '0' && ascii <= '9'))
        return ascii;
    if (scan >= 0x3B && scan <= 0x44)
        return 112 + (scan - 0x3B);         /* F1 .. F10 */
    switch (scan) {
    case 0x48: return 38;                   /* up */
    case 0x50: return 40;
    case 0x4B: return 37;
    case 0x4D: return 39;
    case 0x47: return 36;                   /* home */
    case 0x4F: return 35;
    case 0x49: return 33;
    case 0x51: return 34;
    case 0x52: return 45;
    case 0x53: return 46;
    case 0x0E: return 8;                    /* backspace, tab, return, escape (no character with Ctrl) */
    case 0x0F: return 9;
    case 0x1C: case 0x72: return 13;
    case 0x01: return 27;
    default: break;
    }
    if (ascii >= 1 && ascii <= 26)
        return 'A' + ascii - 1;             /* Ctrl and a letter: the letter's key */
    return ascii == 32 ? 32 : 0;
}

static const char *key_name(int vk, char *b, size_t room)
{
    static const struct { int vk; const char *name; } t[] = {
        { 8, "Backspace" }, { 9, "Tab" }, { 13, "Enter" }, { 27, "Esc" }, { 32, "Space" }, { 33, "Page Up" }, { 34, "Page Down" },
        { 35, "End" }, { 36, "Home" }, { 37, "Left" }, { 38, "Up" }, { 39, "Right" }, { 40, "Down" }, { 45, "Insert" },
        { 46, "Delete" }, { 186, ";" }, { 187, "=" }, { 188, "," }, { 189, "-" }, { 190, "." }, { 191, "/" }, { 192, "`" },
        { 219, "[" }, { 220, "\\" }, { 221, "]" }, { 222, "'" } };
    for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); i++)
        if (t[i].vk == vk)
            return t[i].name;
    if (vk >= 112 && vk < 136)
        snprintf(b, room, "F%d", vk - 111);
    else if (vk >= 96 && vk < 106)
        snprintf(b, room, "Num %d", vk - 96);
    else
        snprintf(b, room, "%c", vk > 32 && vk < 127 ? vk : '?');
    return b;
}

static void shown(AxControl *c)
{
    char b[16], s[80] = "None";
    int k = c->hot->key;
    if (k & 0xFF)
        snprintf(s, sizeof(s), "%s%s%s%s", k & AX_SCCTRL ? "Ctrl + " : "", k & AX_SCSHIFT ? "Shift + " : "", k & AX_SCALT ? "Alt + " : "",
                 key_name(k & 0xFF, b, sizeof(b)));
    struct ax_handler was = c->ev[EV_CHANGE];
    c->ev[EV_CHANGE].fn = NULL;             /* (the user's alone is OnChange) */
    ax_set_text(c, s);
    c->ev[EV_CHANGE] = was;
    ax_nat_push(c);
}

void ax_hot_key_field(AxControl *c)
{
    if (!c || c->kind != AX_EDIT || c->hot)
        return;
    c->hot = calloc(1, sizeof(*c->hot));
    c->hot->bad = AX_HKNONE | AX_HKSHIFT, c->hot->instead = AX_SCALT;
    shown(c);
}

int ax_is_hot_key_field(const AxControl *c) { return c && c->hot; }
int ax_hot_key(const AxControl *c) { return c && c->hot ? c->hot->key : 0; }

void ax_set_hot_key(AxControl *c, int key)
{
    if (!c || !c->hot)
        return;
    c->hot->key = key & 0xFF ? key & (0xFF | AX_SCSHIFT | AX_SCCTRL | AX_SCALT) : 0;
    shown(c);
}

void ax_set_hot_key_rules(AxControl *c, int bad, int instead)
{
    if (c && c->hot)
        c->hot->bad = bad, c->hot->instead = instead;
}

/* a key with the focus in it, before the menus have it: 1 it is the field's */
int ax_hotkey_key(AxControl *c, uint16_t key, int ks)
{
    int vk = ax_key_vk(key), m = (ks & AX_SSSHIFT ? 1 : 0) | (ks & AX_SSCTRL ? 2 : 0) | (ks & AX_SSALT ? 4 : 0);
    static const int mods[8] = { 0, AX_SCSHIFT, AX_SCCTRL, AX_SCSHIFT | AX_SCCTRL, AX_SCALT, AX_SCSHIFT | AX_SCALT,
                                 AX_SCCTRL | AX_SCALT, AX_SCSHIFT | AX_SCCTRL | AX_SCALT };
    if (vk == 9 || vk == 27 || (vk == 13 && !m) || (vk == 115 && m == 4))
        return 0;                           /* (Tab, Escape, Return, Alt+F4: the form's) */
    if (!vk)
        return 1;
    int now = !m && (vk == 8 || vk == 46 || vk == 32) ? 0 : vk | (c->hot->bad & 1 << m ? mods[m] | c->hot->instead : mods[m]);
    if (now != c->hot->key) {
        ax_set_hot_key(c, now);
        ax_fire(c, EV_CHANGE);
    }
    return 1;
}
