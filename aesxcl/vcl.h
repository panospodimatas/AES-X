/* vcl.h for AESXCL: C++Builder's include, its pragmas and macros, over aesxcl.hpp.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef AESXCL_VCL_H
#define AESXCL_VCL_H
#ifdef _WIN32
#include <windows.h>                        /* (C++Builder's vcl.h has it: _tWinMain, HINSTANCE) */
#include <tchar.h>
#else                                       /* (A7a) GemX: a C++Builder project's _tWinMain is the program's main */
#define WINAPI
#define _tWinMain(a, b, c, d) main(int ax_argc_, char **ax_argv_)
#endif
#include "aesxcl.hpp"
#define USEFORM(file, form)                 /* (the project's forms: each its own .cpp here) */
#endif