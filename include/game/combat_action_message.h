// A line of text over a creature in combat. Of several lines the one with the
// highest priority is shown.
#ifndef COMBAT_ACTION_MESSAGE_H
#define COMBAT_ACTION_MESSAGE_H

#include <string>

#include "counted_ptr.h"

class t_combat_creature;

// Evidence: the names of the values are ours, by their order.
enum t_combat_action_message_priority
{
	k_combat_action_message_priority_lowest,  // of a creature that defends or waits
	k_combat_action_message_priority_low,     // of an attack
	k_combat_action_message_priority_normal,  // of an empty message, and of what a spell or an ability does
	k_combat_action_message_priority_high,    // of a spell that is resisted
	k_combat_action_message_priority_highest  // of a stolen enchantment
};

class t_combat_action_message
{
public:
	t_combat_action_message();
	t_combat_action_message(t_combat_creature const& creature, std::string const& text, t_combat_action_message_priority priority);

	void                             clear();
	t_combat_creature const*         get_creature() const;
	std::string const&               get_text() const;
	t_combat_action_message_priority get_priority() const;
	bool                             is_displayable() const;
	void                             set_creature(t_combat_creature const& creature);
	void                             set_text(std::string const& text);
	void                             set_priority(t_combat_action_message_priority priority);

private:
	t_counted_const_ptr<t_combat_creature> m_creature;
	std::string                            m_text;
	t_combat_action_message_priority       m_priority;
}; // SIZE(t_combat_action_message, 0x18)

#endif
