// Moves a missile from the creature to its target.
#include "precompiled.h"

#include "move_missile.h"

#include "angle.h"
#include "battlefield.h"
#include "combat_actor.h"
#include "combat_creature.h"
#include "game_time.h"
#include "options.h"
#include "va.h"

VA(0x007a37f0, 0x241)
t_move_missile::t_move_missile(t_combat_actor& missile, t_combat_creature& creature, t_map_point_3d const& end, bool is_arcing,
                               t_handler_2<t_counted_ptr<t_combat_creature>, t_map_point_2d> handler)
	: t_counted_idle_processor(5000 / get_combat_animation_speed()), t_counted_animation(creature.get_battlefield()),
	  m_creature(&creature), m_missile(missile)
{
	t_map_point_3d start = missile.get_position();

	m_is_arcing = is_arcing;
	m_end = end;
	m_offset = end - start;
	m_distance = sqrt(m_offset.row * m_offset.row + m_offset.column * m_offset.column);
	m_distance_left = m_distance;
	m_last_frame_time = get_time();
	m_frame_delay = 1000 / missile.get_frames_per_second();
	m_speed = missile.get_walk_distance();
	m_remainder.row = 0;
	m_remainder.column = 0;
	m_remainder.height = 0;
	m_handler = handler;

	t_direction direction = get_direction(start, end);

	m_battlefield.set_current_direction_and_action(missile, direction, k_combat_actor_action_walk, 0);
	if (!is_arcing)
		m_rise = 0;
	else
	{
		int steps = (m_distance_left + m_speed - 1) / m_speed;

		m_rise = steps * 2;
	}
}

VA(0x007a3b00, 0x265)
void t_move_missile::on_idle()
{
	unsigned long now = get_time();

	if (elapsed_time(now, m_last_frame_time) >= m_frame_delay)
	{
		int frame = m_missile.get_current_frame_num();

		frame++;
		if (frame >= m_missile.get_frame_count())
			frame = 0;
		m_battlefield.set_current_frame_num(m_missile, frame);
		m_last_frame_time = now;
	}

	t_map_point_3d position;
	unsigned long  time = get_next_time() - get_delay();
	int            steps = 1;

	while (elapsed_time(now, time) >= 0 && steps-- > 0)
	{
		time += get_delay();
		if (m_distance_left <= 0)
		{
			t_counted_ptr<t_counted_idle_processor> self(this); // the missile lets it go

			suspend_idle_processing();
			m_battlefield.remove_object(&m_missile);
			animation_ended();
			m_handler(m_creature, m_end);
			return;
		}

		t_map_point_3d step;

		position = m_missile.get_position();

		int distance = m_speed;

		if (distance > m_distance_left)
			distance = m_distance_left;
		m_distance_left -= distance;
		m_remainder += m_offset * distance;
		step = m_remainder / m_distance;
		position += step;
		m_remainder -= step * m_distance;
		if (m_is_arcing)
		{
			position.height += m_rise - 2;
			m_rise -= 4;
		}
	}
	set_next_time(time);
	m_battlefield.move_object(m_missile, position);
}
