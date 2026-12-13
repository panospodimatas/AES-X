// lexilla_tos.cxx - AES-X A12: TCodeEdit on TOS -- Lexilla's catalogue for the lexers TCodeEdit makes
// (aesxcl\ax_code.c: C and C++, Pascal, Basic), in place of Lexilla.cxx's every one (its 125 lexers on a 68030's
// disk and memory for three).  Lexilla's static calls, over these.
//
// SPDX-License-Identifier: GPL-2.0-or-later

#include <cstring>
#include <string>

#include "ILexer.h"
#include "Scintilla.h"
#include "SciLexer.h"
#include "Lexilla.h"
#include "LexerModule.h"

using namespace Lexilla;

extern const LexerModule lmCPP, lmPascal, lmVB;

namespace {
const LexerModule *const modules[] = {&lmCPP, &lmPascal, &lmVB};
constexpr unsigned count = sizeof(modules) / sizeof(modules[0]);
}

extern "C" {

ILexer5 *CreateLexer(const char *name) {
	for (const LexerModule *m : modules)
		if (name && std::strcmp(m->languageName, name) == 0)
			return m->Create();
	return nullptr;
}

int GetLexerCount(void) {
	return static_cast<int>(count);
}

void GetLexerName(unsigned int index, char *name, int buflength) {
	if (buflength > 0) {
		*name = 0;
		if (index < count)
			std::strncat(name, modules[index]->languageName, static_cast<size_t>(buflength) - 1);
	}
}

LexerFactoryFunction GetLexerFactory(unsigned int) {      // (a module's factory is its own: CreateLexer by name)
	return nullptr;
}

const char *GetLibraryPropertyNames(void) {
	return "";
}

void SetLibraryProperty(const char *, const char *) {}

const char *GetNameSpace(void) {
	return "lexilla";
}

}
