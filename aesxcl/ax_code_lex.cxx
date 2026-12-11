// ax_code_lex.cxx - AESXCL: TCodeEdit's lexers where Lexilla is built in (A7c: GemX): Lexilla's CreateLexer for
// the languages ax_code.c colours (C and C++, Pascal and the form files, Basic), Lexilla's own lexers
// SPDX-License-Identifier: GPL-2.0-or-later

#include <cstring>
#include <string>
#include <string_view>
#include <vector>
#include <map>
#include <optional>

#include "ILexer.h"
#include "Scintilla.h"
#include "SciLexer.h"
#include "LexerModule.h"
#include "Lexilla.h"

using namespace Lexilla;

extern const LexerModule lmCPP;
extern const LexerModule lmPascal;
extern const LexerModule lmVB;
extern const LexerModule lmNull;

namespace {

const LexerModule *const modules[] = {&lmCPP, &lmPascal, &lmVB, &lmNull};

}

extern "C" {

Scintilla::ILexer5 *CreateLexer(const char *name) {
	for (const LexerModule *lm : modules)
		if (lm->languageName && std::strcmp(lm->languageName, name) == 0)
			return lm->Create();
	return nullptr;
}

int GetLexerCount() {
	return static_cast<int>(sizeof(modules) / sizeof(modules[0]));
}

void GetLexerName(unsigned int index, char *name, int buflength) {
	*name = 0;
	if (index < sizeof(modules) / sizeof(modules[0]) && buflength > 0) {
		std::strncpy(name, modules[index]->languageName, static_cast<size_t>(buflength) - 1);
		name[buflength - 1] = 0;
	}
}

}
