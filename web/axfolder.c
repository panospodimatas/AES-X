/* axfolder.c - A10 W8's test program: a TSelectDirectoryDialog in a page (the browser's folder picker, the folder
 * copied into the page), its files listed and a file written in it (written back to the person's folder).
 *
 * Prints what happens (web\test.py's case folder reads it):
 *   folder: PATH            the folder chosen ("folder: cancelled")
 *   folder: N files: A, B   its files, sorted
 *   folder: wrote NOTE.TXT  a file written in it and closed
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"

static AxControl *Form1, *FolderDialog1, *LabelFolder;

static int by_name(const void *a, const void *b)
{
    return strcmp(*(char *const *)a, *(char *const *)b);
}

static void FolderClick(AxControl *Sender, void *data)
{
    (void)Sender, (void)data;
    if (!ax_execute(FolderDialog1)) {
        printf("folder: cancelled\n");
        return;
    }
    const char *dir = ax_file_name(FolderDialog1);
    printf("folder: %s\n", dir);
    ax_set_caption(LabelFolder, dir);
    char *names[64];
    int n = 0;
    DIR *d = opendir(dir);
    struct dirent *e;
    while (d && (e = readdir(d)) && n < 64)
        if (e->d_name[0] != '.')
            names[n++] = strdup(e->d_name);
    if (d)
        closedir(d);
    qsort(names, (size_t)n, sizeof(names[0]), by_name);
    printf("folder: %d files:", n);
    for (int i = 0; i < n; i++) {
        printf("%s %s", i ? "," : "", names[i]);
        free(names[i]);
    }
    printf("\n");
    char path[1200];
    snprintf(path, sizeof(path), "%s/NOTE.TXT", dir);
    FILE *f = fopen(path, "w");
    if (f) {
        fputs("written by AESXCL in a web page\n", f);
        fclose(f);
        printf("folder: wrote NOTE.TXT\n");
    } else {
        printf("folder: NOTE.TXT not written\n");
    }
}

static void CloseClick(AxControl *Sender, void *data)
{
    (void)Sender, (void)data;
    ax_close(Form1);
}

static AxControl *make(AxKind kind, const char *name, const char *caption, int l, int t, int w, int h)
{
    AxControl *c = ax_create(kind, Form1, name);
    ax_set_caption(c, caption);
    ax_set_bounds(c, l, t, w, h);
    return c;
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (ax_init(argc, argv))
        return 1;
    Form1 = ax_create(AX_FORM, NULL, "Form1");
    ax_set_caption(Form1, "AESXCL: a folder");
    ax_set_bounds(Form1, 160, 120, 420, 150);
    FolderDialog1 = ax_create_component("TSelectDirectoryDialog", Form1, "FolderDialog1");
    ax_set_title(FolderDialog1, "Choose a folder");
    LabelFolder = make(AX_LABEL, "LabelFolder", "No folder yet", 16, 16, 380, 20);
    AxControl *b = make(AX_BUTTON, "ButtonFolder", "&Folder...", 16, 60, 90, 28);
    ax_on_click(b, FolderClick, NULL);
    b = make(AX_BUTTON, "ButtonClose", "&Close", 306, 60, 90, 28);
    ax_set_cancel(b, 1);
    ax_on_click(b, CloseClick, NULL);
    ax_show(Form1);
    ax_run();
    printf("ended\n");
    ax_done();
    return 0;
}
