#include "precompiled.h"

#include "password_entry_listener.h"

#include "basic_dialog.h"
#include "external_string.h"
#include "network_manager.h"
#include "network_message.h"
#include "player.h"
#include "streambuf_operators.h"
#include "va.h"

inline void t_password_entry_listener::close_dialog()
{
	if (m_dialog != 0 && m_dialog->is_open())
		m_dialog->close(true);
}

inline void t_password_entry_listener::cancel()
{
	m_is_cancelled = true;
	close_dialog();
}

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
		m_dialog->set_text(k_waiting_for_remote_player, k_justify_center);
		m_dialog->add_cancel_button();
		m_dialog->open(false);
		m_dialog->run_modal(false);
	}
	if (is_canceled())
		return false;
	return is_finished();
}

VA(0x007da850, 0x31e)
bool t_password_entry_listener::process_message(t_counted_ptr<t_network_message> message)
{
	try
	{
		std::string password;

		switch (message->get_type())
		{
		case k_message_player_left:
		{
			unsigned long         player_id = get<unsigned long>(*message);
			t_entry_map::iterator entry;

			for (entry = m_entries.begin(); entry != m_entries.end(); entry++)
			{
				if (entry->second.player->get_network_id() == player_id)
				{
					m_entries.erase(entry);
					if (is_finished())
						close_dialog();
					break;
				}
			}
			break;
		}
		case k_message_password_chosen:
		{
			t_player_color        color = t_player_color(get<unsigned char>(*message));
			t_entry_map::iterator entry;

			entry = m_entries.find(color);
			if (entry == m_entries.end())
				return false;
			if (get<bool>(*message))
			{
				*message >> password;
				entry->second.player->set_password(password);
			}
			else
				entry->second.player->clear_password();
			entry->second.is_done = true;
			if (is_finished())
				close_dialog();
			return true;
		}
		}
	}
	catch (...)
	{
		cancel();
	}
	return false;
}
