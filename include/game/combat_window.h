// The window in which a combat takes place.
//
// Evidence: the destructor 0x0062bbb0 and the constructor 0x0062b250 give the layout. Most names of
// the functions are in the debug map.
#ifndef COMBAT_WINDOW_H
#define COMBAT_WINDOW_H

#include <list>

#include "bitmap_group.h"
#include "cached_ptr.h"
#include "combat_action_message.h"
#include "combat_context.h"
#include "combat_cursor_mode.h"
#include "combat_result.h"
#include "counted_ptr.h"
#include "network_message_processor.h"
#include "town_image_level.h"
#include "town_type.h"
#include "window.h"

class t_army;
class t_battlefield;
class t_battlefield_creator;
class t_battlefield_terrain_map;
class t_battlefield_window;
class t_bitmap_layer_window;
class t_button;
class t_chat_window;
class t_combat_action_message_displayer;
class t_combat_creature;
class t_combat_creature_icon;
class t_combat_target;
class t_combat_termination_listener;
class t_network_message;
class t_saved_combat;
class t_spell_icon_window;
class t_text_window;
class t_toggle_button;
struct t_map_point_2d;
struct t_combat_escape_data;

class t_combat_window : public t_window, public t_network_message_processor
{
public:
	t_combat_window(t_combat_context* context, t_window* parent, t_combat_escape_data const* escape_data, int seed);
	t_combat_window(t_saved_combat& saved_combat, t_window* parent);
	t_combat_window(t_combat_context* context, t_window* parent, int const* dampener_bonuses, t_combat_escape_data const* escape_data,
	                t_town_image_level castle_level, t_town_type town_type, bool in_town, bool is_garrison,
	                t_town_type attacker_boat_type, t_town_type defender_boat_type, int seed);
	virtual ~t_combat_window();

	virtual bool key_down(t_key_event event);
	virtual bool menu_click(int item);
	virtual void message_processed();
	virtual void on_close();
	virtual bool process_message(t_counted_ptr<t_network_message> message);

	void add_termination_listener(t_combat_termination_listener* listener);
	// Whether the player at the other computer does not want to retreat, and has said so before
	// anybody waited for the answer.
	bool declined_retreat() const
	{
		return m_declined_retreat;
	}
	void clear_declined_retreat()
	{
		m_declined_retreat = false;
	}
	// Shows what a creature does, until the displayer ends it.
	void display_creature_action(t_combat_action_message_displayer& displayer, t_combat_action_message const& message);
	void end_displayed_creature_action(t_combat_action_message_displayer& displayer);
	void force_combat_termination(t_combat_result result);
	t_counted_ptr<t_battlefield> get_battlefield()
	{
		return m_battlefield;
	}
	t_counted_ptr<t_combat_context> get_context() const
	{
		return m_context;
	}
	unsigned long get_remote_opponent_player_id() const
	{
		return m_remote_opponent_player_id;
	}
	t_counted_ptr<t_army> get_new_army_ptr();
	t_combat_result       get_result() const
	{
		return m_result;
	}
	void set_result(t_combat_result result)
	{
		m_result = result;
	}
	t_battlefield_window* get_battlefield_window() const
	{
		return m_battlefield_window;
	}
	t_battlefield_terrain_map* get_terrain_map();
	bool                       is_network_game() const
	{
		return m_is_networked_combat;
	}
	// Whether the side is played on this computer.
	bool is_local(bool defender) const
	{
		return defender ? m_is_remote_combat || !m_is_networked_combat : !m_is_remote_combat;
	}
	// Whether the adventure map of the combat is at the computer of the attacker. Then the player
	// here is the defender.
	bool is_remote_combat() const
	{
		return m_is_remote_combat;
	}
	// Whether the side is played on another computer.
	bool is_remote(bool defender) const
	{
		if (defender)
			return !m_is_remote_combat && m_is_networked_combat;
		return m_is_remote_combat;
	}
	void load_game();
	// For a summoned creature that found no room: the other computer leaves out a number for
	// creatures too, so that both go on with the same ones.
	void net_send_skip_creature_id();
	bool net_request_surrender(); // true if the other player accepts
	void net_send_retreat();
	void new_game();
	void process_retreat_messages();
	void quit();
	void remove_termination_listener(t_combat_termination_listener* listener);
	bool save_game(); // false if the player has canceled it
	void show_communications_failure();
	void start();

