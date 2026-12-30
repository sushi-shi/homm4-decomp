#include "precompiled.h"

#include <winsock2.h>

#include "network_manager.h"

#include <algorithm>
#include <dplay8.h>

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

VA(0x007a7580, 0xc9)
t_network_message_processor_registration::t_network_message_processor_registration(t_network_message_processor* processor)
	: m_processor(processor)
{
	get_network_manager()->add_message_processor(processor);
}

VA(0x007a7650, 0x82)
t_network_message_processor_registration::~t_network_message_processor_registration()
{
	get_network_manager()->remove_message_processor(m_processor);
}

static int const k_max_payload = 0x1400; // in bytes: the greatest piece of a message that is sent at once

VA(0x007a76e0, 0x121)
t_network_manager::t_network_manager()
	: t_idle_processor(0, k_minimum_idle_delay), m_accepts_players(false), m_async_operation(k_no_async_operation), m_handler(NULL),
	  m_is_connected(false), m_host_search_finished(true), m_host_search_operation(k_no_async_operation),
	  m_local_player_id(k_no_network_player), m_max_payload(k_max_payload), m_messages_suspended(false)
{
}

VA(0x007a7940, 0x19a)
t_network_manager::~t_network_manager()
{
	disconnect();
}

VA(0x007a7ae0, 0xbf)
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

VA(0x007a7ba0, 0xb)
bool t_network_manager::is_active() const
{
	return m_peer.get() != NULL;
}

VA(0x007a7bb0, 0xcc)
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
		peer = new t_network_peer(&DirectPlayMessageHandler, this);
	}
	catch (t_constructor_failure<t_network_peer> const&)
	{
		return false;
	}
	m_peer.reset(peer);
	return true;
}

VA(0x007a7c80, 0x2d)
bool t_network_manager::start_host(std::string const& player_name, t_network_application_description const& description,
                                   t_network_address const& address)
{
	create_peer(NULL);
	m_peer->set_player_name(player_name);
	return m_peer->host(description, address);
}

VA(0x007a7cb0, 0x31)
bool t_network_manager::start_join(std::string const& player_name, t_network_application_description const& description,
                                   t_network_address const& address)
{
	create_peer(NULL);
	m_peer->set_player_name(player_name);
	return m_peer->connect(description, address, &m_async_operation);
}

VA(0x007a7cf0, 0xd7)
bool t_network_manager::send(unsigned long player_id, t_counted_ptr<t_network_message> message, bool in_one_piece,
                             bool returns_at_once)
{
	if (m_peer.get() == NULL)
		return false;
	return m_peer->send(player_id, message, in_one_piece, returns_at_once);
}

VA(0x007a7dd0, 0x22)
long __stdcall t_network_manager::DirectPlayMessageHandler(void* context, unsigned long message_id, void* message)
{
	if (context != NULL)
		return static_cast<t_network_manager*>(context)->handle_message(message_id, message);
	return E_POINTER;
}

