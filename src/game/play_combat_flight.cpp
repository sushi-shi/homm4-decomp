#include "precompiled.h"

#include <algorithm>

#include "play_combat_flight.h"

#include "angle.h"
#include "battlefield.h"
#include "battlefield_cell.h"
#include "combat_creature.h"
#include "combat_footprint.h"
#include "combat_object_model_cache.h"
#include "format_string.h"
#include "options.h"
#include "sound.h"
#include "stationary_combat_object.h"

VA(0x007dd400, 0x281)
t_play_combat_flight::t_play_combat_flight(t_combat_creature& creature, t_map_point_3d const& end,
                                           t_handler_1<t_combat_creature&> handler)
	: t_counted_idle_processor(k_minimum_idle_delay), t_counted_animation(creature.get_battlefield()), m_creature(creature), m_handler(handler),
	  m_end(end)
{
	t_battlefield& battlefield = m_battlefield;
	int            angle = get_angle(creature.get_position(), m_end);
	t_direction    direction = get_direction(angle);

	if (m_creature.has_action(k_combat_actor_action_base_frame))
		battlefield.set_current_direction_and_action(m_creature, direction, k_combat_actor_action_base_frame, 0);
	else
		battlefield.set_current_direction_and_action(m_creature, direction, k_combat_actor_action_wait, 0);
	battlefield.preload(m_creature, k_combat_actor_action_prewalk, direction);
	battlefield.preload(m_creature, k_combat_actor_action_walk, direction);
	battlefield.preload(m_creature, k_combat_actor_action_postwalk, direction);
	m_sound = m_creature.play_sound(k_combat_actor_action_walk, true);
	m_creature.clear_influence();
	set_delay(100000 / (m_creature.get_frames_per_second() * get_combat_animation_speed()));
}

VA(0x007dd6b0, 0x148)
t_play_combat_flight::~t_play_combat_flight()
{
}

VA(0x007dd800, 0xc2)
t_map_point_3d t_play_combat_flight::advance()
{
	t_map_point_3d result(0, 0, 0);

	m_remainder += m_distance;
	if (m_remainder.column >= m_steps)
	{
		result.column = m_sign.column * m_remainder.column / m_steps;
		m_remainder.column %= m_steps;
	}
	if (m_remainder.row >= m_steps)
	{
		result.row = m_sign.row * m_remainder.row / m_steps;
		m_remainder.row %= m_steps;
	}
	if (m_remainder.height >= m_steps)
	{
		result.height = m_sign.height * m_remainder.height / m_steps;
		m_remainder.height %= m_steps;
	}
	return result;
}

// Moves the flying creature one frame for every delay that has passed. While the creature still
// stands, a step either ends the flight, if it is at the goal (its influence returns, the gate
// may close, it goes into a tower that stands there, and the handler is called), or starts the
// take-off towards the first waypoint; a creature without the ability to fly then gets a
// separate shadow on the ground, "flight." and the size of its footprint, in place of its own.
// In the air the walk animation repeats and the other two hold their last frame; when the
// frames of a stretch are used up the next waypoint is taken, or at the goal the creature
// stands again, the separate shadow goes and the sound stops.
VA(0x007dd8d0, 0x582)
void t_play_combat_flight::on_idle()
{
	unsigned long  now = get_time();
	unsigned long  time = get_next_time() - get_delay();
	t_battlefield& battlefield = m_battlefield;

	while (elapsed_time(now, time) >= 0)
	{
		t_combat_actor_action_id action = m_creature.get_current_action();
		int                      frame = m_creature.get_current_frame_num();
		int                      frame_count = m_creature.get_frame_count();
		t_map_point_3d           position = m_creature.get_position();

		time += get_delay();
		set_next_time(time);
		if (action == k_combat_actor_action_wait || action == k_combat_actor_action_base_frame)
		{
			if (position == m_end)
			{
				m_creature.set_shadow_displacement(0, battlefield);
				m_creature.set_influence();
				suspend_idle_processing();
				animation_ended();
				battlefield.check_gate_close();
				if (battlefield.get_tower(position >> k_subcell_shift, m_creature.get_footprint()) != NULL)
					m_creature.place_in_tower();
				assert(m_sound == NULL);
				m_handler(m_creature);
				return;
			}
			battlefield.set_current_action(m_creature, k_combat_actor_action_prewalk);
			compute_next_waypoint();
			compute_distances(0);
			if (!m_creature.has_ability(k_ability_flying))
			{
				std::string                 name;
				t_combat_object_model_cache cache;

				name = "flight.";
				name += format_string("%i", m_creature.get_footprint_size());
				cache = get_combat_object_model_cache(name, m_battlefield.get_model_scale());
				m_creature.enable_shadow(false);
				m_shadow = new t_stationary_combat_object(battlefield, cache, false);
				battlefield.place_object(m_shadow, m_creature.get_position() + t_map_point_2d(1, 1));
			}
			return;
		}
		position += advance();
		m_battlefield.move_object(m_creature, position);
		if (m_shadow != NULL)
		{
			t_map_point_3d shadow_position = m_creature.get_footprint_center() + t_map_point_2d(2, 2);

			battlefield.move_object(*m_shadow, shadow_position);
		}
		m_frames_left--;
		frame++;
		if (action == k_combat_actor_action_walk && frame == frame_count)
			frame = 0;
		if (frame < frame_count)
			battlefield.set_current_frame_num(m_creature, frame);
		if (m_frames_left == 0)
		{
			assert(position == m_waypoint);
			if (position == m_end)
			{
				if (m_creature.has_action(k_combat_actor_action_base_frame))
					battlefield.set_current_action(m_creature, k_combat_actor_action_base_frame);
				else
					battlefield.set_current_action(m_creature, k_combat_actor_action_wait);
				if (m_shadow != NULL)
					battlefield.remove_object(m_shadow);
				m_creature.enable_shadow(true);
				if (m_sound != NULL)
				{
					m_sound->stop(true);
					m_sound = NULL;
				}
			}
			else
			{
				compute_next_waypoint();
				compute_distances(frame);
			}
			set_delay(100000 / (m_creature.get_frames_per_second() * get_combat_animation_speed()));
		}
	}
}

