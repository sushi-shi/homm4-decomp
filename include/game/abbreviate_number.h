// Numbers as short text: 12,345 or, where that is too long, 12.3k.
#ifndef ABBREVIATE_NUMBER_H
#define ABBREVIATE_NUMBER_H

#include <string>

class t_font;

std::string abbreviate_number(int number, int max_length);
std::string abbreviate_number(int number, t_font const& font, int max_width);

#endif
