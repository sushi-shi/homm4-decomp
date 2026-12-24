// Something in a combat that shows a message in the combat window as long as it goes on.
#include "precompiled.h"
#include "combat_action_message_displayer.h"

#include "battlefield.h"
#include "combat_window.h"
#include "va.h"

VA(0x005d4cc0, 0x22)
t_combat_action_message_displayer::t_combat_action_message_displayer(t_battlefield& battlefield)
	: m_battlefield(battlefield), m_is_displayed(false)
{
}

VA(0x005d4d10, 0xb1)
t_combat_action_message_displayer::~t_combat_action_message_displayer()
{
	if (m_is_displayed)
		erase_action_message();
}

VA(0x005d4dd0, 0x18e)
void t_combat_action_message_displayer::display_action_message(t_combat_action_message const& message)
{
	if (m_is_displayed)
		erase_action_message();
	m_message = message;

	t_combat_window* window = m_battlefield.get_combat_window();

	window->display_creature_action(*this, message);
	m_is_displayed = true;
}

VA(0x005d4f60, 0x2c)
void t_combat_action_message_displayer::erase_action_message()
{
	m_message.clear();
	if (m_is_displayed)
	{
		t_combat_window* window = m_battlefield.get_combat_window();

		if (window != 0)
			window->end_displayed_creature_action(*this);
		m_is_displayed = false;
	}
}
