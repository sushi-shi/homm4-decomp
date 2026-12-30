#include "precompiled.h"

#include "network_manager.h"

#include <algorithm>

#include "constructor_failure.h"
#include "flag_guard.h"
#include "format_string.h"
#include "game_time.h"
#include "main_window.h"
#include "network_message_processor.h"
#include "network_peer.h"
#include "owned_ptr.h"
#include "streambuf_operators.h"
#include "zlib.h"

t_network_message_processor_registration::t_network_message_processor_registration(t_network_message_processor* processor)
	: m_processor(processor)
{
	get_network_manager()->add_message_processor(processor);
}

t_network_message_processor_registration::~t_network_message_processor_registration()
{
	get_network_manager()->remove_message_processor(m_processor);
}

static i32 const k_max_payload = 0x1400; // in bytes: the greatest piece of a message that is sent at once

t_network_manager::t_network_manager()
	: t_idle_processor(0, k_minimum_idle_delay), m_accepts_players(false), m_async_operation(k_no_async_operation), m_handler(NULL),
	  m_is_connected(false), m_host_search_finished(true), m_host_search_operation(k_no_async_operation),
	  m_local_player_id(k_no_network_player), m_max_payload(k_max_payload), m_messages_suspended(false)
{
}

t_network_manager::~t_network_manager()
{
	disconnect();
}

void t_network_manager::set_accepting_players(bool accepting_players)
{
	m_accepts_players = accepting_players;
	if (!accepting_players && m_peer.get() != NULL)
	{
		t_owned_ptr<t_network_application_description> description(m_peer->get_application_description());

		if (description.get() == NULL)
			return;

		t_network_application_data* data = description->get_application_data();

		if (data != NULL)
		{
			data->is_started = true;
			m_peer->set_application_description(*description);
		}
	}
}

bool t_network_manager::is_active() const
{
	return m_peer.get() != NULL;
}

bool t_network_manager::create_peer(t_notification_handler* handler)
{
	if (m_peer.get() != NULL)
		m_peer.reset();
	if (handler == NULL)
		m_handler = this;
	else
		m_handler = handler;

	t_network_peer* peer;

	try
	{
		peer = new t_network_peer;
	}
	catch (t_constructor_failure<t_network_peer> const&)
	{
		return false;
	}
	m_peer.reset(peer);
	return true;
}

bool t_network_manager::start_host(std::string const& player_name, t_network_application_description const& description,
                                   t_network_address const& address)
{
	create_peer(NULL);
	m_peer->set_player_name(player_name);
	return m_peer->host(description, address);
}

bool t_network_manager::start_join(std::string const& player_name, t_network_application_description const& description,
                                   t_network_address const& address)
{
	create_peer(NULL);
	m_peer->set_player_name(player_name);
	return m_peer->connect(description, address, &m_async_operation);
}

bool t_network_manager::send(u32 player_id, t_counted_ptr<t_network_message> message, bool in_one_piece,
                             bool returns_at_once)
{
	if (m_peer.get() == NULL)
		return false;
	return m_peer->send(player_id, message, in_one_piece, returns_at_once);
}

void t_network_manager::connected(i32 result)
{
	t_network_message* message = new t_network_message(k_message_connected);

	put(*message, result);
	add_message(message);
}

void t_network_manager::disconnected(i32 result)
{
	t_network_message* message = new t_network_message(k_message_disconnected);

	put(*message, result);
	add_message(message);
}

void t_network_manager::create_player(u32 player_id)
{
	t_network_player_info info = m_peer->add_player(player_id);

	if (info.is_local)
		m_local_player_id = player_id;

	t_network_message* message = new t_network_message(k_message_player_joined);

	put(*message, player_id);
	add_message(message);
}

void t_network_manager::destroy_player(u32 player_id, u32 reason)
{
	if (m_peer.get() == NULL)
		return;
	m_peer->remove_player(player_id);

	t_network_message* message = new t_network_message(k_message_player_left);

	put(*message, player_id);
	put(*message, reason);
	add_message(message);
}

