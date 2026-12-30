#include "precompiled.h"

#include "army_mover.h"

#include "adv_actor_model.h"
#include "adv_shipyard.h"
#include "adventure_ai.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "adventure_path_finder.h"
#include "adventure_sounds.h"
#include "angle.h"
#include "army.h"
#include "basic_dialog.h"
#include "external_string.h"
#include "game_time.h"
#include "hero.h"
#include "hero_keyword_replacer.h"
#include "main_window.h"
#include "map_rect_2d.h"
#include "options.h"
#include "player.h"
#include "profile.h"
#include "random_monster_experience.h"
#include "sound.h"
#include "sound_cache.h"
#include "sound_configurations.h"
#include "town.h"

int const k_step_distance = 32;          // from a square to the next one
int const k_diagonal_step_distance = 48; // the same if the direction has an odd number

VA(0x005437d0, 0x118)
t_army_mover::t_army_mover(t_adventure_map_window* window, t_army* army, bool only_today,
                           t_adventure_path_finder const* path_finder)
	: t_idle_processor_no_delay(0)
{
	initialize(window, army, only_today, path_finder, true);
}

VA(0x00543910, 0xca)
t_army_mover::t_army_mover()
	: t_idle_processor_no_delay(0)
{
}

static int compute_overall_distance(t_adventure_path const& path, int start)
{
	int distance = 0;

	for (int i = start; i < path.size(); i++)
	{
		if (path[i].direction & 1)
			distance += k_diagonal_step_distance;
		else
			distance += k_step_distance;
	}
	return distance;
}

