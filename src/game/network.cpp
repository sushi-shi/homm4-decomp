// The one network manager of the program: makes it, gives it out and ends it.
#include "precompiled.h"

#include "network_manager.h"

#include "va.h"

DATA(0x00ac00dc)
static t_counted_ptr<t_network_manager> g_network_manager(new t_network_manager);

VA(0x007a4f10, 0x24)
t_counted_ptr<t_network_manager> get_network_manager()
{
	return g_network_manager;
}

VA(0x007a4f40, 0x29)
void destroy_network_manager()
{
	g_network_manager = 0;
}
