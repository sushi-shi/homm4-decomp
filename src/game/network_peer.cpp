#include "precompiled.h"

#include "network_peer.h"

#include "constructor_failure.h"
#include "platform/notice.h"

std::ofstream g_network_send_log;
std::ofstream g_network_receive_log;
bool g_network_log_enabled = false;

t_network_peer::t_network_peer()
	: m_host_player_id(0)
{
	platform::report("network", "nothing carries the messages of a network game yet");
	throw t_constructor_failure<t_network_peer>();
}

bool t_network_peer::cancel_async_operation(unsigned long operation)
{
	return false;
}

bool t_network_peer::connect(t_network_application_description const& description, t_network_address const& address,
                             unsigned long* operation) const
{
	return false;
}

bool t_network_peer::set_player_name(std::string const& name)
{
	return false;
}

bool t_network_peer::host(t_network_application_description const& description, t_network_address const& address) const
{
	return false;
}

bool t_network_peer::send(unsigned long player_id, t_counted_ptr<t_network_message> message, bool in_one_piece,
                          bool returns_at_once)
{
	return false;
}

bool t_network_peer::get_player_info(unsigned long player_id, t_network_player_info& result) const
{
	return false;
}

bool t_network_peer::set_session_description(t_network_application_description const& description) const
{
	return false;
}

bool t_network_peer::enumerate_hosts(t_network_address const& address, unsigned long* operation)
{
	m_hosts.clear();
	return false;
}

// Retail bug: the name is that of the moment of joining. Nobody hears of a changed name, so who
// takes another name in the setup keeps the old one in the list for kicking and in the chat menu.
t_network_player_info t_network_peer::add_player(unsigned long player_id)
{
	t_network_player_info info;

	if (!get_player_info(player_id, info))
		return info;
	if (info.is_host)
		m_host_player_id = player_id;
	m_lock.lock();
	m_players.insert(t_player_map::value_type(player_id, info));
	m_lock.unlock();
	return info;
}

void t_network_peer::remove_player(unsigned long player_id)
{
	m_lock.lock();

	t_player_map::iterator position = m_players.find(player_id);

	if (position != m_players.end())
		m_players.erase(position);
	m_lock.unlock();
}

void t_network_peer::lock(bool locked)
{
	if (locked)
		m_lock.lock();
	else
		m_lock.unlock();
}

t_network_peer::t_player_map const& t_network_peer::get_players() const
{
	return m_players;
}

std::auto_ptr<t_network_application_description> t_network_peer::get_session_description() const
{
	return std::auto_ptr<t_network_application_description>();
}

void t_network_peer::destroy_peer(unsigned long player_id)
{
}

void t_network_peer::set_host_player_id(unsigned long player_id)
{
	m_host_player_id = player_id;
}

unsigned long t_network_peer::get_host_player_id() const
{
	return m_host_player_id;
}

t_network_peer::t_host_list const& t_network_peer::get_hosts() const
{
	return m_hosts;
}
