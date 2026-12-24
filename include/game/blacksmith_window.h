// Buying artifacts from a blacksmith.
#ifndef BLACKSMITH_WINDOW_H
#define BLACKSMITH_WINDOW_H

#include "cached_ptr.h"

#include <string>

class t_bitmap_group;
class t_button;
class t_window;

// The images of the button are the layers whose names begin with the name.
t_button* create_blacksmith_button(std::string const& name, t_cached_ptr<t_bitmap_group> bitmaps, t_window* parent);

#endif