VA(0x005439e0, 0xb1f)
void t_army_mover::initialize(t_adventure_map_window* window, t_army* army, bool only_today,
                              t_adventure_path_finder const* path_finder, bool find_path)
{
	m_window = window;
	m_army = army;
	m_in_event = false;
	m_is_multiple_turn_move = false;
	m_is_visible = false;
	m_movement_used = 0;
	m_has_trigger = false;
	m_leaves_boat = false;
	m_only_today = only_today;
	m_start = army->get_position();

	t_adventure_map& map = *army->get_map();

	if (find_path)
	{
		t_adventure_path  path = army->get_path();
		int               movement = army->get_movement();
		bool              is_boat = army->is_boat();
		bool              enemy_has_seen_army = false;
		t_creature_array* enemy = NULL;
		t_adv_map_point   guarded_point;
		t_player*         owner = army->get_owner();
		bool              is_computer = owner != NULL && owner->is_computer();
		bool              builds_ship = false;
		bool              stops_here = false;

		for (int i = path.size() - 1; i >= 0; i--)
		{
			t_adventure_path_point& point = path[i];

			// An enemy that the player did not see when the way was chosen. If the army can see it,
			// it stops in front of this cell. If one level of stealth is missing for that, or if
			// the enemy is neutral, the army stops on this cell.
			if (path_finder != NULL && point.enemy_near && point.enemy_distance > 0
			    && (!point.visible_enemy_near || point.enemy_direction != point.visible_enemy_direction
			        || point.enemy_distance != point.visible_enemy_distance))
			{
				enemy = find_enemy(map, *path_finder, point, *m_army, NULL);
				if (enemy != NULL)
				{
					int difference = enemy->get_stealth_level() - m_army->get_anti_stealth_level();

					if (difference <= 0)
						break;
					if (difference == 1 || enemy->get_owner_number() < 0)
						stops_here = true;
				}
			}
			if (path_finder != NULL && (point.visible_enemy_can_attack || enemy_has_seen_army))
			{
				if (enemy_has_seen_army)
				{
					if (point != guarded_point && point != enemy->get_position())
						break;
				}
				else
				{
					enemy = find_restrictive_enemy(map, *path_finder, point, *m_army, NULL);
					if (enemy != NULL)
						enemy_has_seen_army = true;
				}
				guarded_point = point + get_direction_offset(point.enemy_direction);
			}
			if (point.move_cost > movement && only_today)
			{
				m_actual_destination = point.previous;
				m_is_multiple_turn_move = true;
				break;
			}
			if (map.get_trigger_object(point.previous, point.direction, army) != NULL)
			{
				m_has_trigger = true;
				m_trigger_point = point;
			}
			if (is_boat)
			{
				if (!map.is_ocean(point))
				{
					m_leaves_boat = true;
					m_trigger_point = point;
					break;
				}
			}
			else if (is_computer && !m_has_trigger && map.is_ocean(point) && !m_is_multiple_turn_move)
			{
				t_adventure_tile const& tile = map[point];
				t_hero*                 caster = NULL;

				if (map.has_empty_boat(*m_army->get_owner()))
				{
					int best_points = 0;

					for (int j = 0; j < t_creature_array::k_size; j++)
					{
						t_hero* hero = (*m_army)[j].get_hero();

						if (hero != NULL && hero->can_cast(k_spell_summon_boat))
						{
							int points = hero->get_spell_points();

							if (caster == NULL || points > best_points)
							{
								caster = hero;
								best_points = points;
							}
						}
					}
				}
				if (caster != NULL)
					army->get_adventure_frame()->ai_cast_summon_boat(*m_army, *caster, point);
				else if (tile.ai_can_build_ship())
				{
					t_adventure_object& object = map.get_adv_object(tile.ai_get_shipyard_id());
					t_adv_shipyard*     shipyard = dynamic_cast<t_adv_shipyard*>(&object);
					t_adv_map_point     ship_point;

					if (shipyard != NULL)
						builds_ship = shipyard->find_new_ship_position(ship_point);
					else
					{
						t_town* town = object.get_town();

						if (town != NULL)
						{
							if (!town->has(k_building_shipyard))
							{
								if (town->has_built())
									break;
								town->buy_building(k_building_shipyard);
							}
							builds_ship = town->find_new_ship_position(ship_point, false);
						}
					}
					if (builds_ship)
					{
						t_army* ship = new t_army(army->get_creatures().get_leader().get_alignment());

						ship->set_owner(army->get_owner_number());
						ship->place(map, ship_point);
						owner->spend(army->get_ai()->get_boat_cost());
					}
				}
			}
			if (map[point].blocks_army(*army, map, point.on_bridge, k_path_search_move))
				break;
			if (point.enemy_near && point.enemy_distance == 0)
				break;
			m_path.push_back(point);
			if (m_has_trigger || builds_ship || stops_here)
				break;
		}
	}
	m_is_done = false;
	m_path_index = -1;
	m_distance = compute_overall_distance(m_path, 0);
	if (m_path.size() == 0)
	{
		m_square_distance = 0;
		m_half_distance = -1;
		m_distance = 0;
		m_steps_left = 0;
		m_scale = 1;
		m_step = t_screen_point(0, 0);
		m_offset = t_screen_point(0, 0);
		m_speed = 0;
		m_is_visible = !m_army->hidden_by_fog_of_war(map.get_local_player().get_team());
	}
	else
	{
		m_army->set_action(k_adv_actor_action_prewalk);
		start_new_square();
		prepare_move(0);
	}
	set_next_time(get_time());
}

VA(0x00544500, 0x128)
t_army_mover::~t_army_mover()
{
}

// Dead in retail (never called).
t_army* t_army_mover::get_army() const
{
	return m_army;
}

VA(0x00544630, 0xe4)
void t_army_mover::start_new_square()
{
	if (m_distance == 0)
		return;

	t_adventure_map& map = *m_army->get_map();

	m_path_index++;
	assert(m_path_index < m_path.size());

	t_adventure_path_point const& point = m_path[m_path_index];

	m_is_visible = !m_army->hidden_by_fog_of_war(map.get_local_player().get_team());
	if (point.direction & 1)
		m_square_distance = k_diagonal_step_distance;
	else
		m_square_distance = k_step_distance;
	m_distance -= m_square_distance;
	m_half_distance = m_square_distance >> 1;
	m_army->turn_to(point.direction);
}

