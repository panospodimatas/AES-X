/* vcl.h for AESXCL: C++Builder's include, its pragmas and macros, over aesxcl.hpp.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef AESXCL_VCL_H
#define AESXCL_VCL_H
#ifdef _WIN32
#include <windows.h>                        /* (C++Builder's vcl.h has it: _tWinMain, HINSTANCE) */
#include <tchar.h>
#endif
#include "aesxcl.hpp"
#define USEFORM(file, form)                 /* (the project's forms: each its own .cpp here) */
#endif