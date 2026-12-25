// The fonts of the game, by height.
#ifndef STANDARD_FONTS_H
#define STANDARD_FONTS_H

#include "cached_ptr.h"

class t_font;

// The largest font that is not higher, or the smallest one there is.
t_cached_ptr<t_font> get_font(int height);

#endif
