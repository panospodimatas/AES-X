/* AESXCL (A6d): the system's language and words on Windows (ax_lang.c asks; windows.h kept apart from the AES's
 * headers) -- the user's locale ("el-GR"), and user32's own words for a message box's buttons (MB_GetString).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

/* the user's locale's name, UTF-8 ("el-GR"); 0 none */
int ax_win_locale(char *out, int room)
{
    wchar_t w[LOCALE_NAME_MAX_LENGTH];
    return GetUserDefaultLocaleName(w, LOCALE_NAME_MAX_LENGTH) &&
           WideCharToMultiByte(CP_UTF8, 0, w, -1, out, room, NULL, NULL) > 0;
}

/* Windows's display language (its own words': user32's), UTF-8 ("en-US"); 0 none */
int ax_win_ui_locale(char *out, int room)
{
    wchar_t w[LOCALE_NAME_MAX_LENGTH];
    return LCIDToLocaleName(MAKELCID(GetUserDefaultUILanguage(), SORT_DEFAULT), w, LOCALE_NAME_MAX_LENGTH, 0) &&
           WideCharToMultiByte(CP_UTF8, 0, w, -1, out, room, NULL, NULL) > 0;
}

/* user32's word for a message box's button (0 OK, 1 Cancel, 2 Abort, 3 Retry, 4 Ignore, 5 Yes, 6 No, 7 Close,
 * 8 Help), UTF-8, in the system's language; 0 none */
int ax_win_mb_word(int i, char *out, int room)
{
    typedef const wchar_t *(WINAPI *MbGetString)(UINT);
    MbGetString get = (MbGetString)(void (*)(void))GetProcAddress(GetModuleHandleA("user32.dll"), "MB_GetString");
    const wchar_t *w = get ? get((UINT)i) : NULL;
    return w && WideCharToMultiByte(CP_UTF8, 0, w, -1, out, room, NULL, NULL) > 0;
}
