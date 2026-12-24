// The window that holds the adventure map and everything around it.
//
// Evidence: only the functions that the units matched so far use are declared. The type information of the
// executable has the bases: t_window, t_idle_processor and t_network_message_processor.
#ifndef ADVENTURE_FRAME_H
#define ADVENTURE_FRAME_H

#include "idle_processor.h"
#include "window.h"

class t_adventure_map_window;
class t_army;

enum t_game_over_result
{
	k_game_over_lost,
	k_game_over_won
};

class t_adventure_frame : public t_window, public t_idle_processor
{
public:
	void                    game_over(t_game_over_result result, int team, bool unknown);
	void                    evaluate_victory_condition();
	t_adventure_map*        get_map() const;
	t_adventure_map_window* get_map_window() const;
	void                    update();
	bool                    update_army(t_army* army);
	void                    update_materials();
};

#endif
