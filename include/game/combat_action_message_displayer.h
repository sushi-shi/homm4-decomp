// Something in a combat that shows a message in the combat window as long as it goes on.
//
// Evidence: partial. display_action_message (0x005D4DD0) and erase_action_message (0x005D4F60) show the members.
#ifndef COMBAT_ACTION_MESSAGE_DISPLAYER_H
#define COMBAT_ACTION_MESSAGE_DISPLAYER_H

#include "combat_action_message.h"
#include "uncopyable.h"

class t_battlefield;

class t_combat_action_message_displayer : private t_uncopyable
{
public:
	t_combat_action_message_displayer(t_battlefield& battlefield);
	virtual ~t_combat_action_message_displayer();

	virtual void display_action_message(t_combat_action_message const& message);
	virtual void erase_action_message();

	t_combat_action_message const& get_action_message() const
	{
		return m_message;
	}

protected:
	t_battlefield&          m_battlefield;
	bool                    m_is_displayed;
	t_combat_action_message m_message;
};

#endif
