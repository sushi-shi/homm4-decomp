// The window that holds the adventure map and everything around it.
//
// Evidence: only the functions that the units matched so far use are declared. The type information of the
// executable has the bases: t_window, t_idle_processor and t_network_message_processor.
#ifndef ADVENTURE_FRAME_H
#define ADVENTURE_FRAME_H

#include "counted_ptr.h"
#include "idle_processor.h"
#include "window.h"

class t_adventure_map;
class t_adventure_map_window;
class t_adventure_object;
class t_army;
class t_button;
class t_turn_duration_timer;

enum t_game_over_result
{
	k_game_over_lost,
	k_game_over_won
};

class t_adventure_frame : public t_window, public t_idle_processor
{
public:
	t_army*                 create_army(t_adventure_object* source, t_army* army, t_army* old_army); // puts it next to the source
	void                    do_quit(t_button* button);
	void                    game_over(t_game_over_result result, int team, bool unknown);
	void                    destroy_army(t_counted_ptr<t_army> army);
	void                    evaluate_victory_condition();
	t_adventure_map*        get_map() const;
	t_adventure_map_window* get_map_window() const;
	t_army*                 get_selected_army() const;
	t_counted_ptr<t_turn_duration_timer> get_turn_duration_timer() const; // 0 without a limit
	void                    refresh_path();
	void                    reset_pathfinder();
	void                    select_army(t_army* army);
	void                    update();
	void                    set_view_level(int level);
	void                    update_armies();
	void                    update_army();
	bool                    update_army(t_army* army);
	void                    update_materials();
	bool                    can_act() const
	{
		return m_unknown_188 == 0;
	}
	std::string get_cannot_act_text() const;

private:
	char m_unknown_e0[0xa8];
	int  m_unknown_188; // the player has to wait while it is not 0
};

#endif
