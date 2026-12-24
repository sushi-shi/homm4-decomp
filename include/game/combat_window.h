// The window in which a combat takes place.
//
// Evidence: partial. The type information of the executable has more bases, and only the member and the functions that
// t_dialog_combat_options uses are declared.
#ifndef COMBAT_WINDOW_H
#define COMBAT_WINDOW_H

#include "combat_context.h"
#include "counted_ptr.h"
#include "window.h"

class t_combat_window : public t_window
{
public:
	t_counted_ptr<t_combat_context> get_context() const
	{
		return m_context;
	}
	unsigned long get_remote_opponent_player_id() const
	{
		return m_remote_opponent_player_id;
	}
	bool is_network_game() const
	{
		return m_is_network_game;
	}
	void load_game();
	void new_game();
	bool save_game(); // false if the player has canceled it

private:
	unsigned char                   m_unknown_c4[0x7c];
	t_counted_ptr<t_combat_context> m_context;
	unsigned char                   m_unknown_144[0x158 - 0x144];
	bool                            m_is_network_game;
	unsigned char                   m_unknown_159[0x174 - 0x159];
	unsigned long                   m_remote_opponent_player_id;
};

#endif