// Shares the rest of the way among the animations: the end of the prewalk, a whole number of walks
// and the postwalk. Each has a length in the model; the steps are stretched so that the way ends
// with the last picture. Then the next steps are counted, to the next square or to the end of the
// animation. Until then the distances are kept as multiples of m_scale, so that no step rounds.
//
// A way of 80 with the lengths 16, 32 and 16. One walk fits between the other two, and the 64 that
// the three have are stretched to 80:
//
//      model   0  prewalk  16       walk       48  postwalk  64
//              +-----------+--------------------+------------+
//      way     0           20                   60           80
VA(0x00544720, 0x463)
void t_army_mover::prepare_move(int frame)
{
	t_adventure_map&                    map = *m_army->get_map();
	t_screen_point                      start;
	t_screen_point                      end;
	int                                 distance = m_distance + m_square_distance;
	t_adv_actor_model const&            model = m_army->get_model();
	t_adv_actor_model_definition const& definition = model.get_definition();
	int                                 prewalk_length = 0;
	int                                 walk_length = definition.get_walk_length();
	int                                 postwalk_length = definition.get_postwalk_length();
	t_adv_actor_action_id               action = m_army->get_action();
	int                                 frame_count = m_army->get_frame_count();

	if (action == k_adv_actor_action_prewalk && frame < frame_count)
		prewalk_length = definition.get_prewalk_length() * (frame_count - frame) / frame_count;

	int walk_count;
	int walk_distance;
	int total;
	int length = 0;

	if (action == k_adv_actor_action_postwalk)
	{
		walk_count = 0;
		walk_distance = 0;
		total = postwalk_length * (frame_count - frame) / frame_count;
	}
	else
	{
		walk_distance = distance - postwalk_length - prewalk_length;
		if (action == k_adv_actor_action_walk)
			walk_distance += walk_length * frame / frame_count;
		walk_count = walk_distance / walk_length;
		if (walk_count < 0)
			walk_count = 0;
		walk_distance -= walk_count * walk_length;
		if ((prewalk_length + postwalk_length) * 2 < walk_distance)
			walk_count++;
		if (action == k_adv_actor_action_walk && frame != 0 && walk_count == 0)
			walk_count = 1;
		walk_distance = walk_count * walk_length;
		total = walk_distance + postwalk_length + prewalk_length;
		if (action == k_adv_actor_action_walk && frame != 0)
			total -= walk_length * frame / frame_count;
	}
	if (action == k_adv_actor_action_prewalk && frame < frame_count)
	{
		length = prewalk_length * distance / total;
		m_steps_left = frame_count - frame;
	}
	else if (walk_count > 0)
	{
		if (action == k_adv_actor_action_walk)
			walk_distance -= walk_length * frame / frame_count;
		else
		{
			m_army->set_action(k_adv_actor_action_walk);
			frame_count = m_army->get_frame_count();
			frame = 0;
		}
		length = walk_distance * distance / total;
		m_steps_left = walk_count * frame_count - frame;
	}
	else
	{
		if (action == k_adv_actor_action_postwalk)
			m_steps_left = frame_count - frame;
		else
		{
			m_army->set_action(k_adv_actor_action_postwalk);
			m_steps_left = m_army->get_frame_count();
		}
		length = m_square_distance;
		if (m_steps_left < 1)
			m_steps_left = 1;
	}

	assert(m_path_index < m_path.size());

	t_adventure_path_point const& point = m_path[m_path_index];

	start = get_screen_point(map, *m_army, m_army->get_position()) + m_army->get_frame_offset();
	end = get_screen_point(map, *m_army, point);
	m_step = end - start;
	m_speed = m_square_distance;
	if (length < 0)
		length = 0;
	if (length < m_speed)
	{
		if (length > 0)
		{
			m_speed = length;
			m_step = m_step * length / m_square_distance;
		}
	}
	else if (length > m_speed && m_speed > 0)
		m_steps_left = (m_steps_left * m_speed + length - 1) / length;
	assert(m_steps_left > 0);
	m_scale = m_steps_left;
	m_square_distance *= m_steps_left;
	m_half_distance *= m_steps_left;
	m_offset = m_army->get_frame_offset() * m_steps_left;

	unsigned long frame_delay = m_army->get_frame_delay();

	if (m_army->get_owner_number() != map.get_local_player_number())
		set_delay(frame_delay * 100 / get_enemy_animation_speed());
	else
		set_delay(frame_delay * 100 / get_army_animation_speed());
}

VA(0x00544b90, 0x3a)
void t_army_mover::expend_movement(int amount)
{
	int change = amount - m_movement_used;

	m_movement_used = amount;
	m_army->change_movement(-change);
}

VA(0x00544bd0, 0x9a)
void t_army_mover::activate_trigger()
{
	assert(m_has_trigger);
	if (m_army->get_map()->is_game_over())
		return;
	if (!m_army->is_on_map())
		return;
	m_army->get_map()->activate_trigger(m_army, m_trigger_point.previous, m_trigger_point.direction, m_window->get_frame());
}