// The flight goes in straight legs, and the first one ends at m_waypoint. That is the goal, as long
// as neither the ground nor an object sticks out above the way there. Else it is the top of what
// asks for the steepest climb, for an object above the middle of the cells that it takes. Objects
// that the flight has passed do not count again.
//
//                           o m_waypoint
//                       .  +-+   .
//                   .      | |        .
//               .    +-+   | |             .
//     start o        | |   | |                  o m_end
VA(0x007dde60, 0x437)
void t_play_combat_flight::compute_next_waypoint()
{
	t_map_point_3d              point;
	std::vector<t_map_point_3d> points;
	t_map_point_3d              start(0, 0, 0);
	t_abstract_combat_object*   obstacle = NULL;
	int                         waypoint_step = 0;
	int                         first_step;
	t_map_point_3d              waypoint; // Dead in retail (never read)
	t_map_point_3d              position = m_creature.get_position();

	start = position;
	m_distance = m_end - position;
	m_sign = sign_of(m_distance);
	m_distance = abs(m_distance);
	m_steps = m_distance.column;
	if (m_steps < m_distance.row)
		m_steps = m_distance.row;

	int step_count = m_steps >> k_subcell_shift;

	waypoint_step = step_count;
	m_waypoint = m_end;
	m_distance <<= k_subcell_shift;
	points.push_back(position);
	m_obstacle = NULL;
	for (int i = 0; i < step_count; i++)
	{
		position += advance();
		points.push_back(position);

		int height = m_battlefield.compute_terrain_height_under_object(m_creature, position);

		if (height > position.height) // the ground is in the way
		{
			m_distance.height = (height - start.height) * m_steps / (i + 1);
			m_sign.height = sign_of(m_distance.height);
			m_distance.height = abs(m_distance.height);
			position.height = height;
			waypoint_step = i + 1;
			m_waypoint = position;
			m_obstacle = NULL;
		}

		t_abstract_combat_object* tallest = get_tallest_object(position >> k_subcell_shift);

		if (tallest != obstacle || i + 1 == step_count)
		{
			std::list<t_counted_ptr<t_abstract_combat_object> >::const_iterator iterator = m_passed_obstacles.begin();
			std::list<t_counted_ptr<t_abstract_combat_object> >::const_iterator end = m_passed_obstacles.end();

			for (; iterator != end; iterator++)
			{
				if (obstacle == *iterator)
					break;
			}
			if (obstacle != NULL && iterator == end)
			{
				int middle;

				if (tallest != obstacle)
					middle = (i + first_step) >> 1;
				else
					middle = (i + 1 + first_step) >> 1;

				point = points[middle];

				int top = obstacle->get_position().height + obstacle->get_height();
				int rise = top - start.height;

				if (rise * waypoint_step / middle + start.height > m_waypoint.height)
				{
					m_distance.height = (top - start.height) * m_steps / middle;
					position.height = (top - start.height) * m_steps / middle * (i + 1) / m_steps + start.height;
					point.height = top;
					m_sign.height = sign_of(m_distance.height);
					m_distance.height = abs(m_distance.height);
					m_waypoint = point;
					waypoint_step = middle;
					m_obstacle = obstacle;
				}
			}
			obstacle = tallest;
			first_step = i + 1;
		}
	}
}

