// Waits until the players at the other computers have chosen the passwords for a new game.
#ifndef PASSWORD_ENTRY_LISTENER_H
#define PASSWORD_ENTRY_LISTENER_H

#include <map>

#include "counted_ptr.h"
#include "network_message_processor.h"
#include "player_color.h"

class t_basic_dialog;
class t_player;

class t_password_entry_listener : public t_network_message_processor
{
public:
	t_password_entry_listener();
	~t_password_entry_listener();

	void         add_player(t_player* player, t_player_color color);
	virtual bool process_message(t_counted_ptr<t_network_message> message);
	void         remove_player(t_player_color color);
	bool         wait_for_passwords(); // false if the player at this computer has cancelled

private:
	struct t_entry
	{
		t_player* player;
		bool      is_done;
	};

	typedef std::map<t_player_color, t_entry> t_entry_map;

	bool is_finished();

	bool                          m_is_cancelled;
	t_entry_map                   m_entries;
	t_counted_ptr<t_basic_dialog> m_dialog;
};

#endif
