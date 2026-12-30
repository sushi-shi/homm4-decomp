// What the players who look for a game are told about a game.
#ifndef NETWORK_APPLICATION_DESCRIPTION_H
#define NETWORK_APPLICATION_DESCRIPTION_H

#include <string>

#include "fixed_ints.h"
#include "difficulty.h"
#include "owned_ptr.h"

// The part that the network only hands on.
struct t_network_application_data
{
	t_difficulty map_difficulty;
	bool         is_started; // nobody can join any more
	bool         has_password;
	i32          expansion;  // the t_expansion_version that the map needs
	char         text[1];    // the name of the map and its description, each with a zero at its end
};

class t_network_application_description
{
public:
	t_network_application_description(bool can_migrate_host);
	t_network_application_description(std::string const& session_name, bool can_migrate_host);

	void set_application_data(std::string const& map_name, std::string const& map_description, t_difficulty map_difficulty,
                           bool has_password, i32 expansion);
	void set_password(std::string const& password);
	void set_max_players(i32 max_players);

	t_network_application_data* get_application_data() const;

private:
	bool                m_can_migrate_host;
	std::string         m_session_name;
	std::string         m_password;
	i32                 m_max_players;
	t_owned_array<char>           m_application_data;
};

#endif
