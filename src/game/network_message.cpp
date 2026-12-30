#include "precompiled.h"

#include "network_message.h"

#include "streambuf_operators.h"

t_network_message::t_network_message(void const* data, i32 size)
{
	sputn(static_cast<char const*>(data), size);
}

// Retail bug: the number of the sender is not set. t_adventure_frame puts "disconnected" into the
// list of whatever sender it finds here, and does not see it again.
t_network_message::t_network_message(t_network_message_type type)
{
	put(*this, type);
}

t_network_message_type t_network_message::get_type()
{
	return get<t_network_message_type>(*this);
}

u32 t_network_message::get_sender_id() const
{
	return m_sender_id;
}

void t_network_message::set_sender_id(u32 sender_id)
{
	m_sender_id = sender_id;
}
