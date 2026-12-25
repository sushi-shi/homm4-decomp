#include "precompiled.h"

#include "password_entry_listener.h"

#include "basic_dialog.h"
#include "external_string.h"
#include "network_manager.h"
#include "network_message.h"
#include "player.h"
#include "streambuf_operators.h"
#include "va.h"

inline bool t_password_entry_listener::is_finished()
{
	if (m_is_cancelled)
		return true;

	t_entry_map::iterator entry;

	for (entry = m_entries.begin(); entry != m_entries.end(); entry++)
	{
		if (!entry->second.is_done)
			return false;
	}
	return true;
}

VA(0x007da1a0, 0x120)
t_password_entry_listener::t_password_entry_listener()
{
	m_is_cancelled = false;
	get_network_manager()->add_message_processor(this);
}

VA(0x007da3b0, 0x160)
t_password_entry_listener::~t_password_entry_listener()
{
	get_network_manager()->remove_message_processor(this);
}

VA(0x007da510, 0xd6)
void t_password_entry_listener::add_player(t_player* player, t_player_color color)
{
	t_entry entry;

	entry.player = player;
	entry.is_done = false;
	m_entries.insert(t_entry_map::value_type(color, entry));
}

VA(0x007da5f0, 0xf3)
void t_password_entry_listener::remove_player(t_player_color color)
{
	m_entries.erase(color);
}

VA(0x007da6f0, 0x15d)
bool t_password_entry_listener::wait_for_passwords()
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

	// Evidence: no call of is_finished here. The Mac version (0x63aa80) does not test
	// m_is_cancelled a second time, as a copy of is_finished would. The debug build
	// does not have this class.
	t_entry_map::iterator entry;

	for (entry = m_entries.begin(); entry != m_entries.end(); entry++)
	{
		if (!entry->second.is_done)
			return false;
	}
	return true;
}

// A player who leaves the game does not have to choose any more. To choose no
// password is an answer too.
VA(0x007da850, 0x31e)
bool t_password_entry_listener::process_message(t_counted_ptr<t_network_message> message)
{
	try
	{
		std::string           password;
		t_player_color        color;
		t_entry_map::iterator entry;

		switch (message->get_type())
		{
		case k_message_player_left:
		{
			unsigned long player_id = get<unsigned long>(*message);

			for (entry = m_entries.begin(); entry != m_entries.end(); entry++)
			{
				if (entry->second.player->get_network_id() == player_id)
				{
					m_entries.erase(entry);
					if (is_finished() && m_dialog != 0 && m_dialog->is_open())
						m_dialog->close();
					break;
				}
			}
			break;
		}
		case k_message_password_chosen:
			color = t_player_color(get<unsigned char>(*message));
			entry = m_entries.find(color);
			if (entry == m_entries.end())
				return false;
			if (get<bool>(*message))
			{
				if (!read_string16(*message, password))
					throw t_streambuf_read_failure();
				entry->second.player->set_password(password);
			}
			else
				entry->second.player->clear_password();
			entry->second.is_done = true;
			if (is_finished() && m_dialog != 0 && m_dialog->is_open())
				m_dialog->close();
			return true;
		}
	}
	catch (...)
	{
		m_is_cancelled = true;
		if (m_dialog != 0 && m_dialog->is_open())
			m_dialog->close();
	}
	return false;
}
