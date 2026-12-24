// A message from one computer of a network game to another.
//
// Evidence: only what the players use is described.
#ifndef NETWORK_MESSAGE_H
#define NETWORK_MESSAGE_H

#include "counted_object.h"
#include "memory_buffer.h"

class t_network_message : public t_counted_object, public t_memory_buffer
{
public:
	t_network_message(int type);

private:
	char m_unknown_78[4];
};

// The names are ours.
enum t_network_message_type
{
	k_message_player_funds = 41
};

#endif
