// The window in which a combat takes place.
//
// Evidence: partial. The type information of the executable has more bases, and only what t_dialog_combat_options and t_saved_combat use
// is declared.
#ifndef COMBAT_WINDOW_H
#define COMBAT_WINDOW_H

#include "army.h"
#include "battlefield.h"
#include "battlefield_terrain_map.h"
#include "combat_context.h"
#include "combat_result.h"
#include "counted_ptr.h"
#include "window.h"

class t_combat_termination_listener;
class t_saved_combat;

class t_combat_window : public t_window
{
public:
	t_combat_window(t_saved_combat& saved_combat, t_window* parent);

	void add_termination_listener(t_combat_termination_listener* listener);
	bool declined_retreat() const // the name is a guess, like the next one
	{
		return m_declined_retreat;
	}
	void clear_declined_retreat()
	{
		m_declined_retreat = false;
	}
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
	t_battlefield_terrain_map* get_terrain_map();
	bool is_network_game() const
	{
		return m_is_network_game;
	}
	// Whether the side is played on another computer. The name is a guess.
	bool is_remote(bool defender) const
	{
		if (defender)
			return !m_remote_is_attacker && m_is_network_game;
		return m_remote_is_attacker;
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

private:
	unsigned char                   m_unknown_c4[0x104 - 0xc4];
	t_counted_ptr<t_battlefield>    m_battlefield;
	unsigned char                   m_unknown_108[0x140 - 0x108];
	t_counted_ptr<t_combat_context> m_context;
	unsigned char                   m_unknown_144[0x14c - 0x144];
	bool                            m_declined_retreat;
	unsigned char                   m_unknown_14d[0x158 - 0x14d];
	bool                            m_is_network_game;
	bool                            m_remote_is_attacker; // of a network game
	t_counted_ptr<t_army>           m_new_army;
	unsigned char                   m_unknown_160[0x174 - 0x160];
	unsigned long                   m_remote_opponent_player_id;
	t_combat_result                 m_result;
	unsigned char                   m_unknown_17c[0x194 - 0x17c];
	t_counted_ptr<t_battlefield_terrain_map> m_terrain_map;
	unsigned char                   m_unknown_198[0x19c - 0x198];
};

#endif
