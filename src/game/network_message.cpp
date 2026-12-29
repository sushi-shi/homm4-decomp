#include "precompiled.h"

#include "network_message.h"

#include "streambuf_operators.h"

VA(0x007aa290, 0x6e)
t_network_message::t_network_message(void const* data, int size)
{
	sputn(static_cast<char const*>(data), size);
}

// Retail bug: the number of the sender is not set. t_adventure_frame puts "disconnected" into the
// list of whatever sender it finds here, and does not see it again.
VA(0x007aa370, 0x98)
t_network_message::t_network_message(t_network_message_type type)
{
	put(*this, type);
}

VA(0x007aa410, 0x3f)
t_network_message_type t_network_message::get_type()
{
	return get<t_network_message_type>(*this);
}

VA(0x007aa450, 0x4)
unsigned long t_network_message::get_sender_id() const
{
	return m_sender_id;
}

VA(0x007aa460, 0xa)
void t_network_message::set_sender_id(unsigned long sender_id)
{
	m_sender_id = sender_id;
}
