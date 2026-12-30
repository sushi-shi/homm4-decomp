#include "precompiled.h"

#include "play_combat_walk.h"

#include "battlefield.h"
#include "combat_creature.h"
#include "direction.h"
#include "options.h"
#include "sound.h"

#include <assert.h>

static int const k_step_distance = 16;          // from a cell to the next one
static int const k_diagonal_step_distance = 24; // the same if the direction has an odd number

VA(0x007de960, 0x1f4)
t_play_combat_walk::t_play_combat_walk(t_combat_creature& creature, t_combat_path const& path,
                                       t_handler_1<t_combat_creature&> handler)
	: t_counted_idle_processor(k_minimum_idle_delay), t_counted_animation(creature.get_battlefield()), m_creature(creature), m_path(path)
{
	m_handler = handler;
	m_path_index = m_path.size() - 1;
	if (creature.is_in_tower())
	{
		t_combat_path_point point = m_path[m_path_index];

		creature.remove_from_tower();
		m_battlefield.move_object(creature, point.last_point << k_subcell_shift);
	}
	m_sound = creature.play_sound(k_combat_actor_action_walk, true);
	creature.clear_influence();
	begin_move();
}

VA(0x007deb80, 0xfa)
t_play_combat_walk::~t_play_combat_walk()
{
	if (m_sound != NULL)
	{
		m_sound->stop(true);
		m_sound = NULL;
	}
}

VA(0x007dec80, 0x14f)
void t_play_combat_walk::begin_move()
{
	int prewalk_distance = m_creature.get_prewalk_distance();
	int postwalk_distance = m_creature.get_postwalk_distance();
	int walk_distance = m_creature.get_walk_distance();

	m_path_distance = 0;
	for (int i = 0; i <= m_path_index; i++)
	{
		if (m_path[i].direction & 1)
			m_path_distance += k_diagonal_step_distance;
		else
			m_path_distance += k_step_distance;
	}
	m_walk_count = (m_path_distance - prewalk_distance - postwalk_distance + walk_distance / 2) / walk_distance;
	if (m_walk_count < 0)
		m_walk_count = 0;

	t_combat_path_point point = m_path[m_path_index];
	t_direction         direction = point.direction;
	t_battlefield&      battlefield = m_battlefield;

	m_animation_distance = prewalk_distance + m_walk_count * walk_distance + postwalk_distance;
	battlefield.set_current_direction_and_action(m_creature, direction, k_combat_actor_action_prewalk, 0);
	calculate_threshold(k_combat_actor_action_prewalk);

	m_remainder = m_step;

	int distance = m_remainder / m_threshold;

	m_remainder %= m_threshold;
	m_cell_distance = k_step_distance - distance;

	t_map_point_2d offset = get_direction_offset(direction) * distance;

	battlefield.move_object(m_creature, m_creature.get_position() + offset);
}

VA(0x007dedd0, 0xdc)
void t_play_combat_walk::calculate_threshold(t_combat_actor_action_id action)
{
	int         frame_count = m_creature.get_frame_count(action);
	t_direction direction = m_creature.get_current_direction();

	switch (action)
	{
		case k_combat_actor_action_prewalk:
			m_step = m_creature.get_prewalk_distance() * m_path_distance;
			m_threshold = m_animation_distance * (frame_count + 1);
			break;

		case k_combat_actor_action_walk:
			m_step = m_creature.get_walk_distance() * m_path_distance;
			m_threshold = m_animation_distance * frame_count;
			break;

		case k_combat_actor_action_postwalk:
			m_step = m_creature.get_postwalk_distance() * m_path_distance;
			m_threshold = m_animation_distance * (frame_count + 1);
			break;

		default:
			assert(false);
			break;
	}
	if (m_threshold == 0)
		m_threshold = 1;
	if (direction & 1)
		m_threshold += m_threshold >> 1;
	set_delay(100000 / (m_creature.get_frames_per_second() * get_combat_animation_speed()));
}

void t_play_combat_walk::end_move()
{
	t_battlefield& battlefield = m_battlefield;

	if (m_creature.has_action(k_combat_actor_action_base_frame))
		battlefield.set_current_action(m_creature, k_combat_actor_action_base_frame);
	else
		battlefield.set_current_action(m_creature, k_combat_actor_action_wait);
	if (m_sound != NULL)
	{
		m_sound->stop(true);
		m_sound = NULL;
	}
	m_path_index = -1;
}

