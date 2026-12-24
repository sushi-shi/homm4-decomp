// An animation that the battlefield waits for before the next creature acts.
#include "precompiled.h"
#include "counted_animation.h"

#include "battlefield.h"
#include "va.h"

VA(0x0063C4F0, 0x53)
t_counted_animation::t_counted_animation(t_battlefield& battlefield)
	: t_combat_action_message_displayer(battlefield)
{
	m_has_ended = false;
	battlefield.animation_started(this);
}

VA(0x0063C570, 0x64)
t_counted_animation::~t_counted_animation()
{
	if (!m_has_ended)
	{
		m_has_ended = true;
		m_battlefield.animation_ended(this);
	}
}

VA(0x0063C5E0, 0x1E)
void t_counted_animation::animation_ended()
{
	erase_action_message();
	if (!m_has_ended)
	{
		m_has_ended = true;
		m_battlefield.animation_ended(this);
	}
}
