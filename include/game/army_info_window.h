// Shows what is known about an army while the right mouse button is down.
//
// Evidence: only the function that the units matched so far use is declared.
#ifndef ARMY_INFO_WINDOW_H
#define ARMY_INFO_WINDOW_H

class t_adventure_frame;
class t_creature_array;

void run_army_info_window(t_creature_array* army, t_adventure_frame* frame);

#endif
