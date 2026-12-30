#include "precompiled.h"
#include "combat_action_message_displayer.h"

#include "battlefield.h"
#include "combat_window.h"

t_combat_action_message_displayer::t_combat_action_message_displayer(t_battlefield& battlefield)
	: m_battlefield(battlefield), m_is_displayed(false)
{
}

t_combat_action_message_displayer::~t_combat_action_message_displayer()
{
	if (m_is_displayed)
		erase_action_message();
}

void t_combat_action_message_displayer::display_action_message(t_combat_action_message const& message)
{
	if (m_is_displayed)
		erase_action_message();
	m_message = message;

	t_combat_window* window = m_battlefield.get_combat_window();

	// While a saved fight is read there is no window yet, and the message is empty.
	if (window != 0)
		window->display_creature_action(*this, message);
	m_is_displayed = true;
}

void t_combat_action_message_displayer::erase_action_message()
{
	m_message.clear();
	if (m_is_displayed)
	{
		t_combat_window* window = m_battlefield.get_combat_window();

		if (window != NULL)
			window->end_displayed_creature_action(*this);
		m_is_displayed = false;
	}
}
