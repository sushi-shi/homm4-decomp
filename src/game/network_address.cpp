#include "precompiled.h"

#include "network_address.h"

#include "constructor_failure.h"
#include "platform/notice.h"

t_network_address::t_network_address()
{
}

t_network_address::t_network_address(t_network_protocol protocol)
{
	platform::report("network", "nothing carries the messages of a network game yet");
		throw t_constructor_failure<t_network_address>();
}

bool t_network_address::set_port(i32 port)
{
	return false;
}

bool t_network_address::set_host_name(std::string const& name)
{
		return false;
}
