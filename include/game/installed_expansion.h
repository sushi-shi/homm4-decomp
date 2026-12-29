// Which addition to the game is installed.
#ifndef INSTALLED_EXPANSION_H
#define INSTALLED_EXPANSION_H

class t_external_string;

// A t_expansion_version, and in this program always k_winds_of_war.
//
// Evidence: 0x00435c80, whose body several functions share, and what its callers do
// with it. The name is ours. expansion_version.h says why it is an int.
int get_installed_expansion();

// Evidence: our name for the text "x2_required_error"
extern t_external_string const k_map_needs_second_addition;

#endif
