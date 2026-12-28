#ifndef OBELISK_COLOR_NAMES_H
#define OBELISK_COLOR_NAMES_H

#include "obelisk_color.h"

class t_external_string;

// Evidence: the object has nothing but the texts and this table; edit_adventure_map and
// edit_obelisk read it. The names of the file and of the table are ours.
extern t_external_string const* const k_obelisk_color_names[k_obelisk_color_count];

#endif
