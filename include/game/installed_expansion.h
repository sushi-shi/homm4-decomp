// Which addition to the game is installed.
#ifndef INSTALLED_EXPANSION_H
#define INSTALLED_EXPANSION_H

// 0 for the game itself, 1 for The Gathering Storm, 2 for Winds of War. This one always says 2.
// Evidence: 0x00435c80, whose body several functions share, and what its callers do with it. The name is ours.
int get_installed_expansion();

#endif
