// The first include of every source file: the headers of the precompiled header.
//
// Evidence: the name is ours. Complete has an object between popup_window and profile, 0x007e7820,
// that holds one initializer, of ctype<wchar_t>::id, and nothing else: the source with /Yc.
// <istream> gives it, and <string> includes that. What else could stand here and what cannot:
// docs/matching/README.md, The precompiled header.
#ifndef PRECOMPILED_H
#define PRECOMPILED_H

// FLAGGED FOR CLEANUP (accepted for 100%): <stddef.h>. Some header stood in front of <string>: only
// then the streams' classes lie in the compiler's memory where the type information of adventure_ai
// has them. Which one is not known. <string> reads <stddef.h> anyway, so it brings no name;
// <functional>, <iosfwd>, <limits>, <math.h>, <memory> or <utility> would do the same.
#include <stddef.h>
// Evidence: the debug build had no common header, and in its adventure_ai other headers stand in
// front of <string>.
#ifndef _DEBUG
#include <string>
// FLAGGED FOR CLEANUP (accepted for 100%): <map> and <vector>. The campaign editor reads this header
// as text, and there get_town_type_name (0x647570) and get_alignment_name (0x6479c0) have the
// original's frame only with 20 to 45 names more in front, counted modulo 64. These two bring 32 and
// leave every other function of both programs as it is. Of seven containers alone and in pairs no
// other choice does, but by the calculation one set of the library's headers in 57 fits by chance,
// no second witness speaks for them, and one more include in town_properties itself would do as well.
#include <map>
#include <vector>
#endif

// Evidence: this one is ours, not the original's. Here its macros move the
// classes of the fewest units.
#include "va.h"

#endif
