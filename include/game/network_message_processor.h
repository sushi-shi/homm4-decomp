// Something that wants to see the messages of a network game, such as a dialog that waits
// for the answer of a player.
//
// Evidence: from its function table (0x0097978c), and from the network manager
// (0x007a8b10), which gives a message to one after another until one of them takes it. The
// names of the functions are ours.
#ifndef NETWORK_MESSAGE_PROCESSOR_H
#define NETWORK_MESSAGE_PROCESSOR_H

#include "counted_ptr.h"

class t_external_string;
class t_network_message;

extern t_external_string const k_waiting_for_remote_player; // the text of a dialog that waits for the answer
extern t_external_string const k_text_communications_failure;

class t_network_message_processor
{
public:
	virtual void message_processed(); // for the one that took the message, after the manager is ready for the next
	virtual bool process_message(t_counted_ptr<t_network_message> message) = 0; // true when nobody else has to see it
}; // SIZE(t_network_message_processor, 0x4)

// Shows the messages to a processor as long as it lives.
class t_network_message_processor_registration
{
public:
	t_network_message_processor_registration(t_network_message_processor* processor);
	~t_network_message_processor_registration();

private:
	t_network_message_processor* m_processor;
};

#endif