VA(0x007a7e00, 0x24c)
long t_network_manager::handle_message(unsigned long message_id, void* message)
{
	switch (message_id)
	{
	case DPN_MSGID_HOST_MIGRATE:
		m_peer->set_host_player_id(static_cast<DPNMSG_HOST_MIGRATE*>(message)->dpnidNewHost);
		break;

	case DPN_MSGID_CONNECT_COMPLETE:
		m_is_connected = true;
		m_handler->connected(static_cast<DPNMSG_CONNECT_COMPLETE*>(message)->hResultCode);
		break;

	case DPN_MSGID_INDICATE_CONNECT:
		return m_accepts_players ? DPN_OK : DPNERR_HOSTREJECTEDCONNECTION;

	case DPN_MSGID_TERMINATE_SESSION:
		m_is_connected = false;
		m_handler->disconnected(static_cast<DPNMSG_TERMINATE_SESSION*>(message)->hResultCode);
		break;

	case DPN_MSGID_CREATE_PLAYER:
		m_handler->create_player(static_cast<DPNMSG_CREATE_PLAYER*>(message)->dpnidPlayer);
		break;

	case DPN_MSGID_DESTROY_PLAYER:
	{
		DPNMSG_DESTROY_PLAYER* details = static_cast<DPNMSG_DESTROY_PLAYER*>(message);

		m_handler->destroy_player(details->dpnidPlayer, details->dwReason);
		break;
	}

	case DPN_MSGID_RECEIVE:
	{
		DPNMSG_RECEIVE* details = static_cast<DPNMSG_RECEIVE*>(message);

		m_handler->receive(details->dpnidSender, details->pReceiveData, details->dwReceiveDataSize, details->hBufferHandle);
		break;
	}

	case DPN_MSGID_ENUM_HOSTS_RESPONSE:
		m_peer->add_host(static_cast<DPNMSG_ENUM_HOSTS_RESPONSE*>(message));
		add_message(new t_network_message(k_message_host_found));
		break;

	case DPN_MSGID_ASYNC_OP_COMPLETE:
		if (static_cast<DPNMSG_ASYNC_OP_COMPLETE*>(message)->hAsyncOp == m_host_search_operation)
		{
			// Dead in retail (never read): neither the member nor the message.
			m_host_search_finished = true;
			m_host_search_operation = k_no_async_operation;
			add_message(new t_network_message(k_message_host_search_finished));
		}
		break;

	case DPN_MSGID_ENUM_HOSTS_QUERY:
		return DPN_OK;
	}
	return DPN_OK;
}

VA(0x007a8050, 0xb3)
void t_network_manager::connected(long result)
{
	t_network_message* message = new t_network_message(k_message_connected);

	put(*message, result);
	add_message(message);
}

VA(0x007a8110, 0xb3)
void t_network_manager::disconnected(long result)
{
	t_network_message* message = new t_network_message(k_message_disconnected);

	put(*message, result);
	add_message(message);
}

VA(0x007a81d0, 0x10c)
void t_network_manager::create_player(unsigned long player_id)
{
	t_network_player_info info = m_peer->add_player(player_id);

	if (info.is_local)
		m_local_player_id = player_id;

	t_network_message* message = new t_network_message(k_message_player_joined);

	put(*message, player_id);
	add_message(message);
}

VA(0x007a82e0, 0x104)
void t_network_manager::destroy_player(unsigned long player_id, unsigned long reason)
{
	if (m_peer.get() == NULL)
		return;
	m_peer->remove_player(player_id);

	t_network_message* message = new t_network_message(k_message_player_left);

	put(*message, player_id);
	put(*message, reason);
	add_message(message);
}

VA(0x007a83f0, 0x5e2)
void t_network_manager::receive(unsigned long player_id, unsigned char* data, unsigned long size, unsigned long handle)
{
	bool is_piece = *data++ != 0;

	if (!is_piece)
	{
		unsigned long message_size = *reinterpret_cast<unsigned long const*>(data);

		data += sizeof(message_size);

		t_owned_array<char> buffer(new char[message_size]);

		// The four bytes of the size are counted too. That does no harm: the
		// compressed data knows its end.
		uncompress(reinterpret_cast<unsigned char*>(buffer.get()), &message_size, data, size - 1);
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
			m_partial_messages.insert(t_partial_message_map::value_type(player_id, t_partial_message()));

		t_partial_message& partial_message = (*position.first).second;

		if (position.second == true)
		{
			partial_message.bytes_left = *reinterpret_cast<unsigned long const*>(data);
			data += sizeof(unsigned long);
			partial_message.size = *reinterpret_cast<unsigned long const*>(data);
			data += sizeof(unsigned long);
			partial_message.buffer = std::auto_ptr<t_memory_buffer>(new t_memory_buffer);
			if (g_network_log_enabled)
			{
				g_network_receive_log << format_string("Started building msg *%d* : (%d) %d\n", get_time() / 100, player_id,
				                                       partial_message.bytes_left);
				g_network_receive_log.flush();
			}
		}

		int count = partial_message.bytes_left;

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

			int                 compressed_size = partial_message.buffer->size();
			t_owned_array<char> buffer(new char[partial_message.size]);

			uncompress(reinterpret_cast<unsigned char*>(buffer.get()), &partial_message.size,
			           reinterpret_cast<unsigned char*>(partial_message.buffer->get_buffer()), compressed_size);

			t_network_message* message = new t_network_message(buffer.get(), partial_message.size);

			message->set_sender_id(player_id);
			add_message(message);
			m_partial_messages.erase(player_id);
		}
	}
}

