/* AESXCL (A6d): languages -- a program's words by id from a pack folder as GemX's apps keep theirs (lang\strings.msg
 * English, lang\po\el.po, lang\po\de.po), a form from a .xfm whose words are translated as it loads, the language
 * from the system (LANG, set here) and changed while it runs: the form's words again, then its OnLanguageChange.
 * It prints what it finds (the tests read it). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"
#ifndef _WIN32
#define _putenv putenv                      /* (A7a) GemX's */
#endif

static AxControl *Form;
static int changes;

static void check(const char *what, int ok)
{
    printf("%s: %s\n", what, ok ? "ok" : "FAIL");
}

static int is(const char *a, const char *b)
{
    return a && b && !strcmp(a, b);
}

/* OnLanguageChange: what the program made in code, in the language */
static void LangFormLanguageChange(AxControl *s, void *d)
{
    (void)d;
    char line[96];
    snprintf(line, sizeof(line), ax_tr("TXT_LINES"), 3, 12);
    ax_set_caption(ax_find(s, "CodeLabel"), line);
    changes++;
}

static const AxXfmHandler handlers[] = { { "LangFormLanguageChange", (void (*)(void))LangFormLanguageChange, NULL },
                                         { NULL, NULL, NULL } };

static const char *cap(const char *name) { return ax_caption(ax_find(Form, name)); }

static void Timer(AxControl *s, void *d)
{
    (void)s, (void)d;
    static int step;
    if (++step == 1) {
        ax_set_language("de");
        check("de: form", is(cap("FileButton"), "Datei") && is(cap("EditLabel"), "Bearbeiten") &&
                          is(ax_hint(ax_find(Form, "FileButton")), "Speichern") && is(cap("MenuView"), "Ansicht"));
        AxControl *k = ax_find(Form, "Kinds");
        check("de: items, index kept", is(ax_item(k, 0), "Neu") && is(ax_item(k, 1), "\xC3\x96" "ffnen...") &&
                                       ax_item_index(k) == 1);
        check("de: in code", changes == 1 && is(cap("CodeLabel"), "3 / 12"));
        check("de: words", is(ax_tr("TXT_NEW"), "Neu") && is(ax_tr("TXT_BAD"), "%s files"));
    } else if (step == 2) {
        ax_set_language("en");
        check("en: form", is(cap("FileButton"), "File") && is(cap("EditLabel"), "Edit") && is(cap("MenuView"), "View") &&
                          is(ax_item(ax_find(Form, "Kinds"), 1), "Open..."));
        check("en: in code", changes == 2 && is(cap("CodeLabel"), "Line 3 of 12"));
        check("en: own words", is(ax_tr("AX_CANCEL"), "Cancel") && is(ax_tr("AX_FIND_NEXT"), "&Find Next"));
        ax_set_language(NULL);              /* the system's again (LANG: el_GR) */
        check("system again", is(ax_language(), "el_GR") && is(cap("FileButton"), "\xCE\x91\xCF\x81\xCF\x87\xCE\xB5\xCE\xAF\xCE\xBF"));
        printf("own words: %s %s %s\n", ax_tr("AX_YES"), ax_tr("AX_NO"), ax_tr("AX_CANCEL"));
    } else if (step == 3)
        ax_close(Form);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    _putenv("LC_ALL=");
    _putenv("LC_MESSAGES=");
    _putenv("LANG=el_GR.UTF-8");            /* (the system's language, as GemX sets it) */
    if (ax_init(argc, argv))
        return 1;
    check("system language", is(ax_system_language(), "el_GR") && is(ax_language(), "el_GR"));
    int n = ax_lang_load("lang");
    check("pack read", n == 8);
    check("words", is(ax_tr("TXT_FILE"), "\xCE\x91\xCF\x81\xCF\x87\xCE\xB5\xCE\xAF\xCE\xBF") &&   /* Αρχείο (el, of el_GR) */
                   is(ax_tr("TXT_UNTRANSLATED"), "Not in any language") && is(ax_tr("NO_SUCH_WORD"), "NO_SUCH_WORD"));
    check("fuzzy not used", is(ax_tr("TXT_NEW"), "New"));
    check("formats", is(ax_tr("TXT_LINES"), "%d / %d") && is(ax_tr("TXT_BAD"), "%s files") && ax_lang_rejected() == 1);
    ax_lang_add("TXT_MINE", "A word of the program's own");
    check("added", is(ax_tr("TXT_MINE"), "A word of the program's own"));

    Form = ax_form_load_xfm_table("lang/LangForm.xfm", handlers);
    if (!Form) {
        printf("form: %s\n", ax_xfm_error());
        return 1;
    }
    check("el: form", is(cap("FileButton"), "\xCE\x91\xCF\x81\xCF\x87\xCE\xB5\xCE\xAF\xCE\xBF") &&
                      is(ax_caption(Form), "Languages") &&
                      is(ax_hint(ax_find(Form, "FileButton")), "\xCE\x91\xCF\x80\xCE\xBF\xCE\xB8\xCE\xAE\xCE\xBA\xCE\xB5\xCF\x85\xCF\x83\xCE\xB7"));
    check("el: items", is(ax_item(ax_find(Form, "Kinds"), 0), "\xCE\x9D\xCE\xAD\xCE\xBF") && ax_item_index(ax_find(Form, "Kinds")) == 1);
    ax_set_form_position(Form, AX_POSCREENCENTER);
    AxControl *t = ax_create(AX_TIMER, Form, "Timer1");
    ax_set_interval(t, 700);
    ax_on_timer(t, Timer, NULL);
    ax_show(Form);
    ax_run();
    printf("ended\n");
    ax_done();
    return 0;
}
