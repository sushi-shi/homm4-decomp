// Shows a message in the combat window for some time, while the combat goes on.
#include "precompiled.h"
#include "combat_non_blocking_message_displayer.h"

#include <assert.h>

#include "options.h"
#include "va.h"

VA(0x006064d0, 0x63)
t_combat_non_blocking_message_displayer::t_combat_non_blocking_message_displayer(t_battlefield& battlefield)
	: t_combat_action_message_displayer(battlefield), t_idle_processor(1, 20), m_is_active(false)
{
}

VA(0x006065b0, 0x77)
void t_combat_non_blocking_message_displayer::display_action_message(t_combat_action_message const& message, unsigned long duration)
{
	// Retail bug: a message of higher priority than the shown one is refused, not one of lower priority. The two messages that come
	// here, defend and wait, have the same priority, so that it does no harm.
	if (m_is_active && get_action_message().get_priority() < message.get_priority())
		return;
	t_combat_action_message_displayer::display_action_message(message);
	set_delay(duration * 100 / get_combat_animation_speed());
	if (!m_is_active)
	{
		resume_idle_processing();
		m_is_active = true;
	}
}

VA(0x00606630, 0x18)
void t_combat_non_blocking_message_displayer::erase_action_message()
{
	suspend_idle_processing();
	m_is_active = false;
	t_combat_action_message_displayer::erase_action_message();
}

VA(0x00606650, 0x9)
void t_combat_non_blocking_message_displayer::on_idle()
{
	assert(m_is_active);
	erase_action_message();
}