VA(0x00544c70, 0x66)
void t_army_mover::on_idle()
{
	t_adventure_map& map = *m_army->get_map();

	if (map.get_current_player_number() != map.get_local_player_number() && !show_enemy_moves())
		m_is_visible = false;
	do
	{
		if (m_is_visible)
			do_movement();
		else
			do_hidden_move();
	} while (!m_is_visible && !m_is_done);
}

VA(0x00544ce0, 0x386)
void t_army_mover::finish_path()
{
#line 509
	PROFILE_BLOCK("finish_path");

	end_move();
	if (m_has_trigger || m_leaves_boat)
	{
		m_army->get_map()->record_look_trigger_event(m_army, m_trigger_point.direction);
		m_army->turn_to(m_trigger_point.direction);
		if (m_army->get_position() != m_trigger_point)
		{
			assert(m_army->get_position() == m_trigger_point.previous);
			expend_movement(m_trigger_point.move_cost);
		}
		paint_windows();
		if (m_has_trigger)
		{
			// Evidence: the debug build tests a bool of the first 0x80 bytes here. That it is this
			// one is our reading: end_move has just set it. m_leaves_boat can be true or false.
			assert(m_is_done);

#line 531
			PROFILE_BLOCK("Activate trigger");

			trigger_event();
			activate_trigger();
		}
		else
		{
			assert(m_army->is_boat());
			assert(m_leaves_boat);
			m_army->leave_boat(m_trigger_point);
			trigger_event();
		}
	}
	else
		trigger_event();
	on_end();
}

// Goes from square to square without a picture until the player can see the army or it has arrived.
VA(0x00545090, 0x4a1)
void t_army_mover::do_hidden_move()
{
	if (m_is_visible)
		return;
	if (m_path.size() == 0)
	{
		finish_path();
		return;
	}

	t_adventure_map& map = *m_army->get_map();
	t_player&        player = map.get_local_player();
	int              team = player.get_team();

#line 565
	PROFILE_BLOCK("do_hidden_movement");

	while (!m_is_visible && !m_is_done)
	{
		t_adventure_path_point const& point = m_path[m_path_index];

		m_army->t_adventure_object::move(point);
		expend_movement(point.move_cost);
		mark_eluded_armies();
		if (m_path_index == m_path.size() - 1)
		{
			finish_path();
			return;
		}
		trigger_event();
		if (m_is_done)
			return;
		m_is_visible = !m_army->hidden_by_fog_of_war(team) && show_enemy_moves();
		if (m_is_visible)
			break;
		m_path_index++;

#line 585
		PROFILE_BLOCK("on_starting_new_square: hidden");

		on_starting_new_square();
	}
	if (m_is_done)
		return;
	m_army->set_action(k_adv_actor_action_walk);
	m_distance = compute_overall_distance(m_path, m_path_index + 1);
	start_new_square();
	prepare_move(0);
	set_next_time(get_time() + get_delay());
}

// Takes all the steps that are due: several at once if the last picture took too long.
VA(0x00545560, 0x53d)
void t_army_mover::do_movement()
{
	int                              frame = m_army->get_frame();
	int                              frame_count = m_army->get_frame_count();
	t_adv_actor_action_id            action = m_army->get_action();
	unsigned long                    time = get_time();
	unsigned long                    next_time = get_next_time() - get_delay();
	t_counted_ptr<t_army_mover>      self = this;
	t_counted_ptr<t_adventure_frame> adventure_frame = m_window->get_frame();
	bool                             new_square = false;

#line 612
	PROFILE_BLOCK("do_movement");

	while (m_steps_left > 0 && (!m_is_visible || elapsed_time(time, next_time) >= 0))
	{
		m_offset += m_step;
		m_square_distance -= m_speed;
		if (m_square_distance <= m_half_distance)
			enter_new_square();
		m_army->set_frame_offset(m_offset / m_scale);
		frame++;
		if (action == k_adv_actor_action_walk && frame == frame_count)
			frame = 0;
		if (frame < frame_count)
			m_army->set_frame(frame);
		m_steps_left--;
		if (m_is_visible)
			next_time += get_delay();
	}
	if (m_is_visible)
		set_next_time(next_time);
	if (m_steps_left == 0)
	{
		if ((action == k_adv_actor_action_postwalk || m_path.size() == 0) && m_distance + m_square_distance == 0)
		{
			finish_path();
			return;
		}
		if (m_square_distance == 0)
		{
			start_new_square();
			new_square = true;
			trigger_event();
			if (m_is_done)
				return;
		}
		else
		{
			m_square_distance /= m_scale;
			m_half_distance /= m_scale;
		}
		prepare_move(frame);
		if (new_square)
		{
#line 663
			PROFILE_BLOCK("on_starting_new_square");

			on_starting_new_square();
		}
	}
}

