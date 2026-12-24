#include "precompiled.h"

#include "spell_actor_animation.h"

#include "battlefield.h"
#include "combat_actor.h"
#include "va.h"

VA(0x0085e430, 0x136)
t_spell_actor_animation::t_spell_actor_animation(t_battlefield& battlefield, t_combat_actor& actor,
                                                 t_counted_ptr<t_combat_spell> spell, t_handler handler)
	: t_counted_idle_processor(0, 1000 / actor.get_frames_per_second()), t_counted_animation(battlefield), m_actor(actor)
{
	m_handler = handler;
	m_spell = spell;
}

VA(0x0085e630, 0x11b)
void t_spell_actor_animation::on_idle()
{
	int frame = m_actor.get_current_frame_num();

	frame++;
	if (frame >= m_actor.get_frame_count())
	{
		t_counted_ptr<t_spell_actor_animation> self(this);

		animation_ended();
		suspend_idle_processing();
		m_actor.set_animation(0);
		m_battlefield.remove_object(&m_actor);
		m_battlefield.update_state();
		return;
	}
	m_battlefield.set_current_frame_num(m_actor, frame);
	if (frame >= m_actor.get_key_frame(m_actor.get_current_action()))
	{
		if (m_handler != 0)
			(*m_handler)();
		m_handler = 0;
	}
}
