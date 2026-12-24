// An action that waits until an animation has shown its key frame.
#include "precompiled.h"
#include "delay_effect.h"

#include "va.h"

VA(0x0066A990, 0x3B)
t_delay_effect::t_delay_effect(t_delayed_effect* effect)
	: m_effect(effect)
{
}

VA(0x0066AA60, 0x10)
void t_delay_effect::operator()(t_window* window)
{
	m_effect->execute(window);
}