VA(0x00545ac0, 0x2bf)
void t_army_mover::play_walking_sound()
{
	t_creature_stack&     leader = m_army->get_creatures().get_leader();
	t_cached_ptr<t_sound> sound;
	t_adv_actor_action_id action = m_army->get_action();
	t_adv_map_point       position = m_army->get_creatures().get_position();

	if (m_army->is_boat())
	{
		DATA_AT(0x00a99f60)
		static t_sound_cache ship_sound("hero ship.walk");

		sound = ship_sound.get();
	}
	else
		sound = leader.get_sound(action);
	if (sound)
		m_sound = play_adventure_sound(*m_army, sound, position, get_sound_volume(), false);
}

// Halfway to the next square the army changes its cell. The picture goes on without a jump, for the
// offset is now counted from the new cell:
//
//      distance        48 or 32 ------------ half ---------------- 0
//      cell            |     the old one       |    the new one    |
//      offset          0 --------------> half  | - half ---------> 0
VA(0x00545d90, 0x2c0)
void t_army_mover::enter_new_square()
{
	assert(m_path_index < m_path.size());

	t_adventure_map&              map = *m_army->get_map();
	t_adventure_path_point const& point = m_path[m_path_index];
	t_screen_point                start;
	t_screen_point                end;

	m_half_distance = -m_scale;
	start = get_screen_point(map, *m_army, m_army->get_position());
	end = get_screen_point(map, *m_army, point);

	t_screen_point difference = end - start;

	m_offset -= difference * m_scale;
	m_army->t_adventure_object::move(point);
	expend_movement(point.move_cost);
	mark_eluded_armies();
	if (m_is_visible && !map.get_map_window()->is_visible(point))
		map.get_map_window()->center_view(point);
	if (!m_sound && m_is_visible)
		play_walking_sound();
	if (m_sound && m_is_visible)
	{
		t_level_map_point_2d const& position = m_army->get_creatures().get_position();

		if (m_sound)
			m_sound->set_position(position);
	}

	bool is_computer = false;

	if (m_army)
	{
		t_player* owner = m_army->get_owner();

		is_computer = owner != NULL && owner->is_computer();
	}
	if (m_is_visible && !is_computer)
		update_active_sounds(m_army->get_creatures().get_position(), map);
}

// Each hero who gets past the army unseen for the first time gets a quarter of the experience that
// it is worth, divided by the strength of the monsters at the difficulty of a human player.
VA(0x00546050, 0x29f)
void t_army_mover::mark_eluded_army(t_army const& army)
{
	double divisor = 4.0;

#line 758
	PROFILE_BLOCK("mark eluded armies");

	if (m_army->get_owner() != NULL && !m_army->get_owner()->is_computer())
		divisor = get_monster_difficulty(m_army->get_map()->get_player_difficulty()) * 4.0;
	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero* hero = (*m_army)[i].get_hero();

		if (hero == NULL || hero->is_dead())
			continue;
		if (!hero->mark_eluded(army))
			continue;

		int experience = army.get_experience_value() / divisor + 0.5;

		hero->add_experience(experience);

		int index;

		for (index = 0; index < m_stealth_experience.size(); index++)
			if (hero == m_stealth_experience[index].hero)
				break;
		if (index == m_stealth_experience.size())
		{
			t_stealth_experience entry;

			entry.hero = hero;
			entry.experience = 0;
			m_stealth_experience.push_back(entry);
		}
		m_stealth_experience[index].experience += experience;
	}
}