VA(0x007a8a20, 0xdc)
void t_network_manager::add_message(t_counted_ptr<t_network_message> message)
{
	message->compact();
	message->reset_for_read();

	t_data_locker locker(m_lock);

	m_pending_messages.push_back(message);
}

VA(0x007a8b10, 0x2a0)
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

VA(0x007a8db0, 0x57)
void t_network_manager::add_message_processor(t_network_message_processor* processor)
{
	m_processors.push_front(processor);
}

VA(0x007a8e10, 0x4b)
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

VA(0x007a8e60, 0x8d)
void t_network_manager::terminate()
{
	if (m_peer.get() != NULL && m_peer->cancel_async_operation(m_async_operation))
		m_async_operation = k_no_async_operation;
	clear_pending_messages();
	m_processors.clear();
	disconnect();
}

VA(0x007a8ef0, 0x1ac)
bool t_network_manager::get_player_name(unsigned long player_id, std::string& result) const
{
	t_network_player_info info;

	if (!m_peer->get_player_info(player_id, info))
		return false;
	result = info.name;
	return true;
}

VA(0x007a90a0, 0x2e)
bool t_network_manager::enumerate_hosts(t_network_address const& address)
{
	create_peer(NULL);

	bool result = m_peer->enumerate_hosts(address, &m_async_operation);

	m_host_search_operation = m_async_operation;
	m_host_search_finished = !result;
	return result;
}

VA(0x007a90d0, 0x4)
t_network_peer* t_network_manager::get_peer() const
{
	return m_peer.get();
}

VA(0x007a90e0, 0xf)
unsigned long t_network_manager::get_host_player_id() const
{
	if (m_peer.get() != NULL)
		return m_peer->get_host_player_id();
	return k_no_network_player;
}

VA(0x007a90f0, 0x18a)
bool t_network_manager::get_local_ip_address(std::string& result) const
{
	if (m_peer.get() == NULL)
		return false;

	char        name[256];
	sockaddr_in address;

	address.sin_addr.s_addr = 0;
	if (gethostname(name, sizeof(name) - 1) != SOCKET_ERROR)
	{
		hostent* host = gethostbyname(name);

		if (host != NULL)
			address.sin_addr = *reinterpret_cast<in_addr*>(host->h_addr_list[0]);
	}
	if (address.sin_addr.s_addr == 0)
	{
		// The connection only tells through which of its own addresses this
		// computer reaches others.
		SOCKET connection = socket(AF_INET, SOCK_DGRAM, 0);

		if (connection != INVALID_SOCKET)
		{
			sockaddr_in remote_address;

			remote_address.sin_family = AF_INET;
			remote_address.sin_port = htons(IPPORT_ECHO);
			remote_address.sin_addr.s_addr = inet_addr("128.127.50.1");
			if (::connect(connection, reinterpret_cast<sockaddr*>(&remote_address), sizeof(remote_address)) != SOCKET_ERROR)
			{
				int length = sizeof(address);

				getsockname(connection, reinterpret_cast<sockaddr*>(&address), &length);
			}
			closesocket(connection);
		}
	}
	result = inet_ntoa(address.sin_addr);
	return true;
}

VA(0x007a9280, 0x14)
void t_network_manager::kick_player(unsigned long player_id)
{
	if (m_peer.get() != NULL)
		m_peer->destroy_peer(player_id);
}

VA(0x007a92a0, 0xa)
void t_network_manager::suspend_messages(bool suspended)
{
	m_messages_suspended = suspended;
}

// Evidence: folded with the ordinary functions at 0x0040f600, so this one is no inline function.
// The Mac version has it at this place (0x6372c0).
void t_network_message_processor::message_processed()
{
}
