/*
 * AES Everywhere
 * ncdialog: the system's own dialogs, for every language: open and save a file, choose a
 * folder, a colour or a font
 *
 * Windows' common dialogs; on Linux GTK's choosers. A web page has none, so each is
 * cancelled. On GemX a file is GEM's file selector (one file, the filter's first pattern);
 * GEM has no colour, font or folder dialog, so those are cancelled. gxBasic's
 * CommonDialog and the dialog components (TOpenDialog...) are both made on this.
 *
 * NCDlg's strings are the caller's to set (ncdlg_set) and this module's to replace
 * (malloc'd, ending in two NULs so several files' FileName can be walked; free them with
 * ncdlg_free). Colours are TColor's (0x00BBGGRR).
 */

#ifndef NCDIALOG_H
#define NCDIALOG_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _ncdlg_t
{
    char *filename;  /* in and out; several files (flags 0x200): the folder, then the names, NUL between */
    char *filetitle; /* out: the file's name without its folder */
    char *filter;    /* "Text (*.txt)|*.txt|All|*.*" */
    char *initdir;
    char *title;
    char *defext;
    char *fontname;
    int32_t filterindex; /* from 1 */
    int32_t flags;       /* VB6's cdl flags (Windows' OFN_, CF_, CC_) */
    uint32_t color;
    int32_t maxfilesize;
    int bold;
    int italic;
    int underline;
    int strike;
    float fontsize;
} NCDlg;

/* What each gives: chosen, cancelled, or the dialog could not open */
#define NCDLG_OK 1
#define NCDLG_CANCEL 0
#define NCDLG_FAILED (-1)

void ncdlg_init(NCDlg *d);

void ncdlg_free(NCDlg *d);

/* A string field set to a copy of s (NULL: none) */
void ncdlg_set(char **field, const char *s);

int ncdlg_file(NCDlg *d, const int save);

/* filename: the folder chosen */
int ncdlg_folder(NCDlg *d);

int ncdlg_color(NCDlg *d);

int ncdlg_font(NCDlg *d);

#ifdef __cplusplus
}
#endif

#endif
