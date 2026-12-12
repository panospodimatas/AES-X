/*
 * AES-X
 * gxBasic: a compiler from the VB6 language to C (it calls gxrt, src/gxrt)
 *
 *   NBasic *nb = nbasic_create();
 *   nbasic_source(nb, "Module1.bas", text, size);     every module of the program
 *   nbasic_form(nb, "login.xfm", text, size);          login.frm's form
 *   if (nbasic_compile(nb) == 0)                       number of errors
 *       nbasic_output(nb, i, &size) ...                the C files, by nbasic_output_name()
 *   nbasic_destroy(&nb);
 *
 * For the editor, after nbasic_source() and nbasic_form() of every module and
 * instead of nbasic_compile(): nbasic_complete() and nbasic_definition().
 *
 * Plain C, no NAppGUI: the IDE links it for its code intelligence and the tool
 * (tools/gxbasic) for builds.
 */

#ifndef GXBASIC_H
#define GXBASIC_H

#include <stdint.h>

typedef struct _gxasic_t NBasic;

NBasic *nbasic_create(void);

void nbasic_destroy(NBasic **nb);

/*
 * A constant of #If and #Const, before the sources (True is -1). Already there:
 * Win32, VBA6, VBA7 and gxBasic True; Win16, Win64 and Mac False.
 */
void nbasic_define(NBasic *nb, const char *name, int64_t value);

/*
 * (A11) The constants of a target as AESBuilder names it (as gxPascal's -T): a system and a CPU, as linux-arm64;
 * or web; x64, x86 and arm64 alone are Windows's.  Windows: Win32 True, Win64 True on a 64-bit CPU.  Elsewhere Win32
 * False and the system's True: Linux and Unix (linux-), FreeBSD, BSD and Unix (freebsd-), NetBSD, BSD and Unix
 * (netbsd-), GemX, Linux and Unix (gemx-), Web (web).  0: no such target.
 */
int nbasic_target(NBasic *nb, const char *target);

void nbasic_source(NBasic *nb, const char *pathname, const char *text, uint32_t size);

/* The .xfm of a form whose code (name.frm) came by nbasic_source: same name, after it */
void nbasic_form(NBasic *nb, const char *pathname, const char *text, uint32_t size);

uint32_t nbasic_compile(NBasic *nb);

uint32_t nbasic_nmessages(const NBasic *nb);

/* "file:line:col: error: text", as clang writes them */
const char *nbasic_message(const NBasic *nb, uint32_t index);

uint32_t nbasic_noutputs(const NBasic *nb);

const char *nbasic_output_name(const NBasic *nb, uint32_t index);

const char *nbasic_output(const NBasic *nb, uint32_t index, uint32_t *size);

/*
 * The names that may go at the caret: before is the text of line (from 1) of
 * pathname up to the caret. After a dot, the members of what is before it;
 * otherwise every name the place sees that starts with the word being typed.
 * Sorted, "\n" between them; NULL if none (or in a comment or a string).
 */
const char *nbasic_complete(NBasic *nb, const char *pathname, uint32_t line, const char *before);

/*
 * (A12, gxlsp) The routine whose call the caret is in: its declaration, Name(ByVal a As Long, Optional b) As T
 * (", " between the parameters; [] an optional built-in's), and in *active the argument the caret is at (0 the
 * first); NULL if none.  before as nbasic_complete's: the call's ( on the line, or a Sub's name first on it.
 */
const char *nbasic_signature(NBasic *nb, const char *pathname, uint32_t line, const char *before, uint32_t *active);

/* Where the name that ends before (line's text up to the end of the name) is declared: 1 and the place, or 0 */
int nbasic_definition(NBasic *nb, const char *pathname, uint32_t line, const char *before, const char **defpath, uint32_t *defline, uint32_t *defcol);

/* The handlers a form's control of kind (nform's nfkind_t) may have: bit 0 ctl_Click, bit 1 ctl_Change */
uint32_t nbasic_form_events(uint32_t kind);

#endif
