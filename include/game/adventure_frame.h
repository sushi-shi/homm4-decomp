// The window that holds the adventure map and everything around it.
//
// Evidence: the type information of the executable has the bases; the destructor (0x004a48d0) fixes
// the places of the members that own something. The debug map has the names of the functions.
#ifndef ADVENTURE_FRAME_H
#define ADVENTURE_FRAME_H

#include <bitset>
#include <list>
#include <map>
#include <string>

#include "adventure_event_playback_base.h"
// Nothing here names a sound.
//
// Evidence: in adv_abandoned_mine the destructor of t_sound_cache stands in front of the functions of
// t_window, so sound_cache.h was read in front of window.h.
#include "adventure_sounds.h"
#include "bitmap_cursor.h"
#include "bitmap_group.h"
#include "bitmap_layer_cache_window.h"
#include "cached_ptr.h"
#include "chat_window.h"
#include "counted_ptr.h"
#include "creature_detail_display.h"
#include "day_scroll_window.h"
#include "handler.h"
#include "idle_processor.h"
#include "material_display.h"
#include "memory_buffer.h"
#include "mouse_window.h"
#include "network_message_processor.h"
#include "override_input_handler.h"
#include "owned_ptr.h"
#include "player_color.h"
#include "player_scroll_window.h"
#include "shared_ptr.h"
#include "timed_callback.h"
#include "turn_duration_timer.h"
#include "window.h"

class t_mini_map_window;
class t_adventure_frame_listener;
class t_adventure_map;
class t_saved_combat;
class t_artifact;
class t_adventure_map_window;
class t_adventure_object;
class t_adventure_path_finder;
class t_animation;
class t_animated_window;
class t_army;
class t_army_list_window;
class t_bink_window;
class t_button;
class t_button_cache;
class t_creature_array;
class t_creature_array_window;
class t_creature_stack;
class t_external_string;
class t_hero;
class t_network_message;
class t_scrollbar;
class t_text_window;
class t_town;
class t_town_list;
class t_town_list_window;
struct t_adv_map_point;
struct t_spellbook_window_data;

enum t_creature_array_window_change_type;
enum t_expansion_version;
enum t_direction;

extern t_external_string const k_text_cancel_quit;
extern t_external_string const k_text_marketplace;
extern t_external_string const k_text_quit;
extern t_external_string const k_text_quit_title;
extern t_external_string const k_text_save;

enum t_game_over_result
{
	k_game_over_lost,
	k_game_over_won
};

// What the game shows when it is won or lost.
//
// Evidence: adventure_ai has the destructor of its first member in front of the pointers to armies of
// t_adventure_frame, so the class stands in front of the frame.
class t_win_lose_window : public t_window
{
public:
	t_win_lose_window(t_window* parent, t_handler handler);

	void cancel(); // by a key or by the mouse
	void end(t_window* window);
	t_screen_point const& get_bink_pos()
	{
		return m_origin;
	}
	t_bink_window& get_bink_window() const;
	void init_bink(t_game_over_result result, t_window* parent, t_screen_point point, bool with_first_movie);

private:
	t_owned_ptr<t_override_input> m_input_handler;
	t_counted_ptr<t_bink_window>  m_bink_window;
	t_screen_point                m_origin; // of the movie
	t_handler                     m_handler;
	bool                          m_ended;
}; // SIZE(t_win_lose_window, 0xdc)

class t_adventure_frame : public t_window, public t_idle_processor, public t_network_message_processor
{
public:
	t_adventure_frame(t_adventure_map* map, t_window* parent);
	virtual ~t_adventure_frame();

