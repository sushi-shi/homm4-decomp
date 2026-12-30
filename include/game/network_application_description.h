// What DirectPlay and the players who look for a game are told about a game.
//
// Evidence: the names are ours. The object stands between network_address and network_combat, so
// homm4-symbols' name t_network_session_description cannot be that of the original.
#ifndef NETWORK_APPLICATION_DESCRIPTION_H
#define NETWORK_APPLICATION_DESCRIPTION_H

#include <string>

#include "difficulty.h"
#include "owned_ptr.h"

struct _DPN_APPLICATION_DESC;

// The part that DirectPlay only hands on.
struct t_network_application_data
{
	t_difficulty map_difficulty;
	bool         is_started; // nobody can join any more
	bool         has_password;
	int          expansion;  // the t_expansion_version that the map needs
	char         text[1];    // the name of the map and its description, each with a zero at its end
};

class t_network_application_description
{
public:
	t_network_application_description(bool can_migrate_host);
	t_network_application_description(std::string const& session_name, bool can_migrate_host);
	t_network_application_description(unsigned long size); // for DirectPlay to fill

	void set_application_data(std::string const& map_name, std::string const& map_description, t_difficulty map_difficulty,
	                          bool has_password, int expansion);
	void set_password(std::string const& password);
	void set_max_players(int max_players);

	t_network_application_data* get_application_data() const;
	_DPN_APPLICATION_DESC*      get_description() const;

private:
	void initialize(bool can_migrate_host);

	t_owned_array<char>           m_description;
	t_owned_array<char>           m_application_data;
	t_owned_array<unsigned short> m_password;
	t_owned_array<unsigned short> m_session_name;
}; // SIZE(t_network_application_description, 0x10)

#endif
