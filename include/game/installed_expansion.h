// Which addition to the game is installed.
#ifndef INSTALLED_EXPANSION_H
#define INSTALLED_EXPANSION_H

#include "expansion_version.h"

class t_external_string;

// The last one: this program always says k_winds_of_war.
//
// Evidence: 0x00435c80, whose body several functions share, and what its callers do
// with it. The name is ours.
t_expansion_version get_installed_expansion();

// Evidence: our name for the text "x2_required_error"
extern t_external_string const k_map_needs_second_addition;

#endif