	void                    add_listener(t_adventure_frame_listener* listener);
	bool                    ai_cast_summon_boat(t_creature_array& army, t_hero& hero, t_adv_map_point const& point);
	bool                    attach_normal_adventure_map();
	bool                    attach_replay_adventure_map();
	bool                    can_act() const // not while the game replays the turns of the others
	{
		return m_playback == 0;
	}
	bool                    cast_adventure_spell(t_creature_array& army, int caster, t_spellbook_window_data const& data,
	                                             t_town* town);
	void                    call_listeners(void (t_adventure_frame_listener::*function)());
	void                    add_to_non_permanent_windows_list(t_counted_ptr<t_window> window);
	void                    center_view_on_selected_creature();
	void                    check_for_event_triggers();
	bool                    close_modal_dialog(); // true if there is none
	t_army*                 create_army(t_adventure_object* source, t_army* army, t_army* old_army); // puts it next to the source
	void                    destroy_army(t_counted_ptr<t_army> army);
	void                    do_end_game_dialogs();
	void                    do_end_turn(bool is_resumed); // the player has begun the turn before the game was saved
	void                    do_quit(t_button* button);
	void                    do_save_and_quit(t_button* button);
	void                    do_town_dialog(t_town* town, t_army* army);
	void                    evaluate_victory_condition();
	void                    force_end_turn();
	void                    game_over(t_game_over_result result, int team, bool notifies_others);
	std::string             get_cannot_act_text() const;
	t_counted_ptr<t_chat_processor> get_chat_processor() const;
	int                     get_displayed_day() const; // of the turn that is shown
	int                     get_displayed_player_number() const;
	t_adventure_map*        get_map() const;
	t_adventure_map_window* get_map_window() const;
	t_mini_map_window*      get_mini_map_window();
	t_adventure_path_finder* get_path_finder() const
	{
		return m_path_finder.get();
	}
	t_army*                 get_selected_army() const;
	t_creature_array*       get_selected_creatures() const; // of the army or of the town
	int                     get_selected_creature_slot() const; // below 0 without a selection
	t_creature_stack*       get_selected_creature() const;
	int                     get_team_view() const; // whose shroud is drawn
	t_counted_ptr<t_turn_duration_timer> get_turn_duration_timer() const; // 0 without a limit
	void                    hide_player_info();
	void                    hold_updates(bool held); // what changes meanwhile is shown afterwards
	virtual bool            key_down(t_key_event event);
	virtual bool            key_press(char character);
	virtual bool            key_up(t_key_event event);
	void                    keyboard_move_army(t_direction direction);
	void                    keyboard_scroll(t_direction direction); // until the key is released
	void                    main_menu();
	void                    marketplace();
	virtual bool            menu_click(int item);
	virtual void            mouse_move(t_mouse_event const& event);
	bool                    net_async_drop_player(unsigned long player_id);
	void                    net_send_begin_turn(int player_number);
	void                    net_send_delta_update(unsigned long player_id, bool starts_game);
	void                    net_send_full_update(unsigned long player_id, bool starts_game); // to all with player_id 0
	void                    net_send_hold_updates(bool held);
	void                    net_send_player_retired(int player_number);
	virtual void            message_processed();
	void                    move_selected_army(t_button* button);
	virtual void            on_close();
	virtual void            on_idle();
	virtual void            on_size_change(t_screen_rect const& rect);
	void                    play_win_lose_cinematic();
	virtual bool            process_message(t_counted_ptr<t_network_message> message);
	void                    process_queued_messages();
	void                    process_queued_messages(unsigned long player_id);
	void                    puzzle_window();
	void                    puzzle_window_click(t_button* button);
	void                    quest_log_click(t_button* button);
	void                    quest_log_window();
	void                    refresh_path();
	void                    remove_listener(t_adventure_frame_listener* listener);
	void                    replay_turn();
	void                    replay_turn_finish();
	void                    pause_playback();
	void                    resume_playback();
	void                    reset_pathfinder();
	void                    resize_view(t_screen_rect const& rect);
	void                    run_army_dialog(t_army* left_army, t_army* right_army, int selected, bool triggers_events,
	                                        t_handler handler);
	void                    select_army(t_army* army);
	void                    select_first_item(); // an army, or a town without armies
	void                    select_town(t_town* town, bool with_music);
	void                    set_day(int day);
	void                    set_in_combat(bool in_combat);
	void                    set_team_view();
	void                    set_team_view(int team);
	void                    set_view_level(int level);
	void                    show_player_info();
	void                    sleep_selected_army(bool sleeping);
	void                    start_army_moving(t_army* army);
	void                    start_network_game(t_counted_ptr<t_adventure_map> map);
	void                    start_new_game(t_counted_ptr<t_adventure_map> map);
	void                    start_saved_game();
	void                    swap_map_image(t_owned_ptr<t_memory_buffer>& image);
	void                    toggle_players_as_ai(bool enabled);
	void                    update();
	void                    update_after_event(); // later if the updates are held
	void                    update_armies();
	void                    update_army();
	bool                    update_army(t_army* army);
	void                    update_buttons();
	void                    update_funds();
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
	void        cheat_learn_skill();
	void        create_adventure_map_window();
	t_button*   create_button(char const* name, t_button_cache const& cache, t_screen_point origin);
	void        create_buttons();
	void        creature_array_changed(t_creature_array_window_change_type change);
	void        creature_double_click(t_creature_array_window* window, int index);
	void        dig();
	void        end_turn_animation_finished(t_window* window);
	void        end_turn_click(t_button* button);
	void        free_experience();
	void        game_menu(t_button* button);
	t_direction get_scroll_direction(t_screen_point const& point, int& border_distance) const;
	void        gold_bar_clicked(t_button* button);
	void        initialize();
	void        kingdom_overview();
	void        kingdom_overview_click(t_button* button);
	void        kingdom_trade();
	void        layer_view_click(t_button* button);
	void        learn_spells_cheat();
	void        load_game();
	void        materials_cheat();
	void        net_adventure_event(t_counted_ptr<t_network_message> message);
	bool        net_async_disconnected(long reason);
	void        net_connection_lost();
	void        net_drop(char const* text);
	void        net_drop_player(unsigned long player_id);
	void        net_game_over(t_counted_ptr<t_network_message> message);
	void        net_handoff_turn(unsigned long player_id, bool starts_game); // to the computer of the next player
	void        net_hold_updates(t_network_message* message);
	void        net_map_delta(t_counted_ptr<t_network_message> message);
	void        net_map_replace(t_counted_ptr<t_network_message> message);
	void        net_player_eliminated(t_counted_ptr<t_network_message> message);
	void        net_player_retired(t_network_message* message);
	void        network_playback_finished();
	void        new_campaign();
	void        new_expansion_campaign(t_expansion_version version);
	void        new_scenario();
	void        options();
	void        process_arriving_caravans();
	// Each list gets the towns, and the number after it that of the caravans.
	void        process_arriving_caravans_generate_external_armies(t_town_list& occupied_towns, int& occupied_count,
	                                                               t_town_list& full_towns, int& full_count,
	                                                               std::list<t_counted_ptr<t_army> >& armies);
	void        process_arriving_caravans_list_waiting_caravans(t_town_list& full_towns, int& full_count,
	                                                            t_town_list& ally_towns, int& ally_count,
	                                                            t_town_list& occupied_towns, int& occupied_count) const;
	void        process_arriving_caravans_move_to_garrisons();
	void        quit();
	void        resources_bar_clicked(t_button* button);
	void        restore_map_image();
	void        retire();
	void        restart_game();
	bool        save_game();
	void        save_handler();
	void        scenario_info();
	void        select_creature(t_creature_array_window* window, int index);
	void        set_army_mode(bool army_mode);
	void        set_resolution(int resolution);
	void        show_army_dialog(t_army* army);
	void        show_player_scroll_window();
	void        show_town_dialog(t_town* town);
	void        spellbook_click(t_button* button);
	void        show_local_player();
	void        start_human_turn();
	void        system_menu(t_button* button);
	void        thieves_guild();
	void        unlimited_move();
	void        view_caravan();
	void        view_world();
	bool        cast_visions(t_creature_array& army, int caster, t_spellbook_window_data const& data);

private:
	typedef std::list<t_adventure_frame_listener*>                                        t_listener_list;
	typedef std::list<t_counted_ptr<t_network_message> >                                  t_message_list;
	typedef std::map<unsigned long, t_message_list>                                       t_message_map;
	typedef std::list<t_counted_ptr<t_bitmap_layer_cache_window> >                        t_layer_window_list;

