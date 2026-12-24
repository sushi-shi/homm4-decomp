// A line of text over a creature in combat. Of several lines the one with the highest priority is shown.
//
// Evidence: partial. add_damage (0x00555EF0) copies the three members one after the other.
#ifndef COMBAT_ACTION_MESSAGE_H
#define COMBAT_ACTION_MESSAGE_H

#include <string>

#include "counted_ptr.h"

class t_combat_creature;

enum t_combat_action_message_priority
{
	k_combat_action_message_priority_1 = 1, // of an attack
	k_combat_action_message_priority_2 = 2 // of the text of a spell that an artifact casts
};

class t_combat_action_message
{
public:
	t_combat_action_message();
	t_combat_action_message(t_combat_creature const& creature, std::string const& text, t_combat_action_message_priority priority);

	void                             clear();
	t_combat_creature const*         get_creature() const;
	t_combat_action_message_priority get_priority() const;
	std::string const&               get_text() const // inline in the debug build
	{
		return m_text;
	}
	bool                             is_displayable() const;
	void                             set_creature(t_combat_creature const& creature);
	void                             set_priority(t_combat_action_message_priority priority);
	void                             set_text(std::string const& text) // inline in the debug build
	{
		m_text = text;
	}

private:
	t_counted_ptr<t_combat_creature> m_creature;
	std::string                      m_text;
	t_combat_action_message_priority m_priority;
};

#endif
