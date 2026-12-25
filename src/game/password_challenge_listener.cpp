#include "precompiled.h"

#include "password_challenge_listener.h"

#include "external_string.h"
#include "network_manager.h"
#include "network_message.h"
#include "simple_dialog.h"
#include "streambuf_operators.h"
#include "va.h"

inline bool t_password_challenge_listener::is_finished()
{
	if (m_is_cancelled)
		return true;

	t_entry_map::iterator entry;

	for (entry = m_entries.begin(); entry != m_entries.end(); entry++)
	{
		if (!entry->second.has_answered)
			return false;
	}
	return true;
}

VA(0x007d89a0, 0x120)
t_password_challenge_listener::t_password_challenge_listener()
{
	m_is_cancelled = false;
	get_network_manager()->add_message_processor(this);
}

VA(0x007d8bc0, 0x160)
t_password_challenge_listener::~t_password_challenge_listener()
{
	get_network_manager()->remove_message_processor(this);
}

VA(0x007d8d20, 0x11c)
void t_password_challenge_listener::add_player(t_player_color color, unsigned long network_id, std::string const& password)
{
	t_entry entry;

	entry.network_id = network_id;
	entry.has_answered = false;
	entry.password = password;
	m_entries.insert(t_entry_map::value_type(color, entry));
}

VA(0x007d8e80, 0x15d)
bool t_password_challenge_listener::wait_for_passwords()
{
	if (!is_finished())
	{
		m_dialog = new t_basic_dialog(0);
		m_dialog->set_text(k_waiting_for_remote_player);
		m_dialog->add_cancel_button();
		m_dialog->open();
		m_dialog->run_modal();
	}
	if (m_is_cancelled)
		return false;

	// Evidence: no call of is_finished here. The Mac version (0x63be80) does not test
	// m_is_cancelled a second time, as a copy of is_finished would. The debug build
	// does not have this class.
	t_entry_map::iterator entry;

	for (entry = m_entries.begin(); entry != m_entries.end(); entry++)
	{
		if (!entry->second.has_answered)
			return false;
	}
	return true;
}

// A wrong password is sent back, and the computer it came from asks for it again. If a player
// cancels or leaves the game, the host stops waiting; those messages go on to the other listeners.
VA(0x007d8fe0, 0x494)
bool t_password_challenge_listener::process_message(t_counted_ptr<t_network_message> message)
{
	try
	{
		std::string           password;
		t_player_color        color;
		unsigned long         player_id;
		t_entry_map::iterator entry;

		switch (message->get_type())
		{
		case k_message_player_left:
			player_id = get<unsigned long>(*message);

			for (entry = m_entries.begin(); entry != m_entries.end(); entry++)
			{
				if (entry->second.network_id == player_id)
				{
					m_is_cancelled = true;
					if (m_dialog != 0 && m_dialog->is_open())
						m_dialog->close();
					break;
				}
			}
			break;
		case k_message_password_entered:
			color = t_player_color(get<unsigned char>(*message));
			if (!read_string16(*message, password))
				throw t_streambuf_read_failure();
			entry = m_entries.find(color);
			if (entry == m_entries.end())
				return true;
			if (entry->second.password == password)
			{
				entry->second.has_answered = true;
				if (is_finished() && m_dialog != 0 && m_dialog->is_open())
					m_dialog->close();
			}
			else
			{
				t_counted_ptr<t_network_message> answer = new t_network_message(k_message_wrong_password);

				put<unsigned char>(*answer, color);
				get_network_manager()->send(entry->second.network_id, answer);
			}
			return true;
		case k_message_password_canceled:
			m_is_cancelled = true;
			if (m_dialog != 0 && m_dialog->is_open())
				m_dialog->close();
		}
	}
	catch (...)
	{
		m_is_cancelled = true;
		if (m_dialog != 0 && m_dialog->is_open())
			m_dialog->close();
		ok_dialog(k_text_communications_failure);
	}
	return false;
}
