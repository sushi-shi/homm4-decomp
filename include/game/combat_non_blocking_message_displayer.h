// Shows a message in the combat window for some time, while the combat goes on.
#ifndef COMBAT_NON_BLOCKING_MESSAGE_DISPLAYER_H
#define COMBAT_NON_BLOCKING_MESSAGE_DISPLAYER_H

#include "combat_action_message_displayer.h"
#include "idle_processor.h"

class t_combat_non_blocking_message_displayer : private t_combat_action_message_displayer, private t_idle_processor
{
public:
	t_combat_non_blocking_message_displayer(t_battlefield& battlefield);

	// The duration is that at the normal speed of combat animations. A message of lower priority than the one that is
	// shown is not displayed.
	void         display_action_message(t_combat_action_message const& message, unsigned long duration);
	virtual void erase_action_message();

private:
	virtual void on_idle();

	bool m_is_active; // the time of a message is running
};

#endif
