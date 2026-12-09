/* files_web.c - AESXCL's Open and Save dialogs in a page (A10 W4): the browser's own (web\shell.html's
 * axwFileDialog), the program waiting for them by ASYNCIFY.
 *
 *   open: the browser's file picker; the file chosen is copied into the page's home (/home/web_user/NAME) and its
 *         path given back -- the program reads it there as any file
 *   save: the browser's save picker (Edge, Chrome: the File System Access API) -- the program writes the path given
 *         and the page writes the file back to the person's file as the program closes it; elsewhere a download of
 *         it, by the name asked for
 *   folder (save 2, W8): the browser's folder picker (showDirectoryPicker; else an <input webkitdirectory>) -- the
 *         folder's files copied into the page's home (/home/web_user/NAME/...) and its path given back; a file the
 *         program writes in it and closes is written back to the person's folder (the picker's alone)
 *
 * The person picks; a test names the file instead (?inject='s or ?steps='s file:NAME, Module.axwNextFile).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <emscripten.h>

EM_JS_DEPS(axw_files_deps, "$stringToNewUTF8,$UTF8ToString");

EM_ASYNC_JS(char *, axw_file_ask, (int save, const char *title, const char *filter, int filter_index,
                                   const char *file_name), {
    var path = '';
    try {
        path = await Module.axwFileDialog(save, UTF8ToString(title), UTF8ToString(filter), filter_index,
                                          UTF8ToString(file_name));
    } catch (e) {
        console.warn('file dialog: ' + e);
        path = '';
    }
    return stringToNewUTF8(path || '');
});

void axw_present(void);                 /* (gemsys_web.c) */

int axw_file_dialog(int save, const char *title, const char *filter, int filter_index, const char *file_name,
                    char *path, int room)
{
    axw_present();                      /* (what is drawn so far, on the canvas while the browser's dialog is up) */
    char *got = axw_file_ask(save, title ? title : "", filter ? filter : "", filter_index, file_name ? file_name : "");
    int ok = got && got[0];
    if (ok)
        snprintf(path, (size_t)room, "%s", got);
    free(got);
    return ok;
}
