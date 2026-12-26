// The first include of every source file: the headers of the precompiled header.
//
// Evidence: the name is ours. Complete has an object between popup_window and profile, 0x007e7820,
// that holds one initializer, of ctype<wchar_t>::id, and nothing else: the source with /Yc.
// <istream> gives it, and <string> includes that. What else could stand here and what cannot:
// docs/matching/README.md, The precompiled header.
#ifndef PRECOMPILED_H
#define PRECOMPILED_H

#include <string>

// Evidence: this one is ours, not the original's. Here its macros move the
// classes of the fewest units.
#include "va.h"

#endif
