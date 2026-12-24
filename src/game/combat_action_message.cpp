// A line of text over a creature in combat.
#include "precompiled.h"
#include "combat_action_message.h"

#include "combat_creature.h"
#include "va.h"

VA(0x005d4680, 0x136)
t_combat_action_message::t_combat_action_message()
{
	clear();
}

VA(0x005d47c0, 0x170)
t_combat_action_message::t_combat_action_message(t_combat_creature const& creature, std::string const& text,
                                                 t_combat_action_message_priority priority)
	: m_creature(&creature), m_text(text), m_priority(priority)
{
}

VA(0x005d4930, 0x100)
void t_combat_action_message::clear()
{
	m_creature = 0;
	m_text.erase();
	m_priority = k_combat_action_message_priority_2;
}

VA(0x005d4a30, 0x3)
t_combat_creature const* t_combat_action_message::get_creature() const
{
	return m_creature;
}

std::string const& t_combat_action_message::get_text() const
{
	return m_text;
}

VA(0x005d4a40, 0x4)
t_combat_action_message_priority t_combat_action_message::get_priority() const
{
	return m_priority;
}

VA(0x005d4a50, 0x15)
bool t_combat_action_message::is_displayable() const
{
	return m_creature != 0 && !m_text.empty();
}

VA(0x005d4a70, 0x2b)
void t_combat_action_message::set_creature(t_combat_creature const& creature)
{
	m_creature = &creature;
}

VA(0x005d4aa0, 0x131)
void t_combat_action_message::set_text(std::string const& text)
{
	m_text = text;
}

VA(0x005d4be0, 0xa)
void t_combat_action_message::set_priority(t_combat_action_message_priority priority)
{
	m_priority = priority;
}
