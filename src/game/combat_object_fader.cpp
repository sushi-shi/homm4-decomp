// Shows or hides an object of a combat by steps.
#include "precompiled.h"

#include "combat_object_fader.h"

#include "abstract_combat_object.h"
#include "battlefield.h"
#include "va.h"

VA(0x00606740, 0xa9)
t_combat_object_fader::t_combat_object_fader(t_battlefield& battlefield, t_abstract_combat_object* object, bool is_fading_in)
	: t_counted_idle_processor(0, 75), t_counted_animation(battlefield), m_object(object)
{
	m_is_fading_in = is_fading_in;
}

VA(0x006068b0, 0x1a0)
void t_combat_object_fader::on_idle()
{
	t_counted_ptr<t_combat_object_fader> self(this); // the object lets it go

	if (m_is_fading_in)
	{
		if (m_object->get_alpha() < m_object->get_maximum_alpha())
		{
			m_object->set_alpha(m_battlefield, m_object->get_alpha() + 1);
			return;
		}
		m_object->set_alpha(m_battlefield, m_object->get_maximum_alpha());
	}
	else if (m_object->get_alpha() > 0)
	{
		m_object->set_alpha(m_battlefield, m_object->get_alpha() - 1);
		return;
	}
	if (m_has_ended)
		return;

	t_counted_ptr<t_battlefield> battlefield(&m_battlefield);

	suspend_idle_processing();
	m_object->clear_fader();
	animation_ended();
	m_end_handler();
	m_battlefield.update_state();
	m_object = 0;
}