	t_counted_ptr<t_adventure_map>            m_map;            // the one that is shown
	t_counted_ptr<t_counted_object>           m_unknown_e8;     // Dead in retail (never read): nothing sets or names it
	t_counted_ptr<t_adventure_map>            m_normal_map;     // the state of the game while m_map is the one of the replay
	t_counted_ptr<t_adventure_map>            m_replay_map;     // the state before the turns that are shown again
	t_counted_ptr<t_adventure_map_window>     m_map_window;
	bool                                      m_can_scroll;     // not while the town window is open
	t_counted_ptr<t_creature_array_window>    m_army_window;    // the creatures of the selected army
	t_counted_ptr<t_army_list_window>         m_army_list;
	t_counted_ptr<t_scrollbar>                m_army_scrollbar;
	t_counted_ptr<t_chat_processor>           m_chat_processor;
	t_counted_ptr<t_chat_window>              m_chat_window;
	t_creature_detail_display                 m_creature_details;
	int                                       m_unknown_168; // Dead in retail (never used): neither the debug build nor Complete names it
	t_counted_ptr<t_day_scroll_window>        m_day_window;
	int                                       m_border_distance;
	bool                                      m_shroud_turned_on; // by this object, for a network game
	t_cached_ptr<t_animation>                 m_hourglass;
	t_counted_ptr<t_animated_window>          m_hourglass_window;
	t_counted_ptr<t_button>                   m_end_turn_button;
	t_counted_ptr<t_adventure_event_playback_base> m_playback;  // of the turns of the others
	t_timed_callback                          m_end_turn_callback;
	t_counted_ptr<t_button>                   m_gold_bar;       // with 800 points: one of the two bars is shown
	bool                                      m_army_mode;      // whether the army or the town is shown
	bool                                      m_in_combat;
	bool                                      m_is_replaying;
	t_cached_ptr<t_bitmap_group>              m_bitmaps;        // of the frame, for the resolution
	t_window_list                             m_non_permanent_windows; // made again for each resolution
	t_direction                               m_key_scroll_direction;
	std::bitset<k_max_players>                m_is_out_of_game; // eliminated, retired or gone: no second report of a lost connection
	t_listener_list                           m_listeners;
	t_counted_ptr<t_button>                   m_marketplace_button;
	t_material_display                        m_materials;
	t_material_display                        m_gold;           // with 800 points
	t_counted_ptr<t_mini_map_window>          m_mini_map;
	t_direction                               m_scroll_direction;
	t_counted_ptr<t_button>                   m_move_army_button;
	t_counted_ptr<t_mouse_window>             m_sample_cursor;
	t_counted_ptr<t_button>                   m_overview_button;
	t_shared_ptr<t_adventure_path_finder>     m_path_finder;
	t_message_map                             m_messages;       // that wait, by the number of the sender
	bool                                      m_update_needed;  // something has changed while the updates were held
	t_counted_ptr<t_player_scroll_window>     m_player_window;
	t_timed_callback                          m_message_callback;
	bool                                      m_cheat_menu_removed;
	t_counted_ptr<t_button>                   m_resources_bar;
	bool                                      m_playback_is_paused;
	t_counted_ptr<t_text_window>              m_replay_text;    // says that the game replays a turn
	t_counted_ptr<t_window>                   m_right_window;   // the parent of the controls
	t_counted_ptr<t_army>                     m_selected_army;
	t_counted_ptr<t_town>                     m_selected_town;
	t_bitmap_cursor                           m_scroll_cursor;
	int                                       m_scroll_step;    // in pixels
	t_screen_point                            m_scroll_position; // of the small scrolls for the day and the player
	bool                                      m_mouse_scrolls;
	bool                                      m_keys_scroll;
	bool                                      m_full_update_needed; // the others have to get the whole map
	t_counted_ptr<t_button>                   m_spell_button;
	t_window_list                             m_icons;          // beside the creature details
	t_owned_ptr<t_memory_buffer>              m_map_image;      // the last state of the map that the others know
	t_counted_ptr<t_button>                   m_surface_button;
	bool                                      m_updates_held;
	int                                       m_team_view;
	t_town_list_window*                       m_town_list;
	t_counted_ptr<t_scrollbar>                m_town_scrollbar;
	char                                      m_unknown_31c[8]; // Dead in retail (never used): beside the timer that took the place of the clock of the debug build
	t_counted_ptr<t_turn_duration_timer>      m_turn_duration_timer;
	t_counted_ptr<t_button>                   m_underground_button;
	t_game_over_result                        m_game_over_result;
	int                                       m_winning_team;
	t_win_lose_window*                        m_win_lose_window;
}; // SIZE(t_adventure_frame, 0x338)

// Asks for the artifact that a menu command of the cheats gives.
bool create_artifact_cheat(int command, t_artifact& artifact);
// Leaves out the menu commands for the creatures of an addition that is not installed.
void disable_newer_creature_cheats();

// Asks for a name and saves the game. The combat may be 0. False if the player cancels it.
bool write_saved_game(t_window* parent, t_adventure_map* map, t_saved_combat* combat);

#endif
