/*
 * AES-X
 * gxPascal: a compiler from Object Pascal (Delphi style, and the Atari ST's
 * Pure Pascal, ST Pascal Plus and Personal Pascal as modes) to C. The C calls
 * nprt (src/nprt) and gxrt (src/gxrt).
 *
 *   NPascal *np = npascal_create();
 *   npascal_search(np, "rtl");                         where units are found (or npascal_loader)
 *   npascal_target(np, "x64");                         the target's {$IFDEF} symbols
 *   npascal_source(np, "Hello.dpr", text, size);       the program
 *   if (npascal_compile(np) == 0)                      number of errors
 *       npascal_output(np, i, &size) ...               the C files, by npascal_output_name()
 *   npascal_destroy(&np);
 *
 * Plain C, no NAppGUI: the IDE links it as well as the tool (tools/gxpascal).
 */

#ifndef GXPASCAL_H
#define GXPASCAL_H

#include <stdint.h>

typedef struct _npascal_t NPascal;

/*
 * Finds a unit's source: name as the program wrote it (case does not matter);
 * from is the file that asked (for its folder). Returns the text (malloc'd, the
 * compiler frees it) and its pathname (malloc'd too), or NULL. Also asked for
 * {$I file} includes, with the file's name as written.
 */
typedef char *(*NPLoad)(void *user, const char *name, int include, const char *from, char **pathname, uint32_t *size);

NPascal *npascal_create(void);

void npascal_destroy(NPascal **np);

void npascal_loader(NPascal *np, NPLoad load, void *user);

/* A folder where units are looked for after the folder of the file that uses them (the RTL's ...) */
void npascal_search(NPascal *np, const char *dir);

/* A folder of Turbo Pascal's world (Free Vision, Objects, Graph): a unit in Turbo Pascal's
 * or Free Pascal's mode looks here before npascal_search()'s folders, a Delphi one after
 * them, so Free Vision's Dialogs and Menus and the forms' Dialogs and Menus each have theirs */
void npascal_search_tp(NPascal *np, const char *dir);

/* AESBuilder's folders under root: gxpascal/rtl, and Free Pascal's Objects and Free Vision
 * (gxpascal/fpc/objects, gxpascal/fpc/fv, npascal_search_tp) with the Video, Keyboard, Mouse
 * units' common parts (gxpascal/fpc/rtl-console) */
void npascal_search_root(NPascal *np, const char *root);

/*
 * How the compiler finds a file without a loader of its own: a unit as
 * <name>.pas (.pp, .p), an include as name (.inc, .pas, .i), beside from, then
 * in npascal_search()'s folders, whatever the case of the name. For a loader
 * that has some sources of its own (the editor's open files).
 */
char *npascal_file(NPascal *np, const char *name, int include, const char *from, char **pathname, uint32_t *size);

/*
 * The {$IFDEF} symbols of a target as AESBuilder names it: x64, x86, arm64,
 * linux-x64, linux-x86, linux-arm64, linux-arm, linux-riscv64, web, gemx-x64
 * (WINDOWS MSWINDOWS WIN64 CPUX64 CPU64 ..., LINUX UNIX ..., WEB, GEMX). 0 if unknown.
 */
int npascal_target(NPascal *np, const char *target);

/* A symbol of {$IFDEF}, before the sources (WINDOWS, LINUX, CPU64 ...) */
void npascal_define(NPascal *np, const char *name);
void npascal_undefine(NPascal *np, const char *name);

/* The mode of units that say none: delphi (the default), tp, purepascal, stpascal, personal; 0 if unknown */
int npascal_mode(NPascal *np, const char *mode);

/* The program (or library) file */
void npascal_source(NPascal *np, const char *pathname, const char *text, uint32_t size);

uint32_t npascal_compile(NPascal *np);

/*
 * For the editor, instead of npascal_compile(): the errors only (no C), the
 * names that may follow before (the text of line, from 1, of pathname up to the
 * caret: after "a.b." a's b's members, otherwise every name the place sees,
 * those that start with the word being typed; sorted, "\n" between them, NULL if
 * none or in a comment or a string), and where the name that ends before is
 * declared (1 and the place, or 0). Each compiles the program once.
 */
uint32_t npascal_check(NPascal *np);

const char *npascal_complete(NPascal *np, const char *pathname, uint32_t line, const char *before);

int npascal_definition(NPascal *np, const char *pathname, uint32_t line, const char *before, const char **defpath, uint32_t *defline, uint32_t *defcol);

/*
 * (A12, gxlsp) The routine whose call the caret is in (before as npascal_complete's: the call's ( on the line):
 * its declaration, "function Name(const A: Integer; var B): Boolean" ("; " between the parameters; [] an optional
 * part of a built-in's), one a line for each overload, and in *active the argument the caret is at (0 the first);
 * NULL if none. Compiles the program once.
 */
const char *npascal_signature(NPascal *np, const char *pathname, uint32_t line, const char *before, uint32_t *active);

/*
 * For the debugger, instead of npascal_compile(): the variables the routine at
 * line of pathname sees, one a line: C name, name, type, how its value shows
 * (i integer, b Boolean, c Char, w WideChar, e enumeration, r real, s string,
 * S short string, C class, R record, D dynamic array, A array, T set, P pointer,
 * O other) and an enumeration's values (Red=0,Green=1), tabs between them.
 */
const char *npascal_locals(NPascal *np, const char *pathname, uint32_t line);

/*
 * For the form designer, what a unit's form binds ({$R *.nform}): the class of a
 * component (comp: its .nform word, the descriptors'; NULL: the kind's, nform's
 * nfkind_t: 1 label ... 24 a file list; 26 a menu item, 27 a timer), TButton ...;
 * the property an event of it (nform's word: "click", "change", "select",
 * "moved", "focus") sets, "OnClick", NULL if gxPascal has none; and its
 * handler's parameters, "(Sender: TObject)".
 */
const char *npascal_form_class(uint32_t kind, const char *comp);

const char *npascal_form_event(uint32_t kind, const char *comp, const char *event);

const char *npascal_form_params(uint32_t kind, const char *comp, const char *event);

uint32_t npascal_nmessages(const NPascal *np);

/* "file:line:col: error: text", as clang writes them */
const char *npascal_message(const NPascal *np, uint32_t index);

uint32_t npascal_noutputs(const NPascal *np);

const char *npascal_output_name(const NPascal *np, uint32_t index);

const char *npascal_output(const NPascal *np, uint32_t index, uint32_t *size);

#endif
