// The name of the value in the registry that keeps the player's name for network games.
//
// Evidence: five units have the pointer as their first variable, two of them (the network setup
// and its player panels) without using it. A unit that includes network_setup.h alone has it not.
// The names of the header and the variable are ours.
#ifndef PLAYER_NAME_VALUE_H
#define PLAYER_NAME_VALUE_H

static char const* k_player_name_value = "Multiplayer_Player_Name";

#endif
