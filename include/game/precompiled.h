// The first include of every source file: the headers of the precompiled header.
//
// Evidence: the name is ours. In the debug map 46 units that use no string end without the initializer of
// <locale>'s template statics, which <string> brings along. In Complete all 46 end with it. And Complete has a
// new object between popup_window and profile, 0x007e7820, that holds this initializer and nothing else: the
// source with /Yc. That the header was precompiled shows at 0x0063afa0 (docs/matching/README.md, /Yu).
#ifndef PRECOMPILED_H
#define PRECOMPILED_H

#include <string>

#endif
