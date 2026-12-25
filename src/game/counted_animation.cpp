// An animation that the battlefield waits for before the next creature acts.
#include "precompiled.h"
#include "counted_animation.h"

#include "battlefield.h"

t_counted_animation::t_counted_animation(t_battlefield& battlefield)
	: t_combat_action_message_displayer(battlefield)
{
	m_has_ended = false;
	m_battlefield.animation_started(this);
}

t_counted_animation::~t_counted_animation()
{
	animation_ended();
}

void t_counted_animation::animation_ended()
{
	erase_action_message();
	if (m_has_ended)
		return;
	m_has_ended = true;
	m_battlefield.animation_ended(this);
}
