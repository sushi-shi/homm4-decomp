#include "precompiled.h"

// FLAGGED FOR CLEANUP (accepted for 100%): the class is named once more here. With it the type
// information and the adjustors of this file stand in the original's order.
class t_combat_action_message_displayer;

#include "cloud_animation.h"

#include "battlefield.h"
#include "combat_actor.h"
#include "combat_actor_model_cache.h"
#include "options.h"

VA(0x005d3a30, 0xec)
t_cloud_animation::t_cloud_animation(t_battlefield& battlefield, t_combat_actor& actor)
	: t_counted_idle_processor(50), t_counted_animation(battlefield), m_actor(actor)
{
	set_delay(100000 / (m_actor.get_frames_per_second() * get_combat_animation_speed()));
	m_battlefield.preload(actor, k_combat_actor_action_walk, k_direction_northeast);
	// Retail bug: this asks for the walk, which every cloud has, and not for the
	// postwalk that it loads.
	if (actor.has_action(k_combat_actor_action_walk, k_direction_northeast))
		m_battlefield.preload(actor, k_combat_actor_action_postwalk, k_direction_northeast);
}

void t_cloud_animation::end_animation()
{
	animation_ended();
	suspend_idle_processing();
	m_battlefield.remove_object(&m_actor);
	m_battlefield.update_state();
}

VA(0x005d3c20, 0x21d)
void t_cloud_animation::on_idle()
{
	int           frame = m_actor.get_current_frame_num();
	int           frame_count = m_actor.get_frame_count();
	unsigned long time = get_next_time() - get_delay();
	unsigned long now = get_time();

	while (elapsed_time(now, time) >= 0)
	{
		time += get_delay();
		frame++;
		if (frame < frame_count)
		{
			m_battlefield.set_current_frame_num(m_actor, frame);
			if (frame == frame_count - 1)
				break;
		}
		else
		{
			t_combat_actor_action_id         action = m_actor.get_current_action();
			t_counted_ptr<t_cloud_animation> self(this); // the actor lets it go

			switch (action)
			{
			case k_combat_actor_action_walk:
				if (!m_actor.has_action(k_combat_actor_action_postwalk, k_direction_northeast))
				{
					end_animation();
					return;
				}
				m_battlefield.set_current_action(m_actor, k_combat_actor_action_postwalk);
				break;

			case k_combat_actor_action_prewalk:
				m_battlefield.set_current_action(m_actor, k_combat_actor_action_walk);
				break;

			case k_combat_actor_action_postwalk:
				end_animation();
				return;
			}
			set_next_time(time);
			set_delay(100000 / (m_actor.get_frames_per_second() * get_combat_animation_speed()));
		}
	}
	set_next_time(time);
}

VA(0x005d3e40, 0x259)
t_cloud_animation* start_cloud_animation(t_combat_creature* creature, t_battlefield& battlefield,
                                         t_cached_ptr<t_combat_actor_model> model, t_map_point_2d position)
{
	t_counted_ptr<t_combat_actor> actor(
		new t_unsaved_combat_actor(&battlefield, model, k_combat_actor_action_prewalk, k_direction_northeast));

	if (!actor->has_action(k_combat_actor_action_prewalk, k_direction_northeast))
		actor->set_current_action(k_combat_actor_action_walk);

	int half_size = actor->get_half_footprint_size();

	position -= t_map_point_2d(half_size, half_size);
	if (battlefield.off_map(*actor, get_cell(position)))
		return 0;
	battlefield.place_object(actor, position);

	t_cloud_animation* animation = new t_cloud_animation(battlefield, *actor);

	actor->set_animation(animation);
	return animation;
}

namespace
{
	class t_boulder_animation : public t_counted_idle_processor, public t_counted_animation
	{
	public:
		t_boulder_animation(t_battlefield& battlefield, t_combat_actor& actor);

		virtual void on_idle();

	protected:
		void end_animation();

		t_combat_actor& m_actor;
	}; // SIZE(t_boulder_animation, 0x54)
}

t_boulder_animation::t_boulder_animation(t_battlefield& battlefield, t_combat_actor& actor)
	: t_counted_idle_processor(50), t_counted_animation(battlefield), m_actor(actor)
{
	set_delay(100000 / (m_actor.get_frames_per_second() * get_combat_animation_speed()));
}

void t_boulder_animation::end_animation()
{
	animation_ended();
	suspend_idle_processing();
	m_battlefield.remove_object(&m_actor);
	m_battlefield.update_state();
}

VA(0x005d4130, 0xfc)
void t_boulder_animation::on_idle()
{
	int           frame = m_actor.get_current_frame_num();
	int           frame_count = m_actor.get_frame_count();
	unsigned long time = get_next_time() - get_delay();
	unsigned long now = get_time();

	while (elapsed_time(now, time) >= 0)
	{
		time += get_delay();
		frame++;
		if (frame >= frame_count)
		{
			t_counted_ptr<t_boulder_animation> self(this); // the actor lets it go

			end_animation();
			return;
		}
		m_battlefield.set_current_frame_num(m_actor, frame);
		if (frame == frame_count - 1)
			break;
	}
	set_next_time(time);
}

VA(0x005d4230, 0x2bf)
void start_boulder_animation(t_combat_creature* creature, t_battlefield& battlefield, t_map_point_2d position)
{
	static t_combat_actor_model_cache_set boulder_puff_models("missile.Boulder_Puff");

	t_counted_ptr<t_combat_actor> actor(new t_unsaved_combat_actor(&battlefield,
	                                                               boulder_puff_models.get(battlefield.get_model_scale()),
	                                                               k_combat_actor_action_cast_spell, k_direction_northeast));
	int                           half_size = actor->get_half_footprint_size();

	position.row -= half_size;
	position.column -= half_size;
	if (battlefield.off_map(*actor, get_cell(position)))
		return;
	battlefield.place_object(actor, position);
	actor->set_animation(new t_boulder_animation(battlefield, *actor));
}
