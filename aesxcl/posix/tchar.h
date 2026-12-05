/* tchar.h for AESXCL on GemX (A7a): what a C++Builder project's main file takes from Windows's -- its text is
 * UTF-8 chars (no UNICODE), _tWinMain the program's main (vcl.h).
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef AESXCL_TCHAR_H
#define AESXCL_TCHAR_H
#ifndef _WIN32
typedef char TCHAR;
typedef char *LPTSTR;
typedef const char *LPCTSTR;
typedef void *HINSTANCE;
#ifndef _T
#define _T(x) x
#define _TEXT(x) x
#endif
#endif
#endif
