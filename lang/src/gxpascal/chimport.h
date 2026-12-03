/*
 * AES Everywhere
 * gxPascal: a C header as a Pascal unit
 *
 *   CHImport *im = chimport_create("C:/lib/point.h");
 *   chimport_ast(im, read, ctx);         clang -x c -fsyntax-only -Xclang -ast-dump=json point.h, read as it comes
 *   chimport_defines(im, text, size);    the header's text: its #define constants
 *   chimport_run(im, "Point");
 *   chimport_unit(im, &size) ...         unit Point; its interface: const, type, routines
 *   chimport_note(im, i) ...             what did not come across
 *   chimport_destroy(&im);
 *
 * Clang reads the header as the compiler does, so the unit has what the
 * header declares (and the headers in its folder), not what it includes from
 * elsewhere: functions as cdecl externals (their C names: the program links
 * the library's C files or objects), structs as records, unions as variant
 * records, enums as Integer and their constants, typedefs as types,
 * function pointers as procedural types, #define numbers and strings as
 * constants. A pointer to char is a PAnsiChar, to void a Pointer, to T a PT
 * the unit declares. Windows x64's sizes: long is 32 bits. Plain C.
 */

#ifndef CHIMPORT_H
#define CHIMPORT_H

#include <stdint.h>
#include <stddef.h>

typedef struct _chimport_t CHImport;

/* Up to size bytes of clang's output into buf: how many (0 at its end) */
typedef size_t (*FPtr_chimport_read)(void *ctx, char *buf, size_t size);

/* header: its path as clang is given it */
CHImport *chimport_create(const char *header);

void chimport_destroy(CHImport **im);

void chimport_ast(CHImport *im, FPtr_chimport_read read, void *ctx);

void chimport_defines(CHImport *im, const char *text, uint32_t size);

void chimport_run(CHImport *im, const char *unitname);

const char *chimport_unit(const CHImport *im, uint32_t *size);

uint32_t chimport_nnotes(const CHImport *im);

const char *chimport_note(const CHImport *im, uint32_t index);

#endif
