// Brings the dead heroes of an army back to life in a town or in another place that can do it.
#ifndef RESURRECT_HEROES_H
#define RESURRECT_HEROES_H

#include <string>

class t_creature_array;
class t_window;

// The text is shown for the heroes of a player at this computer, unless the window is NULL.
void resurrect_heroes(t_creature_array& army, std::string const& text, t_window* window);

#endif
