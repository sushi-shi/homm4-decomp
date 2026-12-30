#include "precompiled.h"

#include "network_application_description.h"

#include <algorithm>
#include <dplay8.h>
#include <stddef.h>
#include <string.h>

#include "get_application_guid.h"

void t_network_application_description::initialize(bool can_migrate_host)
{
	if (m_description.get() == NULL)
		m_description.reset(new char[sizeof(DPN_APPLICATION_DESC)]);
	memset(m_description.get(), 0, sizeof(DPN_APPLICATION_DESC));
	get_description()->dwSize = sizeof(DPN_APPLICATION_DESC);
	get_description()->dwFlags = can_migrate_host ? DPNSESSION_MIGRATE_HOST : 0;
	get_description()->guidApplication = get_application_guid();
}

VA(0x007a53f0, 0xa6)
t_network_application_description::t_network_application_description(bool can_migrate_host)
{
	initialize(can_migrate_host);
}

VA(0x007a54a0, 0xff)
t_network_application_description::t_network_application_description(std::string const& session_name, bool can_migrate_host)
{
	initialize(can_migrate_host);

	int length = session_name.length();

	m_session_name.reset(new unsigned short[length + 1]);
	std::copy(session_name.begin(), session_name.end(), m_session_name.get());
	m_session_name[length] = 0;
	get_description()->pwszSessionName = m_session_name.get();
}

VA(0x007a55a0, 0x7c)
t_network_application_description::t_network_application_description(unsigned long size)
{
	m_description.reset(new char[size]);
	memset(m_description.get(), 0, size);
	get_description()->dwSize = sizeof(DPN_APPLICATION_DESC);
}

VA(0x007a5620, 0xcc)
void t_network_application_description::set_application_data(std::string const& map_name, std::string const& map_description,
                                                             t_difficulty map_difficulty, bool has_password, int expansion)
{
	int name_size = map_name.length() + 1;
	int size = offsetof(t_network_application_data, text) + name_size + map_description.length() + 1;

	m_application_data.reset(new char[size]);

	t_network_application_data* data = reinterpret_cast<t_network_application_data*>(m_application_data.get());

	data->map_difficulty = map_difficulty;
	data->has_password = has_password;
	data->expansion = expansion;
	strcpy(data->text, map_name.c_str());
	strcpy(data->text + name_size, map_description.c_str());
	get_description()->pvApplicationReservedData = m_application_data.get();
	get_description()->dwApplicationReservedDataSize = size;
	data->is_started = false;
}

VA(0x007a56f0, 0x70)
void t_network_application_description::set_password(std::string const& password)
{
	int length = password.length();

	m_password.reset(new unsigned short[length + 1]);
	std::copy(password.begin(), password.end(), m_password.get());
	m_password[length] = 0;
	get_description()->pwszPassword = m_password.get();
	get_description()->dwFlags |= DPNSESSION_REQUIREPASSWORD;
}

VA(0x007a5760, 0xc)
void t_network_application_description::set_max_players(int max_players)
{
	get_description()->dwMaxPlayers = max_players;
}

VA(0x007a5770, 0xb)
t_network_application_data* t_network_application_description::get_application_data() const
{
	if (m_description.get() == NULL)
		return NULL;
	return static_cast<t_network_application_data*>(get_description()->pvApplicationReservedData);
}

DPN_APPLICATION_DESC* t_network_application_description::get_description() const
{
	return reinterpret_cast<DPN_APPLICATION_DESC*>(m_description.get());
}