// Retail bug: the squares two rows below and two columns to the right of the army are left out.
VA(0x00546300, 0x1fc)
void t_army_mover::mark_eluded_armies()
{
	if (m_army->get_owner_number() < 0)
		return;
	if (m_army->get_living_hero_count() == 0)
		return;

	t_skill_mastery stealth = m_army->get_stealth_level();

	if (stealth < k_mastery_advanced)
		return;

	t_map_rect_2d    rect;
	t_adv_map_point  point = m_army->get_position();
	t_adventure_map& map = *m_army->get_map();

	rect.top_left.row = point.row - 2;
	rect.top_left.column = point.column - 2;
	rect.bottom_right.row = point.row + 2;
	rect.bottom_right.column = point.column + 2;

	for (point.row = rect.top(); point.row < rect.bottom(); point.row++)
		for (point.column = rect.left(); point.column < rect.right(); point.column++)
		{
			if (!map.is_valid(point))
				continue;

			t_adventure_tile const& tile = map[point];

			if (!tile.is_trigger(point.on_bridge))
				continue;

			int const* end = tile.triggers_end(point.on_bridge);

			for (int const* i = tile.triggers_begin(point.on_bridge); i != end; ++i)
			{
				t_adventure_object& object = map.get_adv_object(*i);
				t_army*             army = dynamic_cast<t_army*>(&object);

				if (army == NULL)
					continue;
				if (army->get_owner_number() >= 0)
					continue;
				if (army->get_anti_stealth_level() + 1 >= stealth)
					continue;
				mark_eluded_army(*army);
			}
		}
}

DATA_AT(0x00a99f18)
static t_external_string const k_text_stealth_use_singular("stealth_use_singular.misc");
DATA_AT(0x00a99f00)
static t_external_string const k_text_stealth_use_plural("stealth_use_plural.misc");

VA(0x00546720, 0x2aa)
void t_army_mover::report_stealth()
{
	if (m_stealth_experience.empty())
		return;
	if (m_army->is_local_human())
	{
		t_counted_ptr<t_basic_dialog> dialog;
		std::string                   text;
		t_hero_keyword_replacer       replacer;

		dialog = new t_basic_dialog(NULL);
		for (int i = 0; i < m_stealth_experience.size(); i++)
		{
			dialog->add_experience(m_stealth_experience[i].experience, m_stealth_experience[i].hero);
			replacer.add_hero(m_stealth_experience[i].hero);
		}
		if (m_stealth_experience.size() == 1)
			text = replacer(k_text_stealth_use_singular);
		else
			text = replacer(k_text_stealth_use_plural);
		dialog->set_text(text);
		dialog->add_ok_button();
		dialog->open();
		dialog->run_modal();
	}
	m_army->check_hero_levels(true);
	m_stealth_experience.clear();
}

VA(0x005469d0, 0x23c)
void t_army_mover::end_move()
{
	if (m_is_done)
		return;

#line 894
	PROFILE_BLOCK("end_move");

	m_army->get_map()->record_mover_event(m_army, m_path, m_only_today, m_start);
	m_is_done = true;
	suspend_idle_processing();
	m_window->get_frame()->reset_pathfinder();
	m_army->set_action(k_adv_actor_action_wait);
	m_army->set_frame_offset(t_screen_point(0, 0));
	paint_windows();
	m_window->clear_enemy_attack();
	m_window->halt_movement();
	if (m_sound != NULL)
	{
		m_sound->get_sound_ptr()->stop(true);
		m_sound = NULL;
	}
	report_stealth();
}

VA(0x00546c20, 0x129)
void t_army_mover::cancel_move()
{
	if (m_is_done)
		return;

	t_counted_ptr<t_army_mover>      self = this;
	t_counted_ptr<t_adventure_frame> frame = m_window->get_frame();

	end_move();
	trigger_event();
	if (m_has_trigger && m_army->get_position() == m_trigger_point)
		activate_trigger();
	on_end();
}

VA(0x00546d50, 0x12b)
void t_army_mover::on_end()
{
	if (m_army->get_map()->is_game_over())
		return;

	t_player*        owner = m_army->get_owner();
	t_adventure_map& map = *m_army->get_map();

	if (owner != NULL && &map.get_current_player() == owner && !owner->is_computer() && owner->is_eliminated())
	{
		m_army->get_adventure_frame()->force_end_turn();
		return;
	}
	if (!m_in_event)
		m_window->check_enemy_attack(m_army, t_handler());
}

