// Which addition to the game is installed.
#ifndef INSTALLED_EXPANSION_H
#define INSTALLED_EXPANSION_H

class t_external_string;

// 0 for the game itself, 1 for The Gathering Storm, 2 for Winds of War. This one always says 2.
//
// Evidence: 0x00435c80, whose body several functions share, and what its callers do
// with it. The name is ours.
int get_installed_expansion();

// Evidence: our name for the text "x2_required_error"
extern t_external_string const k_map_needs_second_addition;

#endif