void t_network_manager::receive(u32 player_id, u8* data, u32 size, u32 handle)
{
	bool is_piece = *data++ != 0;

	if (!is_piece)
	{
		u32 message_size = *reinterpret_cast<u32 const*>(data);

		data += sizeof(message_size);

		t_owned_array<char> buffer(new char[message_size]);

		// The four bytes of the size are counted too. That does no harm: the
		// compressed data knows its end.
		uLongf expanded_size = message_size;

		uncompress(reinterpret_cast<u8*>(buffer.get()), &expanded_size, data, size - 1);
		message_size = expanded_size;
		if (g_network_log_enabled)
		{
			g_network_receive_log << format_string("Receiving unfragmented msg *%d* : (%d) - %d\n", get_time(), player_id, size - 1);
			g_network_receive_log.flush();
		}

		t_network_message* message = new t_network_message(buffer.get(), message_size);

		message->set_sender_id(player_id);
		add_message(message);
	}
	else
	{
		std::pair<t_partial_message_map::iterator, bool> position =
			m_partial_messages.try_emplace(player_id);

		t_partial_message& partial_message = (*position.first).second;

		if (position.second == true)
		{
			partial_message.bytes_left = *reinterpret_cast<u32 const*>(data);
			data += sizeof(u32);
			partial_message.size = *reinterpret_cast<u32 const*>(data);
			data += sizeof(u32);
			partial_message.buffer = std::unique_ptr<t_memory_buffer>(new t_memory_buffer);
			if (g_network_log_enabled)
			{
				g_network_receive_log << format_string("Started building msg *%d* : (%d) %d\n", get_time() / 100, player_id,
                                           partial_message.bytes_left);
				g_network_receive_log.flush();
			}
		}

		i32 count = partial_message.bytes_left;

		if (count > m_max_payload)
			count = m_max_payload;
		partial_message.buffer->sputn(reinterpret_cast<char const*>(data), count);
		if (g_network_log_enabled)
		{
			g_network_receive_log << format_string("Received bytes *%d*: (%d) - %d %d\n", get_time() / 100, player_id, count,
                                          partial_message.bytes_left);
			g_network_receive_log.flush();
		}
		partial_message.bytes_left -= count;
		if (partial_message.bytes_left == 0)
		{
			if (g_network_log_enabled)
			{
				g_network_receive_log << format_string("Received complete *%d*: (%d)\n", get_time() / 100, player_id);
				g_network_receive_log.flush();
			}
			partial_message.buffer->compact();
			partial_message.buffer->reset_for_read();

			i32                 compressed_size = partial_message.buffer->size();
			t_owned_array<char> buffer(new char[partial_message.size]);

			uLongf expanded_size = partial_message.size;

			uncompress(reinterpret_cast<u8*>(buffer.get()), &expanded_size,
              reinterpret_cast<u8*>(partial_message.buffer->get_buffer()), compressed_size);
			partial_message.size = expanded_size;

			t_network_message* message = new t_network_message(buffer.get(), partial_message.size);

			message->set_sender_id(player_id);
			add_message(message);
			m_partial_messages.erase(player_id);
		}
	}
}

void t_network_manager::add_message(t_counted_ptr<t_network_message> message)
{
	message->compact();
	message->reset_for_read();

	t_data_locker locker(m_lock);

	m_pending_messages.push_back(message);
}

void t_network_manager::on_idle()
{
	static bool                      s_is_running;
	t_counted_ptr<t_network_manager> this_manager = this;
	t_counted_ptr<t_network_message> message;

	if (s_is_running || m_messages_suspended)
		return;

	t_flag_guard guard(s_is_running);

	{
		t_data_locker locker(m_lock);

		if (m_pending_messages.empty())
			return;
		message = m_pending_messages.front();
		m_pending_messages.pop_front();
	}

	t_processor_list           processors = m_processors;
	t_processor_list::iterator position = processors.begin();
	t_processor_list::iterator end = processors.end();

	while (position != end)
	{
		t_network_message_processor* processor = *position;

		if (processor->process_message(message) || m_messages_suspended)
			break;
		position++;
		// The processor can have removed others.
		while (position != end && std::find(m_processors.begin(), m_processors.end(), *position) == m_processors.end())
			position++;
		message->reset_for_read();
	}
	guard.release();
	if (position != end && std::find(m_processors.begin(), m_processors.end(), *position) != m_processors.end())
		(*position)->message_processed();
}

void t_network_manager::add_message_processor(t_network_message_processor* processor)
{
	m_processors.push_front(processor);
}

void t_network_manager::remove_message_processor(t_network_message_processor* processor)
{
	t_processor_list::iterator position;

	for (position = m_processors.begin(); position != m_processors.end(); position++)
	{
		if (*position == processor)
		{
			m_processors.erase(position);
			break;
		}
	}
}

void t_network_manager::disconnect()
{
	m_local_player_id = k_no_network_player;
	m_accepts_players = false;
	if (m_handler != this)
		m_handler = NULL;
	m_peer.reset();
}

void t_network_manager::terminate()
{
	if (m_peer.get() != NULL && m_peer->cancel_async_operation(m_async_operation))
		m_async_operation = k_no_async_operation;
	clear_pending_messages();
	m_processors.clear();
	disconnect();
}

bool t_network_manager::get_player_name(u32 player_id, std::string& result) const
{
	t_network_player_info info;

	if (!m_peer->get_player_info(player_id, info))
		return false;
	result = info.name;
	return true;
}

bool t_network_manager::enumerate_hosts(t_network_address const& address)
{
	create_peer(NULL);

	bool result = m_peer->enumerate_hosts(address, &m_async_operation);

	m_host_search_operation = m_async_operation;
	m_host_search_finished = !result;
	return result;
}

t_network_peer* t_network_manager::get_peer() const
{
	return m_peer.get();
}

u32 t_network_manager::get_host_player_id() const
{
	if (m_peer.get() != NULL)
		return m_peer->get_host_player_id();
	return k_no_network_player;
}

// The original asks Windows for the address of this computer, if there is a connection.
bool t_network_manager::get_local_ip_address(std::string& result) const
{
		return false;
}

void t_network_manager::kick_player(u32 player_id)
{
	if (m_peer.get() != NULL)
		m_peer->destroy_peer(player_id);
}

void t_network_manager::suspend_messages(bool suspended)
{
	m_messages_suspended = suspended;
}

void t_network_message_processor::message_processed()
{
}
