// The one network manager of the program: makes it, gives it out and ends it.
#include "precompiled.h"

#include "network_manager.h"

static t_counted_ptr<t_network_manager> g_network_manager(new t_network_manager);

t_counted_ptr<t_network_manager> get_network_manager()
{
	return g_network_manager;
}

void destroy_network_manager()
{
	g_network_manager = NULL;
}
