// The first include of every source file: the headers of the precompiled header.
//
// Evidence: the name is ours. Complete has an object between popup_window and profile, 0x007e7820,
// that holds one initializer, of ctype<wchar_t>::id, and nothing else: the source with /Yc.
// <istream> gives it, and <string> includes that. What else could stand here and what cannot:
// docs/matching/README.md, The precompiled header.
#ifndef PRECOMPILED_H
#define PRECOMPILED_H

// Chosen for the match, not proven: <stddef.h>. <string> reads it anyway, so it brings no name. In
// front it moves the streams' classes in the compiler's memory to where the type information of
// adventure_ai has them. <iosfwd> or <utility> would do the same.
#include <stddef.h>
// Evidence: the debug build had no common header, and in its adventure_ai other headers stand in
// front of <string>.
#ifndef _DEBUG
#include <string>
#endif

// Evidence: this one is ours, not the original's. Here its macros move the
// classes of the fewest units.
#include "va.h"

#endif