	void net_send_action_started(unsigned long action_id);
	void net_send_auto_combat();
	void net_send_begin_move(t_map_point_2d const& position);
	void net_send_begin_ranged_attack(t_combat_target const& target);
	void net_send_move_to_attack(t_combat_target const& target, t_map_point_2d const& position, bool returns);

	void display_creature_ready(t_combat_creature const* creature);
	void enable_all_buttons(bool enabled);
	void enable_auto_combat(bool enabled);
	void enable_cancel_spell(bool enabled);
	void enable_cast_spell(bool enabled);
	void enable_options(bool enabled);
	void enable_wait(bool enabled);
	void process_action_messages();
	void process_start_messages();
	void set_cursor_mode(t_combat_cursor_mode mode);
	void set_new_army_ptr(t_counted_ptr<t_army>& army);
	void show_cancel_spell_button(bool is_shown);

private:
	enum
	{
		k_spell_icon_count = 4
	};

	typedef std::list<t_combat_action_message_displayer*>  t_displayer_list;
	typedef std::list<t_counted_ptr<t_network_message> >   t_message_list;
	typedef std::list<t_combat_termination_listener*>      t_termination_listener_list;

	void auto_combat_click(t_button* button);
	void cancel_spell_click(t_button* button);
	void cast_spell_click(t_button* button);
	void create_battlefield(t_battlefield_creator& creator, bool in_town, t_town_type attacker_boat_type,
	                        t_town_type defender_boat_type, long seed);
	void create_buttons(t_window* background);
	void create_displays(t_window* background);
	void defend_click(t_button* button);
	void initialize();
	void melee_click(t_button* button);
	void net_action_started(t_network_message* message);
	void net_auto_combat_off(t_network_message* message);
	void net_begin_move(t_network_message* message);
	void net_begin_ranged_attack(t_network_message* message);
	void net_cast_spell(t_network_message* message);
	void net_drop_player(t_network_message* message);
	void net_first_action_received(t_network_message* message);
	void net_move_to_attack(t_network_message* message);
	void net_retreat(t_network_message* message);
	void net_send_first_action_received();
	void net_surrender_requested(t_network_message* message);
	void options_click(t_button* button);
	void place_combatants(t_town_image_level castle_level);
	void retreat_click(t_button* button);
	void surrender_click(t_button* button);
	void update_status_icons();
	void wait_click(t_button* button);

	t_displayer_list                         m_action_displayers; // that want m_action_message to be shown
	t_combat_action_message                  m_action_message;
	t_text_window*                           m_action_text;
	t_spell_icon_window*                     m_active_spell_icons[k_spell_icon_count];
	t_toggle_button*                         m_auto_combat_button;
	t_counted_ptr<t_battlefield>             m_battlefield;
	t_battlefield_window*                    m_battlefield_window;
	t_cached_ptr<t_bitmap_group>             m_bitmaps;
	t_button*                                m_cancel_spell_button;
	t_button*                                m_cast_spell_button;
	t_counted_ptr<t_chat_window>             m_chat_window;
	t_button*                                m_cursor_mode_buttons[k_combat_cursor_mode_count];
	t_termination_listener_list              m_termination_listeners;
	t_counted_ptr<t_combat_context>          m_context;
	t_combat_creature_icon*                  m_creature_icon;
	t_button*                                m_defend_button;
	bool                                     m_declined_retreat;
	t_bitmap_layer_window*                   m_health_icon;
	t_text_window*                           m_health_text;
	bool                                     m_is_networked_combat; // against a human at another computer
	bool                                     m_is_remote_combat;
	bool                                     m_is_message_processor;
	t_counted_ptr<t_army>                    m_new_army;
	t_button*                                m_options_button;
	t_message_list                           m_pending_messages; // that wait until the battlefield is ready
	t_counted_const_ptr<t_combat_creature>   m_ready_creature;
	unsigned long                            m_remote_opponent_player_id;
	t_combat_result                          m_result;
	t_button*                                m_retreat_button;
	t_bitmap_layer_window*                   m_shots_icon;
	t_text_window*                           m_shots_text;
	t_bitmap_layer_window*                   m_spell_points_icon;
	t_text_window*                           m_spell_points_text;
	t_button*                                m_surrender_button;
	t_counted_ptr<t_battlefield_terrain_map> m_terrain_map;
	t_button*                                m_wait_button;
}; // SIZE(t_combat_window, 0x19c)

#endif
