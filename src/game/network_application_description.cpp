#include "precompiled.h"

#include "network_application_description.h"

#include <stddef.h>
#include <string.h>

t_network_application_description::t_network_application_description(bool can_migrate_host)
{
	m_can_migrate_host = can_migrate_host;
	m_max_players = 0;
}

t_network_application_description::t_network_application_description(std::string const& session_name, bool can_migrate_host)
{
	m_can_migrate_host = can_migrate_host;
	m_max_players = 0;
	m_session_name = session_name;
}

void t_network_application_description::set_application_data(std::string const& map_name, std::string const& map_description,
                                                             t_difficulty map_difficulty, bool has_password, i32 expansion)
{
	i32 name_size = map_name.length() + 1;
	i32 size = offsetof(t_network_application_data, text) + name_size + map_description.length() + 1;

	m_application_data.reset(new char[size]);

	t_network_application_data* data = reinterpret_cast<t_network_application_data*>(m_application_data.get());

	data->map_difficulty = map_difficulty;
	data->has_password = has_password;
	data->expansion = expansion;
	strcpy(data->text, map_name.c_str());
	strcpy(data->text + name_size, map_description.c_str());
	data->is_started = false;
}

void t_network_application_description::set_password(std::string const& password)
{
	m_password = password;
}

void t_network_application_description::set_max_players(i32 max_players)
{
	m_max_players = max_players;
}

t_network_application_data* t_network_application_description::get_application_data() const
{
	return reinterpret_cast<t_network_application_data*>(m_application_data.get());
}
