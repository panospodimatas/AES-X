/*
 * AES Everywhere
 * gxPascal: Delphi projects into gxPascal's files
 *
 *   DfmImport *im = dfmimport_create(decode);
 *   dfmimport_project(im, dpr, size);                 a .dpr (or none, for files alone)
 *   for i < dfmimport_nfiles(im): read dfmimport_file_name(im, i), then
 *       dfmimport_source(im, name, data, size);        its units (.pas) and forms (.dfm)
 *   dfmimport_run(im);
 *   dfmimport_output_name(im, i), dfmimport_output(im, i, &size) ...
 *   dfmimport_note(im, i) ...                         what did not come across
 *   dfmimport_destroy(&im);
 *
 * A form's .dfm (text or binary) becomes the .nform of its unit: the controls
 * placed in pixels become rows of a grid (nfplace), a GroupBox a titled
 * layout, a Panel a layout, a RadioGroup its radio buttons, a PageControl its
 * pages one under another; the main menu the form's menu bar, Timers its
 * timers, OnClick = Button1Click its "on click Button1Click". The unit's
 * {$R *.dfm} becomes {$R *.nform}, its uses lose Delphi's Windows-only units
 * (Vcl.StdCtrls is StdCtrls), and the fields of the form's class follow the
 * controls (TBitBtn is a TButton; a Panel's field goes). The .dpr loses its
 * {$R *.res}; the project (.nproj) lists the program, the units and forms.
 * Files written in an ANSI code page (Delphi 2007 and before) are made UTF-8
 * by decode (NULL: Windows-1252). Plain C, as the compiler.
 */

#ifndef DFMIMPORT_H
#define DFMIMPORT_H

#include <stdint.h>

typedef struct _dfmimport_t DfmImport;

/* ANSI bytes into UTF-8 (malloc'd, '\0' at the end) */
typedef char *(*FPtr_dfmimport_decode)(const char *bytes, uint32_t size);

DfmImport *dfmimport_create(FPtr_dfmimport_decode decode);

void dfmimport_destroy(DfmImport **im);

void dfmimport_project(DfmImport *im, const char *text, uint32_t size);

uint32_t dfmimport_nfiles(const DfmImport *im);

/* As the .dpr names it, from its folder ("Forms\Main.pas", "Forms\Main.dfm") */
const char *dfmimport_file_name(const DfmImport *im, uint32_t index);

void dfmimport_source(DfmImport *im, const char *name, const char *data, uint32_t size);

void dfmimport_run(DfmImport *im);

uint32_t dfmimport_noutputs(const DfmImport *im);

/* A file name alone ("Main.pas", "Main.nform", "Project1.dpr", "Project1.nproj") */
const char *dfmimport_output_name(const DfmImport *im, uint32_t index);

const char *dfmimport_output(const DfmImport *im, uint32_t index, uint32_t *size);

uint32_t dfmimport_nnotes(const DfmImport *im);

/* "Main.dfm: Image1: a TImage's picture is left out" */
const char *dfmimport_note(const DfmImport *im, uint32_t index);

#endif
