// What the player enters about a network game that shall be created.
#ifndef NETWORK_GAME_INFO_H
#define NETWORK_GAME_INFO_H

#include "counted_object.h"

#include <string>

int const k_no_port = 0; // of a game over IPX. The name is ours.

struct t_network_game_info : public t_counted_object
{
	int         m_unknown_8;  // Dead in retail (never used): the places of the members after it show it
	std::string m_unknown_c;  // Dead in retail (never used): the constructor shows it
	bool        m_is_lan; // set by the main menu
	std::string m_unknown_20; // Dead in retail (never used): the constructor shows it
	int         m_max_players;
	std::string m_password;
	int         m_port; // k_no_port if the connection needs none
	std::string m_player_name;
	std::string m_session_name;
	int         m_unknown_68; // Dead in retail (never used): the size of the class shows it
}; // SIZE(t_network_game_info, 0x6c)

#endif