// Plans the frames up to the next waypoint. A flight is the take-off, whole turns of the walk
// animation and the landing, each of which covers a fixed distance; the number of turns is what
// fits into the rest of the way, one more if what is left over is more than twice take-off and
// landing together, and the distances are then scaled to the real length. Under the Flight
// spell a turn covers at least 80. If the part the present animation covers ends before the
// waypoint, the waypoint is pulled back to there; if it would pass a waypoint that is not the
// goal, the frames are cut in proportion, and the obstacle of that waypoint counts as passed.
VA(0x007de2a0, 0x4c8)
void t_play_combat_flight::compute_distances(int frame)
{
	int                      prewalk_distance = 0;
	int                      total_distance = 0;
	int                      walk_distance = m_creature.get_walk_distance();
	t_combat_actor_action_id action = m_creature.get_current_action();
	int                      frame_count = m_creature.get_frame_count();

	if (m_creature.is_active(k_spell_flight) && walk_distance < 80)
		walk_distance = 80;
	m_distance = m_end - m_creature.get_position();

	total_distance = sqrt(m_distance.row * m_distance.row + m_distance.column * m_distance.column);

	m_distance = m_waypoint - m_creature.get_position();

	int waypoint_distance = sqrt(m_distance.row * m_distance.row + m_distance.column * m_distance.column);

	if (action == k_combat_actor_action_prewalk && frame < frame_count)
		prewalk_distance = (frame_count - frame) * m_creature.get_prewalk_distance() / frame_count;

	int postwalk_distance = m_creature.get_postwalk_distance();
	int walk_count;
	int animation_distance;
	int distance;

	if (action == k_combat_actor_action_postwalk)
	{
		walk_count = 0;
		postwalk_distance = postwalk_distance * (frame_count - frame) / frame_count;
		animation_distance = postwalk_distance;
	}
	else
	{
		int rest = total_distance - prewalk_distance - postwalk_distance;

		if (action == k_combat_actor_action_walk)
			rest += walk_distance * frame / frame_count;
		walk_count = rest / walk_distance;
		if (walk_count < 0)
			walk_count = 0;
		if ((prewalk_distance + postwalk_distance) * 2 < rest - walk_count * walk_distance)
			walk_count++;
		animation_distance = prewalk_distance + walk_count * walk_distance + postwalk_distance;
		if (action == k_combat_actor_action_walk && walk_count > 0)
			animation_distance -= walk_distance * frame / frame_count;
	}
	if (action == k_combat_actor_action_prewalk && frame < frame_count)
	{
		distance = prewalk_distance * total_distance / animation_distance;
		m_frames_left = frame_count - frame;
	}
	else if (walk_count > 0)
	{
		distance = walk_count * walk_distance;
		if (action == k_combat_actor_action_walk)
			distance -= walk_distance * frame / frame_count;
		else
		{
			m_battlefield.set_current_action(m_creature, k_combat_actor_action_walk);
			frame_count = m_creature.get_frame_count();
			frame = 0;
		}
		distance = distance * total_distance / animation_distance;
		m_frames_left = walk_count * frame_count - frame;
	}
	else
	{
		if (action == k_combat_actor_action_postwalk)
			m_frames_left = frame_count - frame;
		else
		{
			m_battlefield.set_current_action(m_creature, k_combat_actor_action_postwalk);
			m_frames_left = m_creature.get_frame_count();
		}
		distance = postwalk_distance;
		if (m_waypoint == m_end)
			distance = waypoint_distance;
		if (m_frames_left < 1)
			m_frames_left = 1;
	}
	if (distance < 0)
		distance = 0;
	if (distance < waypoint_distance)
	{
		if (distance > 0)
			m_distance = m_distance * distance / waypoint_distance;
		m_waypoint = m_distance + m_creature.get_position();
	}
	else
	{
		if (m_obstacle != NULL)
			m_passed_obstacles.push_back(m_obstacle);
		if (m_waypoint != m_end && distance > waypoint_distance)
			m_frames_left = (m_frames_left * waypoint_distance + distance - 1) / distance;
	}
	m_steps = m_frames_left;
	m_sign = sign_of(m_distance);
	m_distance = abs(m_distance);
	set_delay(100000 / (m_creature.get_frames_per_second() * get_combat_animation_speed()));
	m_remainder = t_map_point_3d(0, 0, 0);
}

VA(0x007de770, 0xf9)
t_abstract_combat_object* t_play_combat_flight::get_tallest_object(t_map_point_2d const& position) const
{
	t_combat_footprint const& footprint = m_creature.get_footprint();
	int                       size = footprint.get_size();
	t_map_point_2d            offset;
	t_map_point_2d            point;
	bool const*               covered = footprint.get();
	t_abstract_combat_object* result = NULL;
	int                       result_height;
	int                       height = 0;

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*covered++)
				continue;

			point = position + offset;
			assert(m_battlefield.is_valid(point));

			t_battlefield_cell const&            cell = m_battlefield.get_cell(point);
			t_combat_object_list::const_iterator iterator = cell.get_objects().begin();
			t_combat_object_list::const_iterator end = cell.get_objects().end();

			for (; iterator != end; iterator++)
			{
				if (iterator->get() == &m_creature)
					continue;
				if ((*iterator)->is_underlay())
					continue;
				assert(iterator->get() != m_shadow);

				height = (*iterator)->get_position().height + (*iterator)->get_height();
				if (result != NULL && height < result_height)
					continue;
				result = *iterator;
				result_height = height;
			}
		}
	}
	return result;
}
