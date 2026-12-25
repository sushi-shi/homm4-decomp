// Plays the pictures of one action of a creature.
#include "precompiled.h"

#include "play_combat_animation.h"

#include "battlefield.h"
#include "combat_creature.h"
#include "options.h"
#include "va.h"

#include <assert.h>

VA(0x007dcc40, 0x1e8)
t_play_combat_animation::t_play_combat_animation(t_combat_creature& creature, t_direction direction,
                                                 t_combat_actor_action_id action, bool play_sound)
	: t_counted_idle_processor(20), t_counted_animation(creature.get_battlefield()), m_creature(&creature)
{
	m_action = action;
	m_has_begun = false;
	m_is_reversed = false;
	m_has_shown_key_frame = false;
	if (play_sound)
		creature.play_sound(action, false);
	if (action == k_combat_actor_action_die)
		creature.clear_spell(k_spell_frozen, m_message);
	if (creature.get_current_action() != k_combat_actor_action_die)
	{
		t_combat_actor_action_id first_action;

		if (creature.has_action(k_combat_actor_action_base_frame, direction))
			first_action = k_combat_actor_action_base_frame;
		else
			first_action = k_combat_actor_action_wait;
		m_battlefield.set_current_direction_and_action(creature, direction, first_action, 0);
	}
	else
	{
		m_has_begun = true;
		m_battlefield.set_current_action(*m_creature, m_action);
	}
	if (m_action == k_combat_actor_action_wait || m_action == k_combat_actor_action_fidget)
		set_delay(1000 / creature.get_frames_per_second(action));
	else
		set_delay(100000 / (creature.get_frames_per_second(action) * get_combat_animation_speed()));
	if (action == k_combat_actor_action_wait || action == k_combat_actor_action_fidget)
		animation_ended();
	if (action != k_combat_actor_action_wait)
		return;
	if (!creature.has_action(k_combat_actor_action_wait, direction))
		suspend_idle_processing();
}

VA(0x007dce50, 0xcc)
t_play_combat_animation::~t_play_combat_animation()
{
}

VA(0x007dcf20, 0x33)
void t_play_combat_animation::set_reverse(bool reverse)
{
	m_is_reversed = reverse;
	if (m_creature->get_current_action() == m_action && reverse)
		m_battlefield.set_current_frame_num(*m_creature, m_creature->get_frame_count() - 1);
}

// Evidence: the debug build made self only in the four blocks that call a handler or end the
// animation; Complete makes it for every call. The words of the assertion are ours, its place and
// length are those of the debug build.
VA(0x007dcf60, 0x3a9)
void t_play_combat_animation::on_idle()
{
	unsigned long                           now = get_time();
	unsigned long                           time = get_next_time() - get_delay();
	t_battlefield&                          battlefield = m_battlefield;
	t_counted_ptr<t_counted_idle_processor> self(this); // the creature lets it go

	if (m_creature->is_active(k_spell_frozen))
	{
		suspend_idle_processing();
		animation_ended();
		m_creature->set_wait_animation();
		m_key_frame_handler(*m_creature);
		m_end_handler(*m_creature);
		return;
	}
	while (elapsed_time(now, time) >= 0)
	{
		int  frame;
		int  frame_count;
		bool is_finished;

		time += get_delay();
		set_next_time(time);
		if (m_creature->get_current_action() != m_action && m_action != k_combat_actor_action_wait)
		{
			if (m_has_begun) // the creature does something else now
			{
				suspend_idle_processing();
				animation_ended();
				m_creature->set_wait_animation();
				m_end_handler(*m_creature);
				return;
			}
			m_has_begun = true;
			battlefield.set_current_action(*m_creature, m_action);
			frame_count = m_creature->get_frame_count();
			if (m_is_reversed)
				frame = frame_count - 1;
			else
				frame = 0;
		}
		else
		{
			frame = m_creature->get_current_frame_num();
			frame_count = m_creature->get_frame_count();
			if (m_is_reversed)
				frame--;
			else
				frame++;
		}
		if (m_is_reversed)
			is_finished = frame < 0;
		else
			is_finished = frame >= frame_count;
		if (is_finished)
		{
			if (m_action != k_combat_actor_action_wait)
			{
				if (m_action == k_combat_actor_action_die && !m_is_reversed)
				{
					m_creature->set_underlay(true);
					suspend_idle_processing();
					animation_ended();
					m_creature->set_animation(0);
					m_end_handler(*m_creature);
					return;
				}
				if (m_creature->has_action(k_combat_actor_action_base_frame))
					battlefield.set_current_action(*m_creature, k_combat_actor_action_base_frame);
				else
					battlefield.set_current_action(*m_creature, k_combat_actor_action_wait);
				set_delay(1000 / m_creature->get_frames_per_second());
				return;
			}
			frame = 0;
			assert(m_creature->get_current_frame_num() == frame_count - 1);
			if (m_creature->get_current_action() == k_combat_actor_action_base_frame)
			{
				battlefield.set_current_action(*m_creature, k_combat_actor_action_wait);
				return;
			}
			if (m_creature->has_action(k_combat_actor_action_base_frame))
			{
				battlefield.set_current_action(*m_creature, k_combat_actor_action_base_frame);
				return;
			}
			if (frame_count == 1)
			{
				suspend_idle_processing();
				return;
			}
		}
		battlefield.set_current_frame_num(*m_creature, frame);
		if (!m_has_shown_key_frame && m_creature->get_current_action() == m_action
		    && (frame >= m_creature->get_key_frame(m_action) || frame == frame_count - 1))
		{
			m_key_frame_handler(*m_creature);
			m_key_frame_handler = t_handler_1<t_combat_creature&>();
			m_has_shown_key_frame = true;
		}
	}
}
