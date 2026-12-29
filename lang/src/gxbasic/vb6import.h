/*
 * AES-X
 * gxBasic: VB6 projects into gxBasic's files
 *
 *   VBImport *im = vbimport_create(decode);
 *   vbimport_project(im, vbp, size);                  a .vbp (or none, for files alone)
 *   for i < vbimport_nfiles(im): read vbimport_file_name(im, i), then
 *       vbimport_source(im, name, text, size);         its .frm, .ctl, .bas and .cls files
 *   vbimport_run(im);
 *   vbimport_output_name(im, i), vbimport_output(im, i, &size) ...
 *   vbimport_note(im, i) ...                           what did not come across
 *   vbimport_destroy(&im);
 *
 * A VB6 form (.frm) becomes two files with its name: the code (.frm, its
 * header of controls left out) and the form (.xfm, AESBuilder's form file):
 * the controls where VB6 placed them, a Frame a group box. A user control
 * (.ctl) becomes the same two (.ctl and .xfm), its controls on a form a
 * TUserControl with what VB6 wrote of their properties. Modules (.bas) and
 * classes (.cls) are copied in UTF-8; the project (.nproj) lists them all,
 * the startup form first. VB6 wrote its files in the ANSI code page: decode
 * makes UTF-8 of them (NULL: Windows-1252). Plain C, as the compiler.
 */

#ifndef VB6IMPORT_H
#define VB6IMPORT_H

#include <stdint.h>

typedef struct _vbimport_t VBImport;

/* ANSI bytes into UTF-8 (malloc'd, '\0' at the end) */
typedef char *(*FPtr_vbimport_decode)(const char *bytes, uint32_t size);

VBImport *vbimport_create(FPtr_vbimport_decode decode);

void vbimport_destroy(VBImport **im);

void vbimport_project(VBImport *im, const char *text, uint32_t size);

uint32_t vbimport_nfiles(const VBImport *im);

/* As the .vbp names it, from its folder ("Forms\Main.frm") */
const char *vbimport_file_name(const VBImport *im, uint32_t index);

void vbimport_source(VBImport *im, const char *name, const char *text, uint32_t size);

void vbimport_run(VBImport *im);

uint32_t vbimport_noutputs(const VBImport *im);

/* A file name alone ("Main.frm", "Main.xfm", "Project1.nproj") */
const char *vbimport_output_name(const VBImport *im, uint32_t index);

const char *vbimport_output(const VBImport *im, uint32_t index, uint32_t *size);

uint32_t vbimport_nnotes(const VBImport *im);

/* "Main.frm: Timer1: a VB.Timer has no gxBasic control (left out)" */
const char *vbimport_note(const VBImport *im, uint32_t index);

#endif
