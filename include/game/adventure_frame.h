// The window that holds the adventure map and everything around it.
//
// Evidence: the type information of the executable has the bases; the destructor (0x004A48D0) fixes the places of the
// members that own something. The debug map has the names of the functions.
#ifndef ADVENTURE_FRAME_H
#define ADVENTURE_FRAME_H

#include <list>
#include <string>

#include "counted_ptr.h"
#include "handler.h"
#include "idle_processor.h"
#include "network_message_processor.h"
#include "shared_ptr.h"
#include "window.h"

class t_adventure_map;
class t_adventure_map_window;
class t_adventure_object;
class t_adventure_path_finder;
class t_army;
class t_button;
class t_button_cache;
class t_creature_array;
class t_creature_array_window;
class t_hero;
class t_town;
class t_town_list;
class t_turn_duration_timer;
struct t_adv_map_point;
struct t_spellbook_window_data;

enum t_direction;

enum t_game_over_result
{
	k_game_over_lost,
	k_game_over_won
};

class t_adventure_frame : public t_window, public t_idle_processor, public t_network_message_processor
{
public:
	virtual ~t_adventure_frame();

	bool                    ai_cast_summon_boat(t_creature_array& army, t_hero& hero, t_adv_map_point const& point);
	bool                    attach_normal_adventure_map();
	bool                    attach_replay_adventure_map();
	bool                    can_act() const // not while the game replays the turns of the others
	{
		return m_replay_map == 0;
	}
	bool                    cast_adventure_spell(t_creature_array& army, int caster, t_spellbook_window_data const& data,
	                                             t_town* town);
	void                    check_for_event_triggers();
	t_army*                 create_army(t_adventure_object* source, t_army* army, t_army* old_army); // puts it next to the source
	void                    destroy_army(t_counted_ptr<t_army> army);
	void                    do_end_game_dialogs();
	void                    do_quit(t_button* button);
	void                    do_save_and_quit(t_button* button);
	void                    do_town_dialog(t_town* town, t_army* army);
	void                    evaluate_victory_condition();
	void                    force_end_turn();
	void                    game_over(t_game_over_result result, int team, bool unknown);
	std::string             get_cannot_act_text() const;
	int                     get_displayed_day() const; // of the turn that is shown
	int                     get_displayed_player_number() const;
	t_adventure_map*        get_map() const;
	t_adventure_map_window* get_map_window() const;
	t_adventure_path_finder* get_path_finder() const
	{
		return m_path_finder.get();
	}
	t_counted_ptr<t_adventure_map> const& get_replay_map() const // 0 unless the frame shows the turn of another player again
	{
		return m_replay_map;
	}
	t_army*                 get_selected_army() const;
	t_creature_array*       get_selected_creatures() const; // of the army or of the town
	int                     get_team_view() const; // whose shroud is drawn
	t_counted_ptr<t_turn_duration_timer> get_turn_duration_timer() const; // 0 without a limit
	void                    hide_player_info();
	virtual bool            key_down(t_key_event event);
	virtual bool            key_press(char character);
	virtual bool            key_up(t_key_event event);
	void                    keyboard_move_army(t_direction direction);
	void                    main_menu();
	void                    marketplace();
	virtual bool            menu_click(int item);
	virtual void            mouse_move(t_mouse_event const& event);
	void                    move_selected_army(t_button* button);
	virtual void            on_close();
	virtual void            on_idle();
	virtual void            on_size_change(t_screen_rect const& rect);
	void                    play_win_lose_cinematic();
	virtual bool            process_message(t_counted_ptr<t_network_message> message);
	void                    puzzle_window();
	void                    quest_log_window();
	void                    refresh_path();
	void                    replay_turn();
	void                    replay_turn_finish();
	void                    reset_pathfinder();
	void                    resize_view(t_screen_rect const& rect);
	void                    run_army_dialog(t_army* left_army, t_army* right_army, int selected, bool unknown, t_handler handler);
	void                    select_army(t_army* army);
	void                    select_town(t_town* town, bool unknown);
	void                    set_day(int day);
	void                    set_in_combat(bool in_combat); // the name is that of homm4-symbols
	void                    set_team_view();
	void                    set_team_view(int team);
	void                    set_view_level(int level);
	void                    show_player_info();
	void                    start_army_moving(t_army* army);
	void                    start_new_game(t_counted_ptr<t_adventure_map> map);
	void                    start_saved_game();
	void                    toggle_players_as_ai(bool unknown);
	void                    update();
	void                    update_armies();
	void                    update_army();
	bool                    update_army(t_army* army);
	void                    update_buttons();
	void                    update_materials();
	void                    update_towns();

protected:
	void        autosave_game();
	bool        cast_endurance(t_creature_array& army, int caster, t_spellbook_window_data const& data);
	bool        cast_healing(t_creature_array& army, int caster, t_spellbook_window_data const& data);
	bool        cast_mana(t_creature_array& army, int caster, t_spellbook_window_data const& data);
	bool        cast_mass_healing(t_creature_array& army, int caster, t_spellbook_window_data const& data);
	bool        cast_mire(t_creature_array& army, int caster, t_spellbook_window_data const& data, t_town* town);
	bool        cast_pathfinding(t_creature_array& army, int caster, t_spellbook_window_data const& data);
	bool        cast_summon_boat(t_creature_array& army, int caster, t_spellbook_window_data const& data);
	bool        cast_targeted_adventure_spell(t_creature_array& army, int caster, t_spellbook_window_data const& data);
	bool        cast_town_gate(t_creature_array& army, int caster, t_spellbook_window_data const& data, t_town* town);
	void        create_adventure_map_window();
	t_button*   create_button(char const* name, t_button_cache const& cache, t_screen_point point);
	void        create_buttons();
	void        creature_double_click(t_creature_array_window* window, int index);
	void        dig();
	void        end_turn_animation_finished(t_window* window);
	void        end_turn_click(t_button* button);
	void        free_experience();
	void        game_menu(t_button* button);
	t_direction get_scroll_direction(t_screen_point const& point, int& speed) const;
	void        gold_bar_clicked(t_button* button);
	void        initialize();
	void        kingdom_overview();
	void        kingdom_overview_click(t_button* button);
	void        kingdom_trade();
	void        layer_view_click(t_button* button);
	void        learn_spells_cheat();
	void        load_game();
	void        materials_cheat();
	void        net_drop(char const* text);
	void        new_campaign();
	void        new_scenario();
	void        options();
	void        process_arriving_caravans();
	void        process_arriving_caravans_generate_external_armies(t_town_list& towns, t_town_list& other_towns, int& unknown_1,
	                                                               t_town_list& unknown_2, t_town_list& unknown_3,
	                                                               std::list<t_counted_ptr<t_army> >& armies);
	void        process_arriving_caravans_list_waiting_caravans(t_town_list& towns, t_town_list& other_towns, int& unknown_1,
	                                                            t_town_list& unknown_2, int& unknown_3) const;
	void        process_arriving_caravans_move_to_garrisons();
	void        quit();
	void        resources_bar_clicked(t_button* button);
	void        restart_game();
	bool        save_game();
	void        save_handler();
	void        scenario_info();
	void        select_creature(t_creature_array_window* window, int index);
	void        set_army_mode(bool army_mode);
	void        set_resolution(int resolution);
	void        show_army_dialog(t_army* army);
	void        show_town_dialog(t_town* town);
	void        spellbook_click(t_button* button);
	void        start_human_turn();
	void        system_menu(t_button* button);
	void        thieves_guild();
	void        unlimited_move();
	void        view_caravan();
	void        view_world();
	bool        cast_visions(t_creature_array& army, int caster, t_spellbook_window_data const& data);

private:
	t_counted_ptr<t_adventure_map>        m_map;
	char                                  m_unknown_e8[0xc];
	t_counted_ptr<t_adventure_map_window> m_map_window;
	char                                  m_unknown_f8[0x90];
	t_counted_ptr<t_adventure_map>        m_replay_map;
	char                                  m_unknown_18c[0xf0];
	t_shared_ptr<t_adventure_path_finder> m_path_finder;
	char                                  m_unknown_288[0x4c];
	t_counted_ptr<t_army>                 m_selected_army;
};

#endif
