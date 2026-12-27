// The address of a computer of a network game.
//
// The port has nothing yet that carries the game's messages (docs/porting.md, Network). So no address of a
// protocol can be made: the constructor fails as it does on a computer without DirectPlay, and the game says that
// the connection could not be created.
#ifndef NETWORK_ADDRESS_H
#define NETWORK_ADDRESS_H

#include <string>

#include "fixed_ints.h"

enum t_network_protocol : i32
{
	k_network_protocol_ipx,
	k_network_protocol_tcp_ip
};

class t_network_address
{
public:
	t_network_address();
	t_network_address(t_network_protocol protocol); // throws t_constructor_failure<t_network_address>

	bool                  set_port(i32 port);
	bool                  set_host_name(std::string const& name);
};

#endif
