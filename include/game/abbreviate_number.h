// Numbers as short text: 12,345 or, where that is too long, 12.3k.
#ifndef ABBREVIATE_NUMBER_H
#define ABBREVIATE_NUMBER_H

#include <string>

#include "fixed_ints.h"

class t_font;

std::string abbreviate_number(i32 number, i32 max_length);
std::string abbreviate_number(i32 number, t_font const& font, i32 max_width);

#endif
