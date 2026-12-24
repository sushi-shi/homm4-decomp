// The window that holds the adventure map and everything around it.
//
// Evidence: only the functions that the units matched so far use are declared. The type information of the
// executable has the bases: t_window, t_idle_processor and t_network_message_processor.
#ifndef ADVENTURE_FRAME_H
#define ADVENTURE_FRAME_H

#include "counted_ptr.h"
#include "handler.h"
#include "idle_processor.h"
#include "window.h"

class t_adventure_map;
class t_adventure_map_window;
class t_adventure_object;
class t_army;
class t_artifact;
class t_creature_array;
class t_town;
struct t_spellbook_window_data;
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
	void                    do_town_dialog(t_town* town, t_army* army);
	t_army*                 create_army(t_adventure_object* source, t_army* army, t_army* old_army); // puts it next to the source
	void                    check_for_event_triggers();
	void                    do_quit(t_button* button);
	void                    game_over(t_game_over_result result, int team, bool unknown);
	void                    destroy_army(t_counted_ptr<t_army> army);
	void                    evaluate_victory_condition();
	bool                    cast_adventure_spell(t_creature_array& army, int slot, t_spellbook_window_data const& data,
	                                             t_town* town);
	bool                    can_act() const // false while the turn of another player is shown again
	{
		return m_replay_map == 0;
	}
	std::string             get_cannot_act_text() const;
	int                     get_displayed_day() const; // of the turn that is shown
	int                     get_displayed_player_number() const;
	t_adventure_map*        get_replay_map() const // 0 unless the frame shows the turn of another player again
	{
		return m_replay_map;
	}
	t_adventure_map*        get_map() const;
	t_adventure_map_window* get_map_window() const;
	t_army*                 get_selected_army() const;
	int                     get_team_view() const; // whose shroud is drawn
	t_counted_ptr<t_turn_duration_timer> get_turn_duration_timer() const; // 0 without a limit
	void                    refresh_path();
	void                    reset_pathfinder();
	void                    run_army_dialog(t_army* army, t_army* other_army, int slot, bool is_other_army,
	                                        t_handler enemy_attack_handler);
	void                    select_army(t_army* army);
	void                    select_town(t_town* town, bool unknown);
	void                    set_in_combat(bool in_combat); // the name is that of homm4-symbols
	void                    update();
	void                    set_view_level(int level);
	void                    update_armies();
	void                    update_army();
	bool                    update_army(t_army* army);
	void                    update_materials();
	bool                    can_act() const // not while the game replays the turns of the others
	{
		return m_replay_map == 0;
	}
	std::string get_cannot_act_text() const;

private:
	char             m_unknown_90[0xa8];
	t_adventure_map* m_replay_map;
};

// Asks for the artifact that a menu command of the cheats gives.
bool create_artifact_cheat(int command, t_artifact& artifact);

#endif
