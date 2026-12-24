// What the player enters about a network game that shall be created.
#ifndef NETWORK_GAME_INFO_H
#define NETWORK_GAME_INFO_H

#include "counted_object.h"

#include <string>

struct t_network_game_info : public t_counted_object
{
	int         m_unknown_8;  // not used, but the places of the members after it show it
	std::string m_unknown_c;  // not used, but the constructor shows it
	bool        m_unknown_1c; // set by the main menu
	std::string m_unknown_20; // not used, but the constructor shows it
	int         m_max_players;
	std::string m_password;
	int         m_port; // 0 if the connection needs none
	std::string m_player_name;
	std::string m_session_name;
	int         m_unknown_68;
};

#endif