VA(0x00546e80, 0x11c)
void t_army_mover::trigger_event()
{
	t_counted_ptr<t_army_mover> self = this;
	bool                        was_done = m_is_done;

	if (m_in_event)
		return;

	t_adventure_map& map = *m_army->get_map();

	if (map.is_game_over())
		return;
	m_in_event = true;
	m_army->trigger_events();
	m_in_event = false;
	if (!m_is_done)
		map.clear_selection();
	if (m_is_done && !was_done)
		on_end();
}

VA(0x00546fa0, 0x4)
bool t_army_mover::is_done() const
{
	return m_is_done;
}

VA(0x00546fb0, 0x4)
bool t_army_mover::is_multiple_turn_move() const
{
	return m_is_multiple_turn_move;
}

VA(0x00546fc0, 0x4)
t_adv_map_point const& t_army_mover::get_actual_destination() const
{
	return m_actual_destination;
}

void t_army_mover::on_starting_new_square()
{
}

VA(0x00546fd0, 0xb0)
void t_army_mover::pause()
{
	suspend_idle_processing();
	if (m_sound != NULL && m_sound->get_sound_ptr() != NULL)
		m_sound->get_sound_ptr()->stop(true);
}

VA(0x00547080, 0x18)
void t_army_mover::unpause()
{
	resume_idle_processing();
	if (m_is_visible)
		play_walking_sound();
}

VA(0x005470a0, 0x2b)
t_enemy_army_mover::t_enemy_army_mover(t_adventure_map_window* window, t_army* army)
	: t_army_mover(window, army, false, NULL)
{
}

VA(0x005470f0, 0x138)
t_enemy_army_mover::~t_enemy_army_mover()
{
}

void t_enemy_army_mover::expend_movement(int amount)
{
}

// Evidence: folded with the ordinary functions at 0x0040f600, so this one is no inline function.
void t_enemy_army_mover::mark_eluded_armies()
{
}

// The army turns to the southwest or the southeast, whichever needs fewer steps
// of an eighth of a turn.
//
// Retail bug: beyond half a turn the number is 4 - n where 8 - n is meant. It is negative, so an
// army that looks to the southeast is turned to the southwest.
//
// The steps as the game counts them:
//
//      looks to          NE   E  SE   S  SW   W  NW   N
//      to the southwest   4  -1  -2  -3   0   1   2   3
//      to the southeast  -2  -3   0   1   2   3   4  -1
//      turns to          SE  SE  SW  SW  SW  SW  SW  SE
VA(0x00547230, 0x90)
void t_enemy_army_mover::on_end()
{
	if (m_army->get_map()->is_game_over())
		return;

	t_direction direction = m_army->get_direction();
	int         southwest_turn = (direction - k_direction_southwest) & (k_direction_count - 1);

	if (southwest_turn > k_direction_count / 2)
		southwest_turn = k_direction_count / 2 - southwest_turn;

	int southeast_turn = (direction - k_direction_southeast) & (k_direction_count - 1);

	if (southeast_turn > k_direction_count / 2)
		southeast_turn = k_direction_count / 2 - southeast_turn;
	if (southeast_turn < southwest_turn)
		direction = k_direction_southeast;
	else
		direction = k_direction_southwest;
	m_army->set_direction(direction);
}

VA(0x005472c0, 0xa1)
t_enemy_army_attack::t_enemy_army_attack(t_adventure_map_window* window, t_army* army, t_army* target)
	: t_enemy_army_mover(window, army)
{
	m_target = target;
}

VA(0x00547390, 0x13f)
t_enemy_army_attack::~t_enemy_army_attack()
{
}

VA(0x005474d0, 0xd9)
void t_enemy_army_attack::activate_trigger()
{
	if (m_in_event)
		return;
	m_in_event = true;

	int         angle = get_angle(m_target->get_position(), m_army->get_position());
	t_direction direction = get_direction(angle);

	m_army->touch_armies(m_target, m_army->get_position(), direction, m_window->get_frame(), m_start);
	m_in_event = false;
}

VA(0x005475b0, 0xfc)
void t_enemy_army_attack::on_end()
{
	if (m_army->get_map()->is_game_over())
		return;
	if (!m_army->empty() && !m_army->is_graveyard())
	{
		if (m_army->get_position() != m_start)
			m_window->move_enemy_army(m_army, m_start);
	}
	else
		m_window->clear_enemy_attack();
}
