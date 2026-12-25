// Which addition to the game is installed.
#ifndef INSTALLED_EXPANSION_H
#define INSTALLED_EXPANSION_H

class t_external_string;

// 0 for the game itself, 1 for The Gathering Storm, 2 for Winds of War. This one always says 2.
int get_installed_expansion();

extern t_external_string const k_map_needs_second_addition;

#endif
