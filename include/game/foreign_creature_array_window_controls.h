// Limits what the user can do with the creatures of an ally that stand in a window with their own.
#ifndef FOREIGN_CREATURE_ARRAY_WINDOW_CONTROLS_H
#define FOREIGN_CREATURE_ARRAY_WINDOW_CONTROLS_H

class t_adventure_map;
class t_creature_array_window;

void clear_foreign_creature_array_window_controls(t_creature_array_window* window);
void setup_foreign_creature_array_window_controls(t_adventure_map& map, t_creature_array_window* window);

#endif
