// Sends and receives the messages of a network game.
//
// Evidence: only what the units matched so far use is described; the bases stand in the constructor (0x007a76e0) and
// in the function table (0x0098d3a0).
#ifndef NETWORK_MANAGER_H
#define NETWORK_MANAGER_H

#include "counted_object.h"
#include "counted_ptr.h"
#include "idle_processor.h"
#include "network_message.h"

class t_network_message_processor;

// Hears what happens to a connection. The class has another name in the original, or none that we know.
class t_notification_handler
{
public:
	virtual void connected(long result) = 0;
	virtual void disconnected(long result) = 0;
	virtual void create_player(unsigned long player_id) = 0;
	virtual void destroy_player(unsigned long player_id, unsigned long reason) = 0;
	virtual void receive(unsigned long player_id, void* data, unsigned long size, unsigned long handle) = 0;
};

class t_network_manager : public t_notification_handler, public t_counted_object, public t_idle_processor
{
public:
	virtual ~t_network_manager();

	void add_message_processor(t_network_message_processor* processor);
	void remove_message_processor(t_network_message_processor* processor);
	bool send(unsigned long player_id, t_counted_ptr<t_network_message> message, bool unknown, bool guaranteed);

	virtual void connected(long result);
	virtual void disconnected(long result);
	virtual void create_player(unsigned long player_id);
	virtual void destroy_player(unsigned long player_id, unsigned long reason);
	virtual void receive(unsigned long player_id, void* data, unsigned long size, unsigned long handle);

protected:
	virtual void on_idle();
};

void                             destroy_network_manager();
t_counted_ptr<t_network_manager> get_network_manager();

#endif
