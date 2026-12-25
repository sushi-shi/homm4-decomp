// Moves a creature to another place in a straight line without the pictures of a walk.
#include "precompiled.h"

#include "translation_animation.h"

#include "battlefield.h"
#include "combat_creature.h"
#include "va.h"

#include <assert.h>
int const k_steps = 15;

VA(0x008c6cb0, 0x13d)
t_translation_animation::t_translation_animation(t_combat_creature& creature, t_map_point_3d const& end)
	: t_counted_idle_processor(0, 100), t_counted_animation(creature.get_battlefield()), m_creature(creature)
{
	m_start = creature.get_position();
	creature.clear_influence();
	if (creature.is_in_tower())
		creature.remove_from_tower();
	m_end = end;
	m_distance = end - m_start;
	m_moved = t_map_point_3d(0, 0, 0);
	m_steps_left = k_steps;
}

VA(0x008c6e80, 0x17e)
void t_translation_animation::on_idle()
{
	t_map_point_3d position;

	m_moved += m_distance;
	position = m_moved / k_steps + m_start;
	m_battlefield.move_object(m_creature, position);
	if (--m_steps_left <= 0)
	{
		// Evidence: the build of October 2002 has an assert here that asks t_attackable_object of the creature one thing; what it
		// asks is ours.
		assert(!m_creature.is_in_tower());
		if (m_battlefield.get_tower(m_creature.get_cell_position(), m_creature.get_footprint()) != 0)
			m_creature.place_in_tower();

		t_counted_ptr<t_translation_animation> self(this); // the creature lets it go

		animation_ended();
		suspend_idle_processing();
		m_creature.set_influence();
		m_creature.set_wait_animation();
		m_battlefield.end_animation(m_creature);
	}
}
