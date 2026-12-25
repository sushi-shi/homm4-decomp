#include "precompiled.h"
#include "delay_effect.h"

t_delay_effect::t_delay_effect(t_delayed_effect* effect)
	: m_effect(effect)
{
}

void t_delay_effect::operator()(t_window* window)
{
	m_effect->execute(window);
}
