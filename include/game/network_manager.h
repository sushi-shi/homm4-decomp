// Sends and receives the messages of a network game.
//
// Evidence: only what the players use is described.
#ifndef NETWORK_MANAGER_H
#define NETWORK_MANAGER_H

#include "counted_object.h"
#include "counted_ptr.h"
#include "network_message.h"

class t_network_manager : public t_counted_object
{
public:
	bool send(unsigned long player_id, t_counted_ptr<t_network_message> message, bool unknown, bool guaranteed);
};

void                             destroy_network_manager();
t_counted_ptr<t_network_manager> get_network_manager();

#endif