VA(0x007deeb0, 0x114)
void t_play_combat_walk::enter_tower()
{
	t_battlefield& battlefield = m_battlefield;

	while (m_path_index > 0 && m_path[m_path_index].is_tower)
		m_path_index--;

	t_map_point_2d position = m_path[m_path_index];

	position <<= k_subcell_shift;
	battlefield.move_object(m_creature, position);
	if (m_path[m_path_index].is_tower)
	{
		m_creature.place_in_tower();
		end_move();
	}
	else
		begin_move();
}

// Walks the creature along its path, one frame for every delay that has passed. The path is
// kept backwards: the index counts down and the first entry is the goal. A point with another
// direction takes one call in which the creature only turns, and a point inside a tower hands
// over to enter_tower(). The start-up, the counted turns of the walk animation and the stop
// each move the creature by their share of the path; after the last frame of the stop it is set
// exactly on the goal, and the next call, which finds it standing, returns its influence, lets
// the gate close and calls the handler.
VA(0x007defd0, 0x3de)
void t_play_combat_walk::on_idle()
{
	unsigned long  now = get_time();
	unsigned long  time = get_next_time() - get_delay();
	t_battlefield& battlefield = m_battlefield;

	while (elapsed_time(now, time) >= 0)
	{
		t_combat_actor_action_id action = m_creature.get_current_action();

		time += get_delay();
		set_next_time(time);
		if (m_path_index < 0)
		{
			if (action == k_combat_actor_action_wait || action == k_combat_actor_action_base_frame)
			{
				m_creature.set_influence();
				suspend_idle_processing();
				animation_ended();
				battlefield.check_gate_close();
				assert(m_sound == NULL);
				m_handler(m_creature);
				return;
			}
		}
		else
		{
			t_direction         direction = m_creature.get_current_direction();
			t_combat_path_point point;

			point = m_path[m_path_index];
			if (point.direction != direction)
			{
				m_battlefield.set_current_direction(m_creature, point.direction);
				m_cell_distance = k_step_distance;
				calculate_threshold(m_creature.get_current_action());
				return;
			}
			if (point.is_tower)
			{
				enter_tower();
				return;
			}
			m_remainder += m_step;

			int distance = m_remainder / m_threshold;

			m_remainder %= m_threshold;

			t_map_point_2d offset = get_direction_offset(direction) * distance;
			t_map_point_2d position = m_creature.get_position() + offset;

			m_cell_distance -= distance;
			while (m_cell_distance <= 0)
			{
				m_path_index--;
				m_cell_distance += k_step_distance;
				if (m_path_index < 0)
				{
					position = point;
					position <<= k_subcell_shift;
					break;
				}
				point = m_path[m_path_index];
				if (point.direction != direction)
				{
					position = point;
					position <<= k_subcell_shift;
					m_cell_distance = k_step_distance;
				}
			}
			m_battlefield.move_object(m_creature, position);
		}

		int frame = m_creature.get_current_frame_num();
		int frame_count = m_creature.get_frame_count();

		frame++;
		if (frame == frame_count && action == k_combat_actor_action_prewalk)
		{
			m_battlefield.set_current_action(m_creature, k_combat_actor_action_walk);
			if (m_walk_count == 0)
				calculate_threshold(k_combat_actor_action_postwalk);
			else
				calculate_threshold(k_combat_actor_action_walk);
			return;
		}
		if (frame == 1 && action == k_combat_actor_action_walk)
		{
			if (m_walk_count == 0)
			{
				m_battlefield.set_current_action(m_creature, k_combat_actor_action_postwalk);
				calculate_threshold(k_combat_actor_action_postwalk);
				return;
			}
			m_walk_count--;
		}
		if (frame == frame_count && action == k_combat_actor_action_postwalk)
		{
			t_map_point_2d position;

			end_move();
			position = m_path.front();
			position <<= k_subcell_shift;
			battlefield.move_object(m_creature, position);
			return;
		}
		if (frame == frame_count)
			frame = 0;
		battlefield.set_current_frame_num(m_creature, frame);
	}
}
