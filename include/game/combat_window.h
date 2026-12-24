// The window in which a combat takes place.
//
// Evidence: partial. The type information of the executable has more bases, and only what t_dialog_combat_options and t_saved_combat use
// is declared.
#ifndef COMBAT_WINDOW_H
#define COMBAT_WINDOW_H

#include "battlefield.h"
#include "combat_context.h"
#include "combat_result.h"
#include "counted_ptr.h"
#include "town_image_level.h"
#include "town_type.h"
#include "window.h"

class t_army;
class t_battlefield_terrain_map;
class t_battlefield_window;
class t_combat_action_message;
class t_combat_action_message_displayer;
class t_combat_target;
class t_combat_termination_listener;
class t_saved_combat;
struct t_combat_escape_data;

class t_combat_window : public t_window
{
public:
	t_combat_window(t_saved_combat& saved_combat, t_window* parent);
	t_combat_window(t_combat_context* context, t_window* parent, t_combat_escape_data const* escape_data, int seed);
	t_combat_window(t_combat_context* context, t_window* parent, int const* dampener_bonuses, t_combat_escape_data const* escape_data,
	                t_town_image_level castle_level, t_town_type town_type, bool is_town, bool is_garrison,
	                t_town_type attacker_boat_type, t_town_type defender_boat_type, int seed);

	void add_termination_listener(t_combat_termination_listener* listener);
	bool declined_retreat() const // the name is a guess, like the next one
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
	bool is_network_game() const
	{
		return m_is_network_game;
	}
	// Whether the side is played on this computer. The name is a guess.
	bool is_local(bool defender) const
	{
		return defender ? m_is_defender || !m_is_network_game : !m_is_defender;
	}
	// Whether the side is played on another computer. The name is a guess.
	bool is_remote(bool defender) const
	{
		if (defender)
			return !m_is_defender && m_is_network_game;
		return m_is_defender;
	}
	void load_game();
	void net_cancel_spell(); // tells the other player that a spell has no effect; the name is a guess
	bool net_request_surrender(); // true if the other player accepts
	void net_send_retreat();
	void new_game();
	void process_retreat_messages();
	void remove_termination_listener(t_combat_termination_listener* listener);
	bool save_game(); // false if the player has canceled it
	void show_communications_failure();
	void start();

	void net_send_action_started(unsigned int action_id);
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
	void set_new_army_ptr(t_counted_ptr<t_army>& army);
	void set_cursor_mode(t_combat_cursor_mode mode);
	void show_cancel_spell_button(bool is_shown);

private:
	unsigned char                   m_unknown_c4[0x104 - 0xc4];
	t_counted_ptr<t_battlefield>    m_battlefield;
	t_battlefield_window*           m_battlefield_window;
	unsigned char                   m_unknown_10c[0x140 - 0x10c];
	t_counted_ptr<t_combat_context> m_context;
	unsigned char                   m_unknown_144[0x14c - 0x144];
	bool                            m_declined_retreat;
	unsigned char                   m_unknown_14d[0x158 - 0x14d];
	bool                            m_is_network_game;
	bool                            m_is_defender; // the player of this computer, in a network game
	t_counted_ptr<t_army>           m_new_army;
	unsigned char                   m_unknown_160[0x174 - 0x160];
	unsigned long                   m_remote_opponent_player_id;
	t_combat_result                 m_result;
	unsigned char                   m_unknown_17c[0x194 - 0x17c];
	t_counted_ptr<t_battlefield_terrain_map> m_terrain_map;
	unsigned char                   m_unknown_198[0x19c - 0x198];
};

#endif
