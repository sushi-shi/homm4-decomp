// The players of a saved network game have passwords. The host waits here until all of them have entered theirs.
//
// Evidence: the names of the class and of its functions are those of homm4-symbols; the members are those of the
// constructor (0x007d89a0) and of add_player.
#ifndef PASSWORD_CHALLENGE_LISTENER_H
#define PASSWORD_CHALLENGE_LISTENER_H

#include <map>
#include <string>

#include "basic_dialog.h"
#include "counted_ptr.h"
#include "network_message_processor.h"
#include "player_color.h"

class t_password_challenge_listener : public t_network_message_processor
{
public:
	t_password_challenge_listener();
	~t_password_challenge_listener();

	void         add_player(t_player_color color, unsigned long network_id, std::string const& password);
	virtual bool process_message(t_counted_ptr<t_network_message> message);
	bool         wait_for_passwords(); // false if somebody gave up

private:
	struct t_entry
	{
		std::string   password;
		unsigned long network_id;
		bool          has_answered; // with the right password
	};

	typedef std::map<t_player_color, t_entry> t_entry_map;

	void cancel();
	void close_dialog();
	bool is_canceled() const
	{
		return m_is_canceled;
	}
	bool is_finished();

	bool                          m_is_canceled;
	t_entry_map                   m_entries;
	t_counted_ptr<t_basic_dialog> m_dialog;
};

#endif
