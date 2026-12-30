#include "precompiled.h"

#include "adventure_map.h"

#include <string.h>

#include <algorithm>
#include <list>

#include "abstract_script_action.h"
#include "adv_object_type.h"
#include "adv_ferry.h"
#include "adv_magi_eye.h"
#include "adv_object_strings.h"
#include "adv_obelisk.h"
#include "adv_shipyard.h"
#include "adv_subterranean_gate.h"
#include "adv_teleporter_exit.h"
#include "adv_whirlpool.h"
#include "adventure_ai.h"
#include "adventure_enemy_marker.h"
#include "adventure_events_create_caravan.h"
#include "adventure_events_destroy_caravan.h"
#include "adventure_events_look_trigger.h"
#include "adventure_events_mover.h"
#include "adventure_events_place.h"
#include "adventure_events_remove.h"
#include "adventure_events_set_action.h"
#include "adventure_events_set_owner.h"
#include "adventure_events_spells_effect.h"
#include "adventure_events_teleport.h"
#include "adventure_events_update.h"
#include "adventure_events_update_caravan.h"
#include "adventure_events_visiblity.h"
#include "adventure_frame.h"
#include "adventure_map_window.h"
#include "adventure_object.h"
#include "adventure_object_memory_cache.h"
#include "adventure_path.h"
#include "adventure_path_finder.h"
#include "army.h"
#include "artifact_properties.h"
#include "artifact_props.h"
#include "caravan.h"
#include "caravan_memory_cache.h"
#include "carryover_data.h"
#include "compressed_filter.h"
#include "creature.h"
#include "creature_traits.h"
#include "dialog_password.h"
#include "direction.h"
#include "enum_operators.h"
#include "expansion_version.h"
#include "external_string.h"
#include "flag_guard.h"
#include "footprint.h"
#include "function_handler.h"
#include "gateway.h"
#include "global_event.h"
#include "hero.h"
#include "hero_portrait.h"
#include "map_header.h"
#include "map_rect_2d.h"
#include "map_renderer.h"
#include "map_segment_overlay.h"
#include "memory_buffer.h"
#include "mini_map_renderer.h"
#include "music.h"
#include "network_manager.h"
#include "network_message.h"
#include "network_message_processor.h"
#include "network_player_map.h"
#include "new_map_options_dialog.h"
#include "object_registration.h"
#include "ownable_garrisonable_adv_object.h"
#include "owned_adv_object.h"
#include "owned_ptr.h"
#include "password_challenge_listener.h"
#include "path_arrow.h"
#include "player.h"
#include "player_setup.h"
#include "progress_handler.h"
#include "random.h"
#include "random_names.h"
#include "saved_combat.h"
#include "script_context.h"
#include "script_targeting.h"
#include "selection_marker.h"
#include "spell_properties.h"
#include "stationary_adventure_object.h"
#include "shroud_transition_map.h"
#include "simple_dialog.h"
#include "square.h"
#include "static_vector.h"
#include "streambuf_bitset.h"
#include "streambuf_operators.h"
#include "string_insensitive_compare.h"
#include "string_vector.h"
#include "tile_visibility_data.h"
#include "town.h"
#include "transition_calculator.h"
#include "visibility_point.h"

t_external_string const k_text_password_incorrect("password_incorrect_message");

namespace
{
	i32 const k_gateway_type_count = 6;

	// For what is not there.
	i32 const k_no_saved_game_version = -1; // a new map
	i32 const k_no_victory_timer = -1;      // no team has all towns

	i32 const k_map_progress = 500000; // each of the big parts of the map counts as much as this many bytes
	i32 const k_object_progress = 50000; // the same for all objects of a saved game
	i32 const k_progress_per_object = 10;

	// To the tile that counts a lower edge of this one: [0] the lower right, [1] the lower left.
	t_map_point_2d const k_edge_offset[2] = { t_map_point_2d(0, 1), t_map_point_2d(1, 0) };

	struct t_object_position
	{
		t_object_position(t_adventure_object* new_object, t_level_map_point_2d const& new_position)
		{
			object = new_object;
			position = new_position;
		}

		t_counted_ptr<t_adventure_object> object;
		t_level_map_point_2d              position;
	};

	typedef std::list<t_object_position> t_object_position_list;

	i32 get_tile_version_from_map_version(i32 version)
	{
		if (version >= k_map_version_with_anti_stealth)
			return k_tile_version_with_anti_stealth;
		if (version >= k_map_version_with_tile_visibility)
			return k_tile_version_with_visibility;
		if (version >= k_map_version_with_new_terrain_types)
			return k_tile_version_with_new_terrain_types;
		if (version >= k_map_version_with_rock_terrain)
			return k_tile_version_with_rock_terrain;
		return k_original_tile_version;
	}

	i32 get_tile_version_from_saved_game_version(i32 version)
	{
		if (version >= k_saved_game_version_with_anti_stealth)
			return k_tile_version_with_anti_stealth;
		if (version >= k_saved_game_version_with_tile_visibility)
			return k_tile_version_with_visibility;
		if (version >= k_saved_game_version_with_new_terrain_types)
			return k_tile_version_with_new_terrain_types;
		if (version >= k_saved_game_version_with_rock_terrain)
			return k_tile_version_with_rock_terrain;
		return k_original_tile_version;
	}

	// Unreachable: the game refuses saved games from before version 12. This is for those in which
	// the events had no version of their own yet.
	bool read_old_timed_event(std::streambuf& stream, i32 version, t_global_timed_event& event)
	{
		i32  first_occurrence = get<u16>(stream);
		i32  recurrence_interval = get<u16>(stream);
		bool has_executed = false; // the events of the map do not have the flag

		if (version >= 1)
		{
			get<bool>(stream);
			has_executed = get<bool>(stream);
		}

		t_counted_ptr<t_abstract_script_action> script = t_abstract_script_action::reconstruct(stream, version);

		if (script.get() == NULL)
			return false;
		event.set_first_occurrence(first_occurrence);
		event.set_recurrence_interval(recurrence_interval);
		event.set_script(script);
		return true;
	}

	// The artifacts that a map is too old to know. Nobody has found them yet.
	void handle_used_artifacts(t_artifact_type artifact, bool& is_used)
	{
		is_used = false;
	}

	void handle_allowed_artifacts(t_artifact_type artifact, bool& is_allowed)
	{
		is_allowed = !is_cut(artifact) && allowed_by_default(artifact);
	}

	typedef t_vector_set<t_map_point_2d>     t_map_point_set;
	typedef t_vector_set<t_visibility_point> t_visibility_point_set;

	// The points whose visibility differs from that on the map.
	t_map_point_set build_visibility_difference_set(t_adventure_map const& map, i32 team, i32 level,
                                                 t_visibility_point_set const& points)
	{
		t_map_point_set                        result;
		t_visibility_point_set::const_iterator end = points.end();
		t_visibility_point_set::const_iterator i = points.begin();

		for (; i != end; i++)
		{
			assert(map.is_valid(*i));

			t_adventure_tile const& tile = map.get_adv_tile(t_level_map_point_2d(*i, level));

			if (i->get_visibility() != tile.get_visibility(team))
				result.insert(*i);
		}
		return result;
	}

	// The points and all cells next to them.
	t_map_point_set build_transition_test_set(t_adventure_map const& map, t_map_point_set const& points)
	{
		t_map_point_set                 result = points;
		t_map_point_set::const_iterator end = points.end();
		t_map_point_set::const_iterator i = points.begin();

		for (; i != end; i++)
		{
			t_map_point_2d const& point = *i;

			assert(map.is_valid(point));
			for (t_direction direction = t_direction(0); direction < k_direction_count; enum_incr(direction))
			{
				t_map_point_2d neighbor = point + get_direction_offset(direction);

				if (map.is_valid(neighbor))
					result.insert(neighbor);
			}
		}
		return result;
	}

	// Those that a creature dwelling on the water, and an army there, may be replaced by.
	std::bitset<k_creature_count> const& get_respawn_as_water_creature()
	{
		static std::bitset<k_creature_count> result;
		static bool                          is_initialized = false;

		if (!is_initialized)
		{
			is_initialized = true;
			result.reset();
			result.set(k_creature_sea_monster);
			result.set(k_creature_pirate);
			result.set(k_creature_water_elemental);
			result.set(k_creature_mermaid);
		}
		return result;
	}

	std::bitset<k_creature_count> const& get_respawn_as_land_creature()
	{
		static std::bitset<k_creature_count> result;
		static bool                          is_initialized = false;

		if (!is_initialized)
		{
			is_initialized = true;
			result = ~get_respawn_as_water_creature();
			result.set(k_creature_water_elemental);
		}
		return result;
	}

	void add_artifacts_to_carryover_data(t_creature const& creature, t_artifact_set const& allowed,
                                      t_player const& player, t_carryover_data& carryover_data)
	{
		t_player_color color = player.get_color();
		i32            count = creature.get_backpack_count();

		for (i32 i = 0; i < count; i++)
		{
			t_artifact const& artifact = creature.get_backpack_slot(i);

			if (allowed[artifact.get_icon()])
				carryover_data.add(artifact, color);
		}
	}

	// Leaves the hero only with the artifacts that go on to the next map.
	void strip_extra_artifacts(t_hero_carryover_data& hero, t_artifact_set const& allowed)
	{
		for (t_artifact_slot slot = t_artifact_slot(0); slot < k_artifact_slot_hero_count; enum_incr(slot))
		{
			t_artifact_type artifact = hero.get_artifact(slot).get_icon();

			if (artifact >= 0 && !allowed[artifact])
				hero.set_artifact(slot, t_artifact());
		}

		std::vector<t_artifact> new_backpack;

		if (allowed.any())
		{
			std::vector<t_artifact> const&          backpack = hero.get_backpack();
			std::vector<t_artifact>::const_iterator end = backpack.end();
			std::vector<t_artifact>::const_iterator i = backpack.begin();

			for (; i != end; i++)
			{
				t_artifact const& artifact = *i;

				if (allowed[artifact.get_icon()])
					new_backpack.push_back(artifact);
			}
		}
		hero.set_backpack(new_backpack);
	}

	void give_artifacts(t_creature_stack& stack, std::vector<t_carryover_artifact> const& artifacts, bool by_color,
                     t_player_color color)
	{
		std::vector<t_carryover_artifact>::const_iterator end = artifacts.end();
		std::vector<t_carryover_artifact>::const_iterator i = artifacts.begin();

		for (; i != end; i++)
		{
			if (!by_color || i->get_player_color() == color)
				stack.add(*i, true);
		}
	}

	i32 compute_power(t_hero const& hero)
	{
		i32 power = 0;

		for (t_skill_type skill = t_skill_type(0); skill < k_skill_type_count; enum_incr(skill))
			power += hero.get_skill(skill) + 1;
		return power;
	}

	typedef t_vector_set<t_creature_stack*> t_creature_stack_set;

	// The stacks of the player, and its heroes in the prisons of the towns.
	t_creature_stack_set build_creature_stack_set(t_adventure_map const& map, i32 player_number)
	{
		assert(player_number >= 0 && player_number < map.get_player_count());

		t_creature_stack_set result;

		map.get_player(player_number).build_creature_stack_set().swap(result);

		std::list<t_counted_ptr<t_town> >::const_iterator town = map.get_towns_begin();
		std::list<t_counted_ptr<t_town> >::const_iterator towns_end = map.get_towns_end();

		for (; town != towns_end; ++town)
		{
			std::vector<t_town_prisoner> const&          prisoners = (*town)->get_prisoner_list();
			std::vector<t_town_prisoner>::const_iterator end = prisoners.end();
			std::vector<t_town_prisoner>::const_iterator prisoner = prisoners.begin();

			for (; prisoner != end; prisoner++)
			{
				if (prisoner->player_number == player_number)
					result.insert(prisoner->hero);
			}
		}
		return result;
	}

	// Gives the artifacts of the map before to the best hero of each player, or
	// to its best creatures.
	//
	// by_color: each player gets those that its color had. Else the first human player gets all,
	// and if that one has neither hero nor creature, nobody gets them.
	void distribute_artifacts(t_carryover_data& carryover_data, t_adventure_map& map, bool by_color)
	{
		carryover_data.take_artifacts_from_heroes(map.get_carry_in_artifacts());

		std::vector<t_carryover_artifact> artifacts = carryover_data.retrieve_artifacts(map.get_carry_in_artifacts());

		if (artifacts.empty())
			return;

		bool is_done = false;

		for (i32 player_number = 0; player_number < map.get_player_count(); player_number++)
		{
			if (!by_color && is_done)
				break;

			t_player& player = map.get_player(player_number);

			if (!by_color && player.is_computer())
				continue;
			is_done = true;

			t_creature_stack_set const& stacks = build_creature_stack_set(map, player_number);

			if (stacks.empty())
				continue;

			t_hero*                              best_hero = NULL;
			i32                                  best_power = 0;
			t_creature_stack_set::const_iterator end = stacks.end();
			t_creature_stack_set::const_iterator stack = stacks.begin();

			for (; stack != end; stack++)
			{
				t_hero* hero = (*stack)->get_hero();

				if (hero == NULL)
					continue;

				i32 power = compute_power(*hero);

				if (best_hero == NULL || power > best_power)
				{
					best_hero = hero;
					best_power = power;
				}
			}
			if (best_hero != NULL)
			{
				give_artifacts(*best_hero, artifacts, by_color, player.get_color());
				continue;
			}

			t_creature_stack* best_creature = NULL;
			i32               best_value = 0;

			for (stack = stacks.begin(); stack != end; stack++)
			{
				t_creature* creature = (*stack)->get_creature();

				if (creature == NULL)
					continue;

				i32 value = creature->get_experience_value(k_whole_stack);

				if (best_creature == NULL || value > best_value)
				{
					best_creature = creature;
					best_value = value;
				}
			}
			if (best_creature != NULL)
				give_artifacts(*best_creature, artifacts, by_color, player.get_color());
		}
	}

	void mark_cell_as_impassable(t_adventure_map& map, t_adv_map_point point, t_adventure_tile& tile)
	{
		assert(&map[point] == &tile);

		for (i32 i = 0; i < 2; i++)
		{
			tile.change_edge_block_count(i == 1, point.on_bridge, 1);

			t_level_map_point_2d neighbor = point + k_edge_offset[i];

			if (map.is_valid(neighbor))
			{
				t_adventure_tile& neighbor_tile = map.get_adv_tile(neighbor);

				neighbor_tile.change_edge_block_count(i == 1, point.on_bridge, 1);
			}
		}
		if (!point.on_bridge)
			tile.increment_block();
		else
			assert(false);
	}

	void mark_lava_rivers(t_adventure_map& map)
	{
		t_adv_map_point point;

		point.on_bridge = false;
		for (point.level = 0; point.level < map.get_num_levels(); point.level++)
		{
			for (point.row = 0; point.row < map.get_size(); point.row++)
			{
				for (point.column = 0; point.column < map.get_size(); point.column++)
				{
					if (map.is_valid(point))
					{
						t_adventure_tile& tile = map.get_adv_tile(point);

						if (tile.get_terrain() == k_terrain_lava)
							mark_cell_as_impassable(map, point, tile);
					}
				}
			}
		}
	}
}

t_map_rect_2d get_visibility_rect(t_map_point_2d const& center, i32 scouting_range, i32 map_size)
{
	i32           double_size = 2 * scouting_range;
	t_map_rect_2d rect((center.row - double_size) / 2, (center.column - double_size) / 2,
                    (center.row + double_size + 1) / 2 + 1, (center.column + double_size + 1) / 2 + 1);
	t_map_rect_2d map_rect(0, 0, map_size, map_size);

	assert(intersect(rect, map_rect));
	return intersection(rect, map_rect);
}

bool t_adventure_tile::blocks_army(t_creature_array const& army, t_adventure_map const& map, bool on_bridge,
                                   t_path_search_type search_type) const
{
	if (search_type == k_path_search_value || search_type == k_path_search_danger
     || search_type == k_path_search_guard_danger)
	{
		if (!is_trigger(on_bridge) && is_blocked(on_bridge))
			return true;
	}
	else
	{
		if (is_blocked(on_bridge))
			return true;
		if (!is_trigger(on_bridge))
			return false;
	}

	for (i32 i = 0; i < m_triggers[on_bridge].size(); i++)
	{
		t_adventure_object const& object = map.get_adv_object(m_triggers[on_bridge][i]);

		if (object.blocks_army(army, search_type))
			return true;
	}
	return false;
}

t_adventure_map::t_adventure_map()
{
	initialize();
}

// Never read: guards_can_move. read_from_map and read set the member.
t_adventure_map::t_adventure_map(i32 size, i32 level_count, i32 terrain_random_seed, t_difficulty difficulty, i32 turn_duration,
                                 bool guards_can_move, i32 expansion)
{
	initialize();
	initialize(size, level_count, terrain_random_seed, difficulty, turn_duration, expansion);
}

t_adventure_map::~t_adventure_map()
{
	i32 id = m_first_object_id;

	while (id != k_no_object)
	{
		m_objects[id].object->on_adventure_map_destruction();
		id = m_objects[id].next;
	}

	for (std::vector<t_counted_ptr<t_player> >::iterator i = m_players.begin(); i != m_players.end(); i++)
		(*i)->clear_map();
}

void t_adventure_map::initialize()
{
	m_replay_object_caches = new t_adventure_object_cache_manager;
	m_replay_caravan_caches = new t_caravan_cache_manager;
	m_winning_team = k_no_team;
	m_victory_timer = k_no_victory_timer;
	m_cheater = false;
	m_is_replay_map = false;
	m_event_tick = 0;
	m_is_neutral_turn = false;
	m_danger_is_valid = false;
	memset(m_spell_counts, 0, sizeof(m_spell_counts));
	m_saved_game_version = k_no_saved_game_version;
	m_is_processing_new_day = false;
	m_turn_time = 0;
	m_password_protected = false;
	m_expansion = k_original_game;
	m_carry_out_data_stored = false;
}

float t_adventure_map::get_percent_explored(i32 team) const
{
	t_level_map_point_2d point;
	i32                  explored_count = 0;
	i32                  tile_count = 0;
	// Ours, not proven.
	float                percent;

	point.level = get_num_levels();
	while (point.level--)
	{
		point.row = get_size();
		while (point.row--)
		{
			point.column = m_tiles.get_row_end(point.row);
			while (point.column-- > m_tiles.get_row_start(point.row))
			{
				tile_count++;
				if (m_tiles.get(point).get_visibility(team) == k_tile_unexplored)
					continue;
				explored_count++;
			}
		}
	}
	return explored_count * 1.0f / tile_count;
}

void t_adventure_map::initialize(i32 size, i32 level_count, i32 terrain_random_seed, t_difficulty difficulty, i32 turn_duration,
                                 i32 expansion)
{
	t_params params;

	params.size = size;
	params.num_levels = level_count;
	params.terrain_random_seed = terrain_random_seed;
	init(params);

	m_tiles.initialize(size, level_count, k_adventure_tile_height, t_adventure_tile());
	m_map_window = NULL;
	m_first_object_id = k_no_object;
	m_last_object_id = k_no_object;
	m_first_free_node = 0;
	m_next_single_use_id = 0;
	m_recording_events = false;
	m_vertices.initialize(size, level_count, k_adventure_tile_height, t_adventure_tile_vertex());
	m_standard_victory_condition = true;
	m_game_over = false;
	m_next_caravan_id = 1;
	m_turn_duration = turn_duration;
	m_expansion = expansion;
	m_current_player_number = 0;
	m_local_player_number = 0;
	m_total_income = 0;
	m_towns.clear();
	m_next_month_creature = k_creature_peasant;
	for (t_obelisk_color color = k_obelisk_gold; color < k_obelisk_color_count; enum_incr(color))
	{
		m_obelisk_counts[color] = 0;
		set_obelisk_artifact_position(color, t_level_map_point_2d(-1, -1, 0));
	}
	m_player_difficulty = difficulty;
	m_ai.reset(new t_adventure_ai(*this));
	m_subterranean_gates.clear();
	m_ferry_group_numbers.clear();
	m_ferry_groups.clear();
	m_ferry_groups_valid = true;
	m_gateways.clear();
	m_gateways.resize(k_gateway_type_count);
	m_teleporter_exits.clear();
	m_teleporter_exits.resize(k_gateway_type_count);
	m_obelisk_completed.reset();
	m_obelisk_treasures_placed.reset();
	m_used_names.clear();
	m_artifact_importance.clear();
	m_parchment_importance.clear();
	m_scroll_importance.clear();
}

void t_adventure_map::add_respawn_point(t_respawn_point const& point)
{
	m_respawn_points.push_back(point);
}

std::list<t_counted_ptr<t_adventure_event_base> > const& t_adventure_map::get_events_list()
{
	return m_event_buffer;
}

t_adventure_ai const& t_adventure_map::get_ai() const
{
	return *m_ai;
}

t_adventure_ai& t_adventure_map::get_ai()
{
	return *m_ai;
}

void t_adventure_map::attach(t_adventure_map_window* window)
{
	m_map_window = window;
}

t_adventure_map_window* t_adventure_map::get_map_window() const
{
	return m_map_window;
}

t_abstract_adventure_tile const& t_adventure_map::get_tile(t_level_map_point_2d point) const
{
	return m_tiles.get(point);
}

t_abstract_adventure_tile& t_adventure_map::get_tile(t_level_map_point_2d point)
{
	return m_tiles.get(point);
}

t_abstract_adventure_tile_vertex const& t_adventure_map::get_tile_vertex(t_level_map_point_2d point) const
{
	return m_vertices.get(point);
}

t_abstract_adventure_tile_vertex& t_adventure_map::get_tile_vertex(t_level_map_point_2d point)
{
	return m_vertices.get(point);
}

t_quad<t_abstract_adventure_tile_vertex const&> t_adventure_map::get_tile_vertex_quad(t_level_map_point_2d point) const
{
	t_adventure_tile_vertex const& left = m_vertices.get(t_level_map_point_2d(point.row + 1, point.column, point.level));
	t_adventure_tile_vertex const& top = m_vertices.get(point);
	t_adventure_tile_vertex const& right = m_vertices.get(t_level_map_point_2d(point.row, point.column + 1, point.level));
	t_adventure_tile_vertex const& bottom = m_vertices.get(t_level_map_point_2d(point.row + 1, point.column + 1, point.level));

	return t_quad<t_abstract_adventure_tile_vertex const&>(left, top, right, bottom);
}

t_quad<t_abstract_adventure_tile_vertex&> t_adventure_map::get_tile_vertex_quad(t_level_map_point_2d point)
{
	t_adventure_tile_vertex& left = m_vertices.get(t_level_map_point_2d(point.row + 1, point.column, point.level));
	t_adventure_tile_vertex& top = m_vertices.get(point);
	t_adventure_tile_vertex& right = m_vertices.get(t_level_map_point_2d(point.row, point.column + 1, point.level));
	t_adventure_tile_vertex& bottom = m_vertices.get(t_level_map_point_2d(point.row + 1, point.column + 1, point.level));

	return t_quad<t_abstract_adventure_tile_vertex&>(left, top, right, bottom);
}

i32 t_adventure_map::place_object(t_adventure_object* object, t_adv_map_point point)
{
	i32 number = m_first_free_node;

	assert(number <= m_objects.size());
	if (number == m_objects.size())
	{
		m_objects.push_back(t_object_node());
		m_first_free_node++;
	}
	else
	{
		assert(m_objects[number].object == NULL);
		assert(m_objects[number].previous == k_no_object);
		m_first_free_node = m_objects[number].next;
	}

	m_objects[number].next = k_no_object;
	m_objects[number].previous = m_last_object_id;
	m_objects[number].object = object;
	if (m_first_object_id == k_no_object)
		m_first_object_id = number;
	if (m_last_object_id != k_no_object)
		m_objects[m_last_object_id].next = number;
	m_last_object_id = number;
	on_object_placed(number);
	t_map_renderer::on_adv_object_placed(*this, number);
	t_mini_map_renderer::on_adv_object_placed(*this, number);
	record_placement_event(object, point);

	assign_global_id(object, object->get_global_id());
	return number;
}

void t_adventure_map::remove_object(t_adventure_object* object)
{
	i32                  number = object->get_map_id();
	t_level_map_point_2d position = object->get_position();

	record_remove_event(object);

	u32 global_id = object->get_global_id();

	assign_global_id(NULL, global_id);
	assert(global_id != k_no_global_id);
	assert(m_global_ids[global_id].get() != object);
	on_removing_object(number);
	t_map_renderer::on_removing_adv_object(*this, number);
	t_mini_map_renderer::on_removing_adv_object(*this, number);

	t_object_node& node = m_objects[number];

	if (node.next == k_no_object)
		m_last_object_id = node.previous;
	else
		m_objects[node.next].previous = node.previous;
	if (node.previous == k_no_object)
		m_first_object_id = node.next;
	else
	{
		assert(m_objects[node.previous].object != NULL);
		m_objects[node.previous].next = node.next;
	}
	node.next = m_first_free_node;
	node.previous = k_no_object;
	m_first_free_node = number;
	t_map_renderer::on_adv_object_removed(*this, *object, position);
	object->on_removed();
	node.object = NULL;
}

void t_adventure_map::remove_object(u32 const& global_id)
{
	if (m_global_ids.find(global_id) == m_global_ids.end())
		return;
	m_global_ids[global_id]->destroy();
}

namespace
{
	// Reads the objects of a map with their places. A flag tells an army from an object that
	// stands, which is made from the name of its model; from version 14 the type follows the name
	// and must be the type of that model, or the map is refused. An army of a map before version
	// 5 is skipped, and before version 4 no object has data of its own.
	bool read_objects(std::streambuf& stream, t_object_position_list& objects, t_progress_handler* handler, i32 version)
	{
		i32                  count = get<u32>(stream);
		t_level_map_point_2d position;
		std::string          name;
		i32                  progress;

		handler->increment(4);
		if (count > 0)
			progress = k_map_progress / count;
		while (count-- != 0)
		{
			t_counted_ptr<t_adventure_object> object;

			position.row = get<u32>(stream);
			position.column = get<u32>(stream);
			position.level = get<u32>(stream);

			bool is_army = get<u8>(stream) != 0;

			handler->increment(progress);
			if (!is_army)
			{
				if (!read_string16(stream, name))
					return false;

				t_counted_ptr<t_stationary_adventure_object> stationary_object;

				stationary_object = create_adv_object(name);
				if (version >= k_map_version_with_qualified_object_type)
				{
					t_qualified_adv_object_type type;

					if (!read(stream, type))
						return false;
					if (stationary_object->get_type() != type)
						return false;
				}
				object = stationary_object.get();
			}
			else
			{
				if (version < k_map_version_with_army_data)
				{
					if (!read_string16(stream, name))
						return false;
					if (version >= k_map_version_with_object_data)
						get<u16>(stream);
					continue;
				}
				object = new t_army;
			}
			if (version >= k_map_version_with_object_data && !object->read_from_map(stream, handler))
				return false;
			objects.push_back(t_object_position(object.get(), position));
		}
		return true;
	}
}

void t_adventure_map::read_heights(std::streambuf& stream, t_progress_handler* handler)
{
	i32                         size = m_tiles.get_size();
	i32                         level_count = m_tiles.get_levels();
	t_isometric_vertex_map<i32> heights(size, level_count, k_adventure_tile_height, 0);
	t_level_map_point_2d        point;

	for (point.level = 0; point.level < level_count; point.level++)
	{
		for (point.row = 0; point.row < size + 1; point.row++)
		{
			i32 start = get_vertex_row_start(point.row);
			i32 end = get_vertex_row_end(point.row);

			for (point.column = start; point.column < end; point.column++)
				heights.get(point) = get<u8>(stream);
			handler->increment(end - start);
		}
	}
	apply_height_map(heights);

	t_level_map_point_2d vertex_point;

	for (vertex_point.level = 0; vertex_point.level < level_count; vertex_point.level++)
	{
		for (vertex_point.row = 0; vertex_point.row < size + 1; vertex_point.row++)
		{
			i32 start = get_vertex_row_start(vertex_point.row);
			i32 end = get_vertex_row_end(vertex_point.row);

			for (vertex_point.column = start; vertex_point.column < end; vertex_point.column++)
			{
				assert(m_vertices.is_valid(vertex_point));

				t_adventure_tile_vertex& vertex = m_vertices.get(vertex_point);

				vertex.set_bridge_height(vertex.get_height());
			}
		}
	}
}

// Never called.
void t_adventure_map::add_player(t_counted_ptr<t_player> player)
{
	m_players.push_back(player);
}

static void set_alignment(t_player_setup const& setup, t_player& player, t_map_header const& header)
{
	if (setup.alignment != k_town_none)
	{
		player.set_alignment(setup.alignment);
		return;
	}

	t_town_type_set const& alignments = header.alignments[setup.color];
	i32                    count = alignments.count();

	if (count == 0)
	{
		player.set_alignment(random(k_town_type_count));
		return;
	}

	count = random(count);

	t_town_type alignment;

	for (alignment = k_town_life; alignment < k_town_type_count; enum_incr(alignment))
	{
		if (alignments[alignment] && --count < 0)
			break;
	}
	player.set_alignment(alignment);
}

bool t_adventure_map::set_players(t_map_header const& header, t_player_setup const* setups)
{
	if (setups == NULL)
		return true;
	else
	{
		std::vector<t_counted_ptr<t_player> > players;
		i32                                   i;

		for (i = 0; i < header.player_count; i++)
		{
			t_player_setup const& setup = setups[i];

			if (setup.is_human)
			{
				t_counted_ptr<t_player> player = new t_player(this, false, header.team[setup.color]);

				player->set_color(setup.color);
				player->set_name(setup.name);
				set_alignment(setup, *player, header);
				player->set_can_be_human(header.can_be_human[setup.color]);
				players.push_back(player);
			}
		}
		for (i = 0; i < header.player_count; i++)
		{
			t_player_setup const& setup = setups[i];

			if (!setup.is_human)
			{
				t_counted_ptr<t_player> player = new t_player(this, true, header.team[setup.color]);

				player->set_color(setup.color);
				player->set_name(setup.name);
				set_alignment(setup, *player, header);
				player->set_can_be_human(header.can_be_human[setup.color]);
				players.push_back(player);
			}
		}
		m_players.swap(players);

		initialize_players(m_player_difficulty);
		create_shroud_transition_maps();
		m_current_player_number = 0;
		m_local_player_number = 0;
		return true;
	}
}

bool t_adventure_map::read_timed_events_from_map(std::streambuf& stream, t_map_header const& header)
{
	assert(header.version >= 20);

	i32                  count = get<u16>(stream);
	t_timed_event_vector events;

	events.reserve(count);
	while (count > 0)
	{
		t_counted_ptr<t_global_timed_event> event = new t_global_timed_event;

		if (!event->read_from_map(stream))
			return false;
		events.push_back(event);
		count--;
	}
	m_timed_events.swap(events);
	return true;
}

bool t_adventure_map::read_triggerable_events_from_map(std::streambuf& stream, t_map_header const& header)
{
	assert(header.version >= 20);

	i32                        count = get<u16>(stream);
	t_triggerable_event_vector events;

	events.reserve(count);
	while (count > 0)
	{
		t_counted_ptr<t_global_triggerable_event> event = new t_global_triggerable_event;

		if (!event->read_from_map(stream))
			return false;
		events.push_back(event);
		count--;
	}
	m_triggerable_events.swap(events);
	return true;
}

bool t_adventure_map::read_continuous_events_from_map(std::streambuf& stream, t_map_header const& header)
{
	assert(header.version >= 20);

	i32                       count = get<u16>(stream);
	t_continuous_event_vector events;

	events.reserve(count);
	while (count > 0)
	{
		t_counted_ptr<t_global_continuous_event> event = new t_global_continuous_event;

		if (!event->read_from_map(stream))
			return false;
		events.push_back(event);
		count--;
	}
	m_continuous_events.swap(events);
	return true;
}

bool t_adventure_map::read_placed_events_from_map(std::streambuf& stream, t_map_header const& header)
{
	if (header.version < k_map_version_with_placed_events)
		return true;

	i32                   count = get<u16>(stream);
	t_placed_event_vector events;

	events.reserve(count);
	while (count > 0)
	{
		t_counted_ptr<t_global_placed_event> event = new t_global_placed_event;

		if (!event->read_from_map(stream))
			return false;
		events.push_back(event);
		count--;
	}
	m_placed_events.swap(events);
	return true;
}

bool t_adventure_map::read_obelisk_data_from_map(std::streambuf& stream, t_map_header const& header)
{
	for (t_obelisk_color color = k_obelisk_gold; color < k_obelisk_color_count; enum_incr(color))
	{
		if (!m_obelisk_data[color].read_from_map(color, stream, header.version))
			return false;
	}
	return true;
}

bool t_adventure_map::read_player_data_body_from_map(std::streambuf& stream, t_map_header const& header)
{
	if (header.version < k_map_version_with_player_options)
		return true;

	i32 count = header.player_count;

	while (count != 0)
	{
		t_player_color color = static_cast<t_player_color>(get<u8>(stream));
		i32            number = 0;

		while (number < m_players.size() && m_players[number]->get_color() != color)
			number++;
		if (number >= m_players.size())
			return false;
		if (get<u8>(stream))
			m_players[number]->set_max_level(get<u16>(stream));
		else
			m_players[number]->clear_max_level();
		if (header.version < k_map_version_with_ai_importance)
			m_players[number]->set_ai_importance(k_ai_importance_normal);
		else
			m_players[number]->set_ai_importance(static_cast<t_ai_importance>(get<u8>(stream)));
		count--;
	}
	return true;
}

bool t_adventure_map::read_allowed_artifacts_from_map(std::streambuf& stream, t_map_header const& header)
{
	bool is_changed;

	if (header.version < k_map_version_with_custom_lists)
		is_changed = false;
	else
		is_changed = get<u8>(stream) != 0;
	if (is_changed)
	{
		if (!m_allowed_artifacts.read(stream, function_2_handler(handle_allowed_artifacts)))
			return false;
	}
	else
	{
		for (t_artifact_type artifact = t_artifact_type(0); artifact < k_artifact_type_count; enum_incr(artifact))
			m_allowed_artifacts.set(artifact, !is_cut(artifact) && allowed_by_default(artifact));
	}
	return true;
}

bool t_adventure_map::read_allowed_heroes_from_map(std::streambuf& stream, t_map_header const& header)
{
	bool is_changed;

	if (header.version < k_map_version_with_custom_lists)
		is_changed = false;
	else
		is_changed = get<u8>(stream) != 0;
	if (is_changed)
	{
		if (!m_allowed_heroes.read(stream))
			return false;
	}
	else
		m_allowed_heroes.clear();
	if (m_allowed_heroes.size() < get_hero_portrait_count())
	{
		m_allowed_heroes.reserve(get_hero_portrait_count());
		while (m_allowed_heroes.size() < get_hero_portrait_count())
			m_allowed_heroes.push_back(hero_allowed_by_default(m_allowed_heroes.size()));
	}
	else if (m_allowed_heroes.size() > get_hero_portrait_count())
		return false;
	m_default_heroes.set_allowed_portrait_list(m_allowed_heroes);
	return true;
}

bool t_adventure_map::read_allowed_skills_from_map(std::streambuf& stream, t_map_header const& header)
{
	bool is_changed;

	if (header.version < k_map_version_with_custom_lists)
		is_changed = false;
	else
		is_changed = get<u8>(stream) != 0;
	if (is_changed)
	{
		if (!m_allowed_skills.read(stream))
			return false;
	}
	else
		m_allowed_skills = ~t_skill_set();
	return true;
}

bool t_adventure_map::read_allowed_spells_from_map(std::streambuf& stream, t_map_header const& header)
{
	i32  spell;
	bool is_changed;

	if (header.version < k_map_version_with_custom_lists)
		is_changed = false;
	else
		is_changed = get<u8>(stream) != 0;
	if (is_changed)
	{
		u16 count = get<u16>(stream);

		if (count > m_allowed_spells.size())
			return false;

		u16               byte_count = (count + 7) / 8;
		t_owned_array<u8> buffer(new u8[byte_count]);

		if (!::read(stream, buffer.get(), byte_count))
			return false;
		for (spell = 0; spell < count; spell++)
			m_allowed_spells.set(spell, buffer[spell / 8] >> spell % 8 & 1);
	}
	else
		spell = 0;
	for (; spell < m_allowed_spells.size(); spell++)
		m_allowed_spells.set(spell, is_teachable(static_cast<t_spell>(spell)));
	return true;
}

bool t_adventure_map::read_carryover_artifacts_from_map(std::streambuf& stream, t_map_header const& header)
{
	if (header.version >= k_map_version_with_carryover_artifacts)
	{
		if (!m_carry_in_artifacts.read(stream, false) || !m_carry_out_artifacts.read(stream, false))
			return false;
	}
	else
	{
		m_carry_in_artifacts.reset();
		m_carry_out_artifacts.reset();
	}
	return true;
}

bool t_adventure_map::read_cut_scene_info_from_map(std::streambuf& stream, t_map_header const& header)
{
	if (header.version >= k_map_version_with_cut_scenes_in_header)
	{
		m_prologue = header.prologue;
		m_epilogue = header.epilogue;
	}
	else if (header.version >= k_map_version_with_cut_scenes)
	{
		if (get<bool>(stream) && !m_prologue.read(stream))
			return false;
		if (get<bool>(stream) && !m_epilogue.read(stream))
			return false;
	}
	else
	{
		m_prologue = t_scenario_cut_scene_info();
		m_epilogue = t_scenario_cut_scene_info();
	}
	return true;
}

void t_adventure_map::read_tile(std::streambuf& stream, t_adventure_tile& tile, t_level_map_point_2d const& point,
                                t_map_header const& header)
{
	assert(header.version >= 20);
	tile.read(stream, get_tile_version_from_map_version(header.version));
}

// The file of a map has its parts in this order:
//
//      header -> events: timed, triggerable, continuous, placed -> obelisks -> players
//      -> what is allowed: artifacts, heroes, skills, spells -> cut scenes
//      -> artifacts to carry over -> importance for the computer players
//      -> objects -> tiles -> heights of the corners
//
// Files of older versions lack some of them.
bool t_adventure_map::read_from_map(std::streambuf& stream, t_campaign_file_ref const& campaign, i32 map_number,
                                    bool is_multi_scenario, bool can_choose_position, t_progress_handler* handler,
                                    t_player_setup const* setups, t_difficulty difficulty, i32 turn_duration,
                                    t_counted_const_ptr<t_carryover_data> carryover_data, bool guards_can_move,
                                    bool is_password_protected)
{
	t_map_header header;

	m_global_id_factory.set_id_counter(k_first_global_id);
	m_guards_can_move = guards_can_move;
	m_password_protected = is_password_protected;
	if (handler != NULL)
		handler->increment_maximum(k_map_progress);
	if (!::read(stream, header, handler))
		return false;
	initialize(header.size, header.level_count, header.terrain_random_seed, difficulty, turn_duration, header.expansion);
	m_map_victory_condition = header.victory_condition;
	m_map_loss_condition = header.loss_condition;
	m_carry_in_data = carryover_data;
	if (m_carry_in_data != NULL)
	{
		m_carry_out_data = new t_carryover_data(*m_carry_in_data);
		if (is_multi_scenario && can_choose_position)
			m_carry_out_data->distribute_human_heroes();
	}
	else
		m_carry_out_data = NULL;
	m_carry_out_data_stored = true;
	if (!set_players(header, setups) || !read_timed_events_from_map(stream, header)
     || !read_triggerable_events_from_map(stream, header) || !read_continuous_events_from_map(stream, header)
     || !read_placed_events_from_map(stream, header) || !read_obelisk_data_from_map(stream, header)
     || !read_player_data_body_from_map(stream, header) || !read_allowed_artifacts_from_map(stream, header)
     || !read_allowed_heroes_from_map(stream, header) || !read_allowed_skills_from_map(stream, header)
     || !read_allowed_spells_from_map(stream, header) || !read_cut_scene_info_from_map(stream, header)
     || !read_carryover_artifacts_from_map(stream, header) || !read_ai_importance_maps_from_map(stream, header))
		return false;

	t_object_position_list objects;

	if (!read_objects(stream, objects, handler, header.version))
		return false;

	t_level_map_point_2d point;
	i32                  columns;

	m_file_ref = campaign;
	m_map_number = map_number;
	m_multi_scenario = is_multi_scenario;
	m_can_choose_position = can_choose_position;
	m_terrain_random_seed = header.terrain_random_seed;
	m_day = 0;
	set_map_name(header.name);
	set_map_difficulty(header.difficulty);
	set_map_description(header.description);

	for (point.level = 0; point.level < header.level_count; point.level++)
	{
		for (point.row = 0; point.row < header.size; point.row++)
		{
			point.column = m_tiles.get_row_start(point.row);

			t_adventure_tile* tile = &m_tiles.get(point);

			columns = m_tiles.get_row_size(point.row);
			while (columns-- != 0)
			{
				read_tile(stream, *tile, point, header);
				tile++;
			}
		}
	}
	if (header.version >= k_map_version_with_vertex_heights)
		read_heights(stream, handler);
	mark_lava_rivers(*this);

	t_object_position_list::iterator end = objects.end();
	t_object_position_list::iterator object;

	{
		std::list<t_adventure_object*> waiting;

		for (object = objects.begin(); object != end; ++object)
		{
			if (object->object->preplacement(*this, k_first_preplacement_pass))
				waiting.push_back(object->object.get());
		}

		i32 pass = k_second_preplacement_pass;

		while (!waiting.empty())
		{
			std::list<t_adventure_object*>::iterator current = waiting.begin();
			std::list<t_adventure_object*>::iterator waiting_end = waiting.end();

			while (current != waiting_end)
			{
				t_adventure_object* waiting_object = *current;

				if (!waiting_object->preplacement(*this, pass))
					current = waiting.erase(current);
				else
					++current;
			}
			pass++;
		}
	}

	for (object = objects.begin(); object != end; object++)
		object->object->place(*this, t_adv_map_point(object->position, false));

	i32 id;

	for (id = get_first_object_id(); id != k_no_object; id = get_next_object_id(id))
		get_adv_object(id).initialize(*this);
	for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
	{
		m_loss_condition_strings[color] = header.loss_condition;
		m_victory_condition_strings[color] = header.victory_condition;
	}
	m_standard_victory_condition = header.standard_victory_condition;
	if (m_standard_victory_condition)
	{
		if (which_team_owns_all_towns() == k_no_team)
		{
			bool has_opponent = false;

			for (i32 i = 0; i < m_players.size(); i++)
			{
				if (header.is_present[m_players[i]->get_color()] && m_players[i]->get_town_count() > 0)
				{
					has_opponent = true;
					break;
				}
			}
			m_standard_victory_condition = has_opponent;
		}
		else
			m_standard_victory_condition = false;
	}
	for (i32 i = 0; i < m_players.size(); i++)
	{
		m_players[i]->record_replay_shroud();
		if (m_players[i]->is_computer() && m_players[i]->has_lost())
			m_players[i]->eliminate();
	}
	choose_next_month_creature();
	start_event_record();
	t_adv_subterranean_gate::calculate_pairs(this);
	if (m_carry_out_data.get() != NULL)
		distribute_artifacts(*m_carry_out_data, *this, is_multi_scenario && can_choose_position);
	m_carry_out_data_stored = false;
	return true;
}

void t_adventure_map::clear_saved_combat()
{
	m_saved_combat = NULL;
}

// Retail bug: m_cheater is not saved. After loading, the player has the full points and a name
// again.
//
// The file of a saved game has its parts in this order:
//
//      header -> whose turn, day -> tiles -> heights of the corners -> artifacts, heroes in use
//      -> players -> edges of the darkness for each team -> events -> variables of the scripts
//      -> deletion markers -> obelisks -> what is allowed: artifacts, heroes, skills, spells
//      -> texts for victory and defeat -> creatures of the month -> computer players
//      -> cut scenes -> what is carried over -> defeated heroes
//      -> objects -> caravans -> replay -> counters of objects and turns -> a combat going on
//      -> victory -> treasures of the obelisks -> time of the turn
void t_adventure_map::write(std::streambuf& stream, t_progress_handler* handler,
                            t_counted_ptr<t_saved_combat> combat)
{
	t_saved_game_header header;
	i32                 i;

	header.level_count = m_tiles.get_levels();
	header.campaign = m_file_ref;
	header.scenario_number = m_map_number;
	header.is_multi_scenario = m_multi_scenario;
	header.terrain_random_seed = m_terrain_random_seed;
	header.random_seed = random.get_seed();
	header.size = m_tiles.get_size();
	header.map_name = get_map_name();
	header.map_difficulty = get_map_difficulty();
	header.player_difficulty = get_player_difficulty();
	header.description = get_map_description();
	header.guards_can_move = guards_can_move();
	header.is_network_game = is_network();
	header.turn_duration = m_turn_duration;
	header.expansion = m_expansion;
	header.loss_condition = m_map_loss_condition;
	header.victory_condition = m_map_victory_condition;
	header.is_password_protected = m_password_protected;
	for (i = 0; i < k_max_players; i++)
	{
		header.is_present[i] = false;
		header.can_be_human[i] = false;
		header.is_eliminated[i] = false;
	}

	std::vector<t_counted_ptr<t_player> >::const_iterator player;

	for (player = m_players.begin(); player != m_players.end(); player++)
	{
		header.is_present[(*player)->get_color()] = true;
		header.can_be_human[(*player)->get_color()] = (*player)->can_be_human();
		header.is_eliminated[(*player)->get_color()] = (*player)->is_eliminated();
		header.alignments[(*player)->get_color()] = (*player)->get_alignment();
		header.teams[(*player)->get_color()] = (*player)->get_team();
	}

	i32 vertex_count = (header.size * (header.size + 4) - 3) * header.level_count / 2;

	handler->set_maximum((vertex_count + m_objects.size()) * k_progress_per_object);
	::write(stream, header);
	put<i8>(stream, m_current_player_number);
	put<i8>(stream, m_local_player_number);
	put<u8>(stream, m_is_neutral_turn);
	put<u32>(stream, m_next_single_use_id);
	put<u16>(stream, m_day);
	put<u8>(stream, m_can_choose_position);
	write_terrain_map(stream);

	t_adv_map_point                point;
	i32                            level_count = m_tiles.get_levels();
	i32                            size = m_tiles.get_size();
	t_adventure_tile_vertex const* vertex;
	i32                            count;

	for (point.level = 0; point.level < level_count; point.level++)
	{
		for (point.row = 0; point.row < size + 1; point.row++)
		{
			point.column = m_vertices.get_row_start(point.row);
			vertex = &m_vertices.get(point);
			count = m_vertices.get_row_size(point.row);
			handler->increment(count * 5);
			while (count--)
			{
				put<u8>(stream, vertex->get_height());
				vertex++;
			}
		}
	}
	m_used_artifacts.write(stream);
	m_default_heroes.write(stream);
	put<u8>(stream, m_players.size());
	for (i = 0; i < m_players.size(); i++)
		m_players[i]->write(stream);
	if (!write_shroud_transition_maps(stream))
	{
		assert(false);
		return;
	}
	put<u8>(stream, 0);
	if (!write_events(stream))
	{
		assert(false);
		return;
	}
	if (!write_script_variable_maps(stream))
	{
		assert(false);
		return;
	}
	if (!write_deletion_marker_map(stream))
	{
		assert(false);
		return;
	}
	if (!write_obelisk_data(stream))
	{
		assert(false);
		return;
	}
	if (!write_allowed_artifacts(stream))
	{
		assert(false);
		return;
	}
	if (!write_allowed_heroes(stream))
	{
		assert(false);
		return;
	}
	if (!write_allowed_skills(stream))
	{
		assert(false);
		return;
	}
	if (!write_allowed_spells(stream))
	{
		assert(false);
		return;
	}
	if (!write_winloss_strings(stream))
	{
		assert(false);
		return;
	}
	if (!write_monthly_creatures(stream))
	{
		assert(false);
		return;
	}
	if (!m_ai->write(stream))
	{
		assert(false);
		return;
	}
	if (!write_ai_importance_maps(stream))
	{
		assert(false);
		return;
	}
	if (!write_cut_scene_info(stream))
	{
		assert(false);
		return;
	}
	if (!write_carryover_artifacts(stream))
	{
		assert(false);
		return;
	}
	if (!write_carryover_data(stream))
	{
		assert(false);
		return;
	}
	if (!write_defeated_heroes(stream))
	{
		assert(false);
		return;
	}

	i32                                        object_count = 0;
	std::vector<t_object_node>::const_iterator node;

	for (node = m_objects.begin(); node != m_objects.end(); node++)
	{
		if (node->object != NULL)
			object_count++;
	}
	handler->increment((m_objects.size() - object_count) * k_progress_per_object);
	put<u32>(stream, object_count);
	for (node = m_objects.begin(); node != m_objects.end(); node++)
	{
		if (node->object != NULL)
		{
			handler->increment(k_progress_per_object);

			t_adventure_object* object = node->object.get();

			if (!write_adventure_object(stream, header, object))
				return;
		}
	}
	if (!write_caravans(stream))
	{
		assert(false);
		return;
	}
	if (!write_replay_event_state_cache(stream))
	{
		assert(false);
		return;
	}
	if (!write_replay_events(stream))
	{
		assert(false);
		return;
	}
	m_global_id_factory.write(stream);
	put(stream, m_event_tick);
	if (combat == NULL)
		put<i8>(stream, 0);
	else
	{
		put<i8>(stream, 1);
		if (!combat->write(stream))
			return;
	}
	put(stream, m_standard_victory_condition);
	put(stream, m_victory_timer);
	put(stream, m_winning_team);
	put_bitset(stream, m_obelisk_treasures_placed);
	put_bitset(stream, m_obelisk_completed);
	for (t_obelisk_color color = k_obelisk_gold; color < k_obelisk_color_count; enum_incr(color))
	{
		put<i32>(stream, m_obelisk_artifact_positions[color].row);
		put<i32>(stream, m_obelisk_artifact_positions[color].column);
		put<i8>(stream, m_obelisk_artifact_positions[color].level);
	}
	put(stream, m_turn_duration);
	put(stream, m_turn_time);
}

bool t_adventure_map::write_defeated_heroes(std::streambuf& stream) const
{
	put<u16>(stream, m_defeated_heroes.size());

	std::vector<t_counted_ptr<t_hero> >::const_iterator i = m_defeated_heroes.begin();
	std::vector<t_counted_ptr<t_hero> >::const_iterator end = m_defeated_heroes.end();

	while (i != end)
	{
		if (!(*i++)->write(stream))
			return false;
	}
	return true;
}

bool t_adventure_map::read_defeated_heroes(std::streambuf& stream, i32 version)
{
	m_defeated_heroes.clear();
	if (version < k_saved_game_version_with_defeated_heroes)
		return true;

	i32 count = get<u16>(stream);

	m_defeated_heroes.resize(count);
	for (i32 i = 0; i < count; i++)
	{
		t_counted_ptr<t_hero> hero = new t_hero;

		if (!hero->read(stream))
			return false;
		m_defeated_heroes[i] = hero;
		add_mapped_name(hero->get_name(false), hero.get());
	}
	return true;
}

bool t_adventure_map::write_adventure_object(std::streambuf& stream, t_saved_game_header const& header,
                                             t_adventure_object* object) const
{
	t_adv_map_point position;

	position = object->get_position();
	put<u32>(stream, position.row);
	put<u32>(stream, position.column);
	put<u32>(stream, position.level);
	put<bool>(stream, position.on_bridge);
	put<u16>(stream, object->get_version());
	write_adventure_global_id(stream, object->get_global_id());
	object->write_object(stream);
	return true;
}

bool t_adventure_map::write_replay_events(std::streambuf& stream) const
{
	u32 count = m_event_buffer.size();

	put<u32>(stream, count);

	std::list<t_counted_ptr<t_adventure_event_base> >::const_iterator event;

	for (event = m_event_buffer.begin(); event != m_event_buffer.end(); event++)
	{
		put<u32>(stream, (*event)->get_event_type());
		if (!(*event)->write(stream))
			return false;
	}
	return true;
}

bool t_adventure_map::write_replay_event_state_cache(std::streambuf& stream) const
{
	m_replay_object_caches->write(stream);
	return true;
}

// Retail bug: where an object has another type now than in the saved game, a new object of that
// type is placed, but the one that is thrown away has read the data.
bool t_adventure_map::read_and_place_adventure_object(std::streambuf& stream, t_saved_game_header const& header,
                                                      t_counted_ptr<t_adventure_object>& object)
{
	t_adv_map_point position;
	std::string     name;
	u32    global_id;

	position.row = get<u32>(stream);
	position.column = get<u32>(stream);
	position.level = get<u32>(stream);
	if (header.version >= k_saved_game_version_with_bridges)
		position.on_bridge = get<bool>(stream);
	else
		position.on_bridge = false;

	i32 version = get<u16>(stream);

	if (header.version >= k_saved_game_version_with_global_ids)
		global_id = read_adventure_global_id(stream);

	bool is_army = get<bool>(stream);

	if (is_army)
	{
		t_counted_ptr<t_army> army = new t_army;

		if (army->get_version() < version)
			return false;
		if (!army->read(stream, version))
			return false;
		if (header.version >= k_saved_game_version_with_global_ids)
			army->set_global_id(global_id);
		army->place(*this, position);
	}
	else
	{
		t_counted_ptr<t_stationary_adventure_object> saved_object;
		t_qualified_adv_object_type                  type;

		read_string16(stream, name);
		if (header.version < k_saved_game_version_with_qualified_object_type)
		{
			saved_object = create_adv_object(name);
			object = saved_object.get();
			type = saved_object->get_type();
		}
		else
		{
			t_qualified_adv_object_type current_type;

			if (!::read(stream, type))
				return false;
			saved_object = create_adv_object(name, type);
			current_type = saved_object->get_type();
			if (type == current_type)
				object = saved_object.get();
			else
				object = create_adv_object(name, current_type);
		}
		if (saved_object->get_version() < version)
			return false;
		if (!saved_object->read(stream, type, version))
			return false;
		if (header.version >= k_saved_game_version_with_global_ids)
			object->set_global_id(global_id);
		object->place(*this, position);
	}
	return true;
}

bool t_adventure_map::check_player_passwords(t_network_player_map const* players)
{
	t_password_challenge_listener                   listener;
	std::vector<t_counted_ptr<t_player> >::iterator i;

	for (i = m_players.begin(); i != m_players.end(); i++)
	{
		t_player*      player = i->get();
		t_player_color color = player->get_color();

		if (player->has_password() && players->contains(color))
		{
			listener.add_player(color, players->get_network_id(color), player->get_password());

			t_counted_ptr<t_network_message> message = new t_network_message(k_message_enter_password);

			put<u8>(*message, color);
			if (!get_network_manager()->send(players->get_network_id(color), message))
			{
				ok_dialog(k_text_communications_failure);
				throw t_read_failure_no_message();
			}
		}
	}
	for (i = m_players.begin(); i != m_players.end(); i++)
	{
		t_player*      player = i->get();
		t_player_color color = player->get_color();

		if (player->has_password() && !players->contains(color))
		{
			std::string password;

			do
			{
				t_counted_ptr<t_dialog_password> dialog = new t_dialog_password(false, color, NULL);

				if (!dialog->run_modal())
				{
					t_counted_ptr<t_network_message> message = new t_network_message(k_message_password_cancelled);

					put<u8>(*message, color);
					get_network_manager()->send(k_all_network_players, message);
					throw t_read_failure_no_message();
				}
				password = dialog->get_password();
				if (password != player->get_password())
					ok_dialog(k_text_password_incorrect);
			} while (password != player->get_password());
		}
	}
	if (!listener.wait_for_passwords())
		throw t_read_failure_no_message();
	return true;
}

bool t_adventure_map::read(std::streambuf& stream, t_progress_handler* handler, t_network_player_map const* players)
{
	t_saved_game_header header;
	i32                 i;

	if (!::read(stream, header, NULL))
		return false;
	m_map_victory_condition = header.victory_condition;
	m_map_loss_condition = header.loss_condition;
	m_guards_can_move = header.guards_can_move;

	i32 vertex_count = header.level_count * (header.size * header.size + header.size * 4 - 3) / 2;

	handler->set_maximum(vertex_count * k_progress_per_object + k_object_progress);
	m_file_ref = header.campaign;
	m_map_number = header.scenario_number;
	m_multi_scenario = header.is_multi_scenario;
	m_terrain_random_seed = header.terrain_random_seed;
	random = t_random_number_generator(header.random_seed);
	initialize(header.size, header.level_count, header.terrain_random_seed, header.player_difficulty,
            header.turn_duration, header.expansion);
	m_saved_game_version = header.version;
	set_map_name(header.map_name);
	set_map_difficulty(header.map_difficulty);
	m_player_difficulty = header.player_difficulty;
	set_map_description(header.description);
	m_password_protected = header.is_password_protected;
	m_current_player_number = get<i8>(stream);
	m_local_player_number = get<i8>(stream);
	if (header.version < k_saved_game_version_with_neutral_turn)
		m_is_neutral_turn = false;
	else
		m_is_neutral_turn = get<i8>(stream) != 0;
	m_next_single_use_id = get<u32>(stream);
	m_day = get<u16>(stream);
	if (header.version >= k_saved_game_version_with_position_choice)
		m_can_choose_position = get<i8>(stream) != 0;
	else
		m_can_choose_position = false;
	if (header.version == k_first_saved_game_version_with_skipped_number
     || header.version == k_last_saved_game_version_with_skipped_number)
		get<i32>(stream);
	read_terrain_map(stream, header.version);
	read_heights(stream, handler);
	mark_lava_rivers(*this);
	if (header.version < k_saved_game_version_with_allowed_lists)
		m_used_artifacts = get_bitset<k_artifact_type_count>(stream);
	else if (!m_used_artifacts.read(stream, function_2_handler(handle_used_artifacts)))
		return false;
	if (!m_default_heroes.read(stream))
		return false;

	i32 count = get<u8>(stream);

	for (i = 0; i < count; i++)
	{
		t_counted_ptr<t_player> player = new t_player(this);

		if (!player->read(stream, header.version))
			return false;
		m_players.push_back(player);
	}
	if (header.is_password_protected && players != NULL && !check_player_passwords(players))
		return false;
	if (!read_shroud_transition_maps(stream, header.version))
		return false;
	if (header.version > k_last_saved_game_version_without_skipped_byte)
		get<u8>(stream);
	if (!read_events(stream, header.version))
		return false;
	if (!read_script_variable_maps(stream, header.version))
		return false;
	if (!read_deletion_marker_map(stream, header.version))
		return false;
	if (!read_obelisk_data(stream, header.version))
		return false;
	if (!read_allowed_artifacts(stream, header.version))
		return false;
	if (!read_allowed_heroes(stream, header.version))
		return false;
	if (!read_allowed_skills(stream, header.version))
		return false;
	if (!read_allowed_spells(stream, header.version))
		return false;
	if (!read_winloss_strings(stream, header.version))
		return false;
	if (!read_monthly_creatures(stream, header.version))
		return false;
	if (!m_ai->read(stream, header.version))
		return false;
	if (!read_ai_importance_maps(stream, header.version))
		return false;
	if (!read_cut_scene_info(stream, header.version))
		return false;
	if (!read_carryover_artifacts(stream, header.version))
		return false;
	if (!read_carryover_data(stream, header.version))
		return false;
	if (!read_defeated_heroes(stream, header.version))
		return false;

	std::string name;
	i32         object_count = get<u32>(stream);
	i32         progress;

	if (object_count > 0)
		progress = k_object_progress / object_count;
	while (object_count-- != 0)
	{
		handler->increment(progress);

		t_counted_ptr<t_adventure_object> object;

		if (!read_and_place_adventure_object(stream, header, object))
			return false;
	}
	i32 object_id;

	for (object_id = get_first_object_id(); object_id != k_no_object; object_id = get_next_object_id(object_id))
		get_adv_object(object_id).read_postplacement(*this);
	if (!read_caravans(stream, header.version))
		return false;
	if (header.version == k_first_saved_game_version_with_states_last
     || header.version == k_last_saved_game_version_with_states_last)
	{
		if (!read_replay_events(stream, header.version))
			return false;
		if (!read_replay_event_state_cache(stream))
			return false;
	}
	if (header.version >= k_saved_game_version_with_states_first)
	{
		if (!read_replay_event_state_cache(stream))
			return false;
		if (!read_replay_events(stream, header.version))
			return false;
	}
	if (header.version >= k_saved_game_version_with_global_id_counter)
		m_global_id_factory.read(stream);
	else
		m_global_id_factory.set_id_counter(0x80000000);
	if (header.version >= k_saved_game_version_with_replay_buffers && header.version < k_saved_game_version_with_player_replays)
	{
		// The buffers belong to the players now.
		t_memory_buffer terrain;
		t_memory_buffer shroud;

		terrain.read(stream);
		shroud.read(stream);
	}
	if (header.version >= k_saved_game_version_with_event_ticks)
		m_event_tick = get<u32>(stream);
	else
		m_event_tick = 0;
	if (header.version < k_saved_game_version_with_paired_gates)
		t_adv_subterranean_gate::calculate_pairs(this);
	if (header.version >= k_saved_game_version_with_combat && get<u8>(stream))
	{
		m_saved_combat = new t_saved_combat;
		if (!m_saved_combat->read(stream, this))
			return false;
	}
	else
		m_saved_combat = NULL;
	if (header.version < k_saved_game_version_with_standard_victory_option)
	{
		// Retail bug: the wrong way round. A new map has this victory while no team owns all towns.
		// No released game that we have writes a version so old.
		m_standard_victory_condition = which_team_owns_all_towns() != k_no_team;
		m_victory_timer = k_no_victory_timer;
		m_winning_team = k_no_team;
	}
	else
	{
		m_standard_victory_condition = get<bool>(stream);
		m_victory_timer = get<i32>(stream);
		m_winning_team = get<i32>(stream);
	}
	if (header.version >= k_saved_game_version_with_obelisk_treasures)
		m_obelisk_treasures_placed = get_bitset<k_obelisk_color_count>(stream);
	if (header.version >= k_saved_game_version_with_completed_obelisks)
		m_obelisk_completed = get_bitset<k_obelisk_color_count>(stream);
	if (header.version == k_saved_game_version_with_scenario_scores && is_multi_scenario())
	{
		i32 map_number = get_map_number();
		i32 j;

		for (j = 0; j < map_number; j++)
		{
			i32 score = get<i32>(stream);

			if (m_carry_in_data != NULL)
			{
				assert(m_carry_out_data != NULL);
				assert(m_carry_out_data->get_scenario_score_count() == j);
				m_carry_out_data->add_scenario_score(score, 0);
			}
		}
	}
	if (header.version >= k_saved_game_version_with_obelisk_artifacts)
	{
		t_obelisk_color color;

		for (color = k_obelisk_gold; color < k_obelisk_color_count; enum_incr(color))
		{
			m_obelisk_artifact_positions[color].row = get<i32>(stream);
			m_obelisk_artifact_positions[color].column = get<i32>(stream);
			m_obelisk_artifact_positions[color].level = get<i8>(stream);
		}
	}
	if (header.version >= k_saved_game_version_with_turn_time)
	{
		m_turn_duration = get<u32>(stream);
		m_turn_time = get<u32>(stream);
	}
	else
	{
		m_turn_duration = 0;
		m_turn_time = 0;
	}
	start_event_record();
	return true;
}

bool t_adventure_map::read_replay_events(std::streambuf& stream)
{
	static i32 const version = ::get_saved_game_version();

	return read_replay_events(stream, version);
}

bool t_adventure_map::read_replay_events(std::streambuf& stream, i32 version)
{
	i32                                   count = get<u32>(stream);
	t_counted_ptr<t_adventure_event_base> event;

	for (i32 i = 0; i < count; i++)
	{
		i32 type = get<u32>(stream);

		switch (type)
		{
		case k_adventure_event_mover:
			event = new t_adventure_event_mover;
			break;
		case k_adventure_event_place:
			event = new t_adventure_event_place;
			break;
		case k_adventure_event_remove:
			event = new t_adventure_event_remove;
			break;
		case k_adventure_event_teleport:
			event = new t_adventure_event_teleport;
			break;
		case k_adventure_event_update:
			event = new t_adventure_event_update;
			break;
		case k_adventure_event_visiblity:
			event = new t_adventure_event_visiblity;
			break;
		case k_adventure_event_set_action:
			event = new t_adventure_event_set_action;
			break;
		case k_adventure_event_set_owner:
			event = new t_adventure_event_set_owner;
			break;
		case k_adventure_event_spells_effect:
			event = new t_adventure_event_spells_effect;
			break;
		case k_adventure_event_look_trigger:
			event = new t_adventure_event_look_trigger;
			break;
		case k_adventure_event_create_caravan:
			event = new t_adventure_events_create_caravan;
			break;
		case k_adventure_event_destroy_caravan:
			event = new t_adventure_events_destroy_caravan;
			break;
		case k_adventure_event_update_caravan:
			event = new t_adventure_event_update_caravan;
			break;
		default:
			event = NULL;
		}
		if (event.get() == NULL)
			return false;
		if (!event->read(stream, version))
			return false;
		event->attach_event_to_cache(this);
		m_event_buffer.push_back(event);
	}
	return true;
}

bool t_adventure_map::read_replay_event_state_cache(std::streambuf& stream)
{
	m_replay_object_caches->read(stream);
	m_replay_object_caches->attach_adv_objects_to_their_cache(this);
	return true;
}

// That an "else" stands behind the first return is ours, not proven.
void t_adventure_map::assign_global_id(t_adventure_object* object, u32 const& global_id)
{
	if (global_id == k_no_global_id)
		return;
	else if (object != NULL)
	{
		object->set_global_id(global_id);
		if (object->is_event_recordable())
			m_global_ids[global_id] = object;
	}
	else
		m_global_ids.erase(global_id);
}

t_adventure_object* t_adventure_map::get_adventure_object_with_gid(u32 const& global_id)
{
	if (global_id == k_no_global_id)
		return NULL;
	if (m_global_ids.find(global_id) == m_global_ids.end())
		return NULL;
	return m_global_ids[global_id].get();
}

i32 t_adventure_map::compute_height(t_abstract_adv_object const& object, t_level_map_point_2d const& point) const
{
	if (!object.uses_bridge_heights() || !m_tiles.get(point).has_bridge())
		return t_abstract_adventure_map::compute_height(object, point);

	i32                  sum = 0;
	i32                  count = 0;
	t_level_map_point_2d vertex;
	t_footprint const&   footprint = object.get_footprint();
	t_map_point_2d       size = footprint.get_size();
	i32                  right = point.column + size.column;
	i32                  bottom = point.row + size.row;

	vertex.level = point.level;
	for (vertex.column = point.column; vertex.column <= right; vertex.column++)
	{
		for (vertex.row = point.row; vertex.row <= bottom; vertex.row++)
		{
			if (is_vertex_valid(vertex))
			{
				count++;
				sum += m_vertices.get(vertex).get_bridge_height();
			}
		}
	}
	if (count == 0)
		return 0;
	return (sum + count / 2) / count;
}

void t_adventure_map::stamp_object_height(t_adventure_object const& object)
{
	t_footprint const& footprint = object.get_footprint();
	bool               has_height = false;
	t_map_point_2d     size = footprint.get_size();
	t_map_point_2d     point;

	for (point.row = 0; point.row <= size.row && !has_height; point.row++)
	{
		for (point.column = 0; point.column <= size.column; point.column++)
		{
			if (footprint.get_vertex_height(point) != 0)
			{
				has_height = true;
				break;
			}
		}
	}
	if (!has_height)
		return;

	t_level_map_point_2d position = object.get_position();
	t_level_map_point_2d vertex_point;
	i32                  height = t_adventure_map::compute_height(object, position);

	for (point.row = 0; point.row <= size.row; point.row++)
	{
		for (point.column = 0; point.column <= size.column; point.column++)
		{
			i32 vertex_height = footprint.get_vertex_height(point);

			if (vertex_height == 0)
				continue;
			vertex_height += height;
			vertex_point = point + position;

			t_adventure_tile_vertex& vertex = m_vertices.get(vertex_point);

			if (vertex.get_bridge_height() < vertex_height)
				vertex.set_bridge_height(vertex_height);
		}
	}
}

void t_adventure_map::stamp_object(i32 object_id)
{
	t_abstract_adventure_map::stamp_object(object_id);

	t_adventure_object const& object = *m_objects[object_id].object;
	t_footprint const&        footprint = object.get_footprint();
	t_map_point_2d            size = footprint.get_size();
	t_adv_map_point           position = object.get_position();
	t_adv_map_point           map_point;
	t_map_point_2d            point;
	bool                      is_bridge = object.is_bridge();
	bool                      is_ramp = object.is_ramp();
	i32                       edge;
	i32                       height;
	t_adventure_tile*         tile;

	for (point.row = 0; point.row < size.row; point.row++)
	{
		for (point.column = 0; point.column < size.column; point.column++)
		{
			map_point = position + point;
			if (!m_tiles.is_valid(map_point))
				continue;

			tile = &m_tiles.get(map_point);

			if (is_bridge)
				tile->change_bridge_count(1);
			if (is_ramp)
			{
				tile->change_ramp_count(1);
				if (point.row == 0 && !footprint.is_edge_blocked(point, true, true))
					tile->change_ramp_open_count(true, 1);
				if (point.column == 0 && !footprint.is_edge_blocked(point, false, true))
					tile->change_ramp_open_count(false, 1);
			}
			if (footprint.is_cell_impassable(point))
				mark_cell_as_impassable(*this, map_point, *tile);
			for (height = 0; height < 2; height++)
			{
				for (edge = 0; edge < 2; edge++)
				{
					if (footprint.is_edge_blocked(point, edge == 1, height == 0))
						tile->change_edge_block_count(edge == 1, height == 1, 1);
				}
			}
			if (footprint.is_trigger_cell(point))
				tile->add_trigger(object_id, map_point.on_bridge);
			if (footprint.is_left_edge_trigger(point))
				tile->increment_left_trigger(map_point.on_bridge);
			if (footprint.is_right_edge_trigger(point))
				tile->increment_right_trigger(map_point.on_bridge);
		}
	}

	// The edges on the far sides belong to the cells behind them.
	point.column = size.column;
	for (point.row = 0; point.row < size.row; point.row++)
	{
		map_point = position + point;
		if (!m_tiles.is_valid(map_point))
			continue;

		tile = &m_tiles.get(map_point);

		if (footprint.is_left_edge_trigger(point))
			tile->increment_left_trigger(map_point.on_bridge);
		for (height = 0; height < 2; height++)
		{
			if (footprint.is_left_edge_blocked(point, height == 0))
				tile->change_edge_block_count(false, height == 1, 1);
		}
		if (is_ramp && !footprint.is_edge_blocked(point, false, true))
			tile->change_ramp_open_count(false, 1);
	}
	point.row = size.row;
	for (point.column = 0; point.column < size.column; point.column++)
	{
		map_point = position + point;
		if (!m_tiles.is_valid(map_point))
			continue;

		tile = &m_tiles.get(map_point);

		if (footprint.is_right_edge_trigger(point))
			tile->increment_right_trigger(map_point.on_bridge);
		for (height = 0; height < 2; height++)
		{
			if (footprint.is_right_edge_blocked(point, height == 0))
				tile->change_edge_block_count(true, height == 1, 1);
		}
		if (is_ramp && !footprint.is_edge_blocked(point, true, true))
			tile->change_ramp_open_count(true, 1);
	}
	stamp_object_height(object);
}

// Retail bug: an object on a bridge does not block the ground when it is stamped, but the count of
// the ground is taken back here nevertheless.
//
// Retail bug: the counts of the open ends of a ramp on the far sides are raised once more here
// instead of taken back. The edge stays open for ever. Nobody notices it while no ramp is there,
// because is_ramp_open asks for a ramp on one of the two cells first; but if another ramp comes to
// the same edge, armies go up and down over it even where that ramp is closed.
void t_adventure_map::unstamp_object(i32 object_id)
{
	t_abstract_adventure_map::unstamp_object(object_id);

	t_adventure_object const& object = *m_objects[object_id].object;
	t_footprint const&        footprint = object.get_footprint();
	t_map_point_2d            size = footprint.get_size();
	t_adv_map_point           position = object.get_position();
	t_adv_map_point           map_point;
	t_map_point_2d            point;
	t_level_map_point_2d      neighbor;
	bool                      is_bridge = object.is_bridge();
	bool                      is_ramp = object.is_ramp();
	i32                       edge;
	i32                       height;
	t_adventure_tile*         tile;

	for (point.row = 0; point.row < size.row; point.row++)
	{
		for (point.column = 0; point.column < size.column; point.column++)
		{
			map_point = position + point;
			if (!m_tiles.is_valid(map_point))
				continue;

			tile = &m_tiles.get(map_point);

			if (is_bridge)
				tile->change_bridge_count(-1);
			if (is_ramp)
			{
				tile->change_ramp_count(-1);
				if (point.row == 0 && !footprint.is_edge_blocked(point, true, true))
					tile->change_ramp_open_count(true, -1);
				if (point.column == 0 && !footprint.is_edge_blocked(point, false, true))
					tile->change_ramp_open_count(false, -1);
			}
			if (footprint.is_cell_impassable(point))
			{
				assert(!map_point.on_bridge);
				for (edge = 0; edge < 2; edge++)
				{
					tile->change_edge_block_count(edge == 1, map_point.on_bridge, -1);
					neighbor = map_point + k_edge_offset[edge];
					if (m_tiles.is_valid(neighbor))
					{
						t_adventure_tile& neighbor_tile = m_tiles.get(neighbor);

						neighbor_tile.change_edge_block_count(edge == 1, map_point.on_bridge, -1);
					}
				}
				tile->decrement_block();
			}
			if (footprint.is_trigger_cell(point))
				tile->remove_trigger(object_id, map_point.on_bridge);
			if (footprint.is_left_edge_trigger(point))
				tile->decrement_left_trigger(map_point.on_bridge);
			if (footprint.is_right_edge_trigger(point))
				tile->decrement_right_trigger(map_point.on_bridge);
			for (height = 0; height < 2; height++)
			{
				for (edge = 0; edge < 2; edge++)
				{
					if (footprint.is_edge_blocked(point, edge == 1, height == 0))
						tile->change_edge_block_count(edge == 1, height == 1, -1);
				}
			}
		}
	}
	point.column = size.column;
	for (point.row = 0; point.row < size.row; point.row++)
	{
		map_point = position + point;
		if (!m_tiles.is_valid(map_point))
			continue;

		tile = &m_tiles.get(map_point);

		if (footprint.is_left_edge_trigger(point))
			tile->decrement_left_trigger(map_point.on_bridge);
		for (height = 0; height < 2; height++)
		{
			if (footprint.is_left_edge_blocked(point, height == 0))
				tile->change_edge_block_count(false, height == 1, -1);
		}
#if HOMM4_FIX_BUGS
		if (is_ramp && !footprint.is_edge_blocked(point, false, true))
			tile->change_ramp_open_count(false, -1);
#else
		if (is_ramp && !footprint.is_edge_blocked(point, false, true))
			tile->change_ramp_open_count(false, 1);
#endif
	}
	point.row = size.row;
	for (point.column = 0; point.column < size.column; point.column++)
	{
		map_point = position + point;
		if (!m_tiles.is_valid(map_point))
			continue;

		tile = &m_tiles.get(map_point);

		if (footprint.is_right_edge_trigger(point))
			tile->decrement_right_trigger(map_point.on_bridge);
		for (height = 0; height < 2; height++)
		{
			if (footprint.is_right_edge_blocked(point, height == 0))
				tile->change_edge_block_count(true, height == 1, -1);
		}
#if HOMM4_FIX_BUGS
		if (is_ramp && !footprint.is_edge_blocked(point, true, true))
			tile->change_ramp_open_count(true, -1);
#else
		if (is_ramp && !footprint.is_edge_blocked(point, true, true))
			tile->change_ramp_open_count(true, 1);
#endif
	}
}

t_adventure_object* t_adventure_map::get_trigger_object(t_adv_map_point const& point, t_direction direction,
                                                        t_creature_array const* army) const
{
	static t_map_point_2d const* offsets = get_direction_offsets();

	t_map_point_2d  offset = offsets[direction];
	t_adv_map_point new_point = point + offset;

	t_adventure_object* object = NULL;

	if (!is_valid(new_point))
		return NULL;
	if (is_ramp_open(point, direction))
		new_point.on_bridge = !point.on_bridge;

	object = get_trigger_object(new_point, army);

	if (object == NULL)
		return NULL;

	t_adventure_tile const& tile = m_tiles.get(new_point);

	if (offset.column > 0 && tile.left_is_trigger(new_point.on_bridge))
		return object;
	if (offset.row > 0 && tile.right_is_trigger(new_point.on_bridge))
		return object;
	if (offset.column < 0)
	{
		t_adv_map_point neighbor = point + t_map_point_2d(offset.row, 0);

		neighbor.on_bridge = new_point.on_bridge;
		if (m_tiles.is_valid(neighbor) && m_tiles.get(neighbor).left_is_trigger(neighbor.on_bridge))
			return object;
	}
	if (offset.row < 0)
	{
		t_adv_map_point neighbor = point + t_map_point_2d(0, offset.column);

		neighbor.on_bridge = new_point.on_bridge;
		if (m_tiles.is_valid(neighbor) && m_tiles.get(neighbor).right_is_trigger(neighbor.on_bridge))
			return object;
	}
	return NULL;
}

t_adventure_object* t_adventure_map::get_trigger_object(t_adv_map_point const& point, t_creature_array const* army) const
{
	t_adventure_tile const& tile = m_tiles.get(point);

	if (!tile.is_trigger(point.on_bridge))
		return NULL;

	i32 const*          i = tile.triggers_begin(point.on_bridge);
	t_adventure_object* result = NULL;

	for (; i != tile.triggers_end(point.on_bridge); i++)
	{
		t_adventure_object* object = m_objects[*i].object.get();

		if (army != NULL && !object->is_triggered_by(*army))
			continue;
		// An army goes before everything else.
		if (dynamic_cast<t_army*>(result) != NULL && dynamic_cast<t_army*>(object) == NULL)
			continue;
		result = object;
	}
	return result;
}

bool t_adventure_map::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                       t_adventure_frame* frame)
{
	t_counted_ptr<t_adventure_object> object = get_trigger_object(point, direction, army);
	t_counted_ptr<t_army>             army_reference = army; // the object may destroy the army

	if (object == NULL)
		return false;
	army->set_path(t_adventure_path());
	frame->refresh_path();
	object->activate_trigger(army, point, direction, frame);
	post_trigger(army, object.get(), frame);
	return true;
}

void t_adventure_map::post_trigger(t_army* army, t_adventure_object* object, t_adventure_frame* frame)
{
	if (!is_game_over())
	{
		frame->evaluate_victory_condition();
		if (is_game_over())
			return;
		process_continuous_events(frame);
		if (is_game_over())
			return;
		frame->evaluate_victory_condition();
		if (is_game_over())
			return;
		army->update_state();
		object->update_state();
		if (army == frame->get_selected_army())
			set_music(get_tile(army->get_position()).get_terrain());
		frame->reset_pathfinder();
		frame->update();
	}
}

// A step over a corner touches the four edges that meet there, and one that is blocked closes it.
// For a step to the north, as it looks on the screen:
//
//            - 3 \    to    / + 3
//                 \        /
//                  \      /
//                   \    /
//                    \  /
//                     \/
//                     /\
//                    /  \
//                   /    \
//                  /      \
//                 /        \
//            - 1 /   from   \ + 1
//
// The numbers are the steps clockwise from the direction of the step, seen from the cell that the
// edge belongs to.
bool t_adventure_map::corners_block(t_adv_map_point const& from, t_adv_map_point const& to, t_direction direction) const
{
	if (direction & 1)
		return is_blocked(from, clockwise(direction, 1))
		       || is_blocked(from, counter_clockwise(direction, 1))
		       || is_blocked(to, clockwise(direction, 3))
		       || is_blocked(to, counter_clockwise(direction, 3));
	return false;
}

bool t_adventure_map::is_blocked(t_adv_map_point const& point, t_direction direction) const
{
	static t_map_point_2d const* offsets = get_direction_offsets();

	t_adv_map_point new_point = point + offsets[direction];

	if (!is_valid(new_point))
		return true;
	if (corners_block(point, new_point, direction))
		return true;
	if (is_ramp_open(point, direction))
		return m_tiles.get(new_point).is_blocked(!point.on_bridge);
	if ((direction & 1) == 1)
		return false;
	if (direction == k_direction_northeast || direction == k_direction_northwest)
	{
		assert(is_valid(point));
		return m_tiles.get(point).is_edge_blocked(direction == k_direction_northeast, new_point.on_bridge);
	}
	return m_tiles.get(new_point).is_edge_blocked(direction == k_direction_southwest, new_point.on_bridge);
}

bool t_adventure_map::is_ramp_open(t_adv_map_point const& point, t_direction direction) const
{
	static t_map_point_2d const* offsets = get_direction_offsets();

	t_adv_map_point new_point = point + offsets[direction];

	if (!is_valid(new_point))
		return false;

	assert(is_valid(point));

	t_adventure_tile const& new_tile = m_tiles.get(new_point);
	t_adventure_tile const& tile = m_tiles.get(point);

	if (point.on_bridge && !tile.has_ramp())
		return false;
	if (point.on_bridge == new_tile.has_ramp())
		return false;
	if (direction & 1)
		return is_ramp_open(point, clockwise(direction, 1))
		       || is_ramp_open(point, counter_clockwise(direction, 1))
		       || is_ramp_open(new_point, clockwise(direction, 3))
		       || is_ramp_open(new_point, counter_clockwise(direction, 3));
	if (direction == k_direction_northeast || direction == k_direction_northwest)
		return m_tiles.get(point).is_ramp_open(direction == k_direction_northeast);
	return m_tiles.get(new_point).is_ramp_open(direction == k_direction_southwest);
}

void t_adventure_map::clear_path()
{
	for (i32 i = 0; i < m_path_arrows.size(); i++)
		m_path_arrows[i]->destroy();
	m_path_arrows.clear();
}

static void clear_danger(t_adventure_map& map)
{
	i32                  size = map.get_size();
	i32                  level_count = map.get_num_levels();
	t_adv_map_point      point;

	for (point.level = 0; point.level < level_count; point.level++)
	{
		for (point.row = 0; point.row < size; point.row++)
		{
			i32 end = map.get_row_end(point.row);

			point.column = map.get_row_start(point.row);
			t_adventure_tile* tile = &map.get_adv_tile(point);

			for (; point.column < end; point.column++)
			{
				tile->set_dangerous(false, false);
				tile->set_dangerous(true, false);
				tile++;
			}
		}
	}
}

// Marks the cells from which the army can attack in its next turn.
static void mark_attack_area(t_army& army, t_adventure_map& map, t_adventure_path_finder& finder)
{
	i32                        movement = army.get_max_movement();
	std::list<t_adv_map_point> points;

	finder.seed_position(points, movement);

	std::list<t_adv_map_point>::iterator i = points.begin();
	std::list<t_adv_map_point>::iterator end = points.end();
	t_adv_map_point                      point;

	point = army.get_position();

	t_adventure_tile* tile = &map.get_adv_tile(point);

	tile->set_dangerous(point.on_bridge, true);
	for (; i != end; ++i)
	{
		point = *i;

		tile = &map.get_adv_tile(point);
		tile->set_dangerous(point.on_bridge, true);
	}
}

void t_adventure_map::mark_danger()
{
	if (m_danger_is_valid)
		return;
	if (m_map_window == NULL)
		return;
	clear_danger(*this);
	m_danger_is_valid = true;

	t_adventure_frame* frame = m_map_window->get_frame();
	t_army*            selected_army = frame->get_selected_army();

	if (selected_army == NULL)
		return;
	if (!selected_army->is_local_human())
		return;

	t_player*                                   player = selected_army->get_owner();
	i32                                         team = player->get_team();
	std::list<t_counted_ptr<t_army> >::iterator i;
	std::list<t_counted_ptr<t_army> >::iterator end = m_armies.end();
	t_adventure_path_finder                     path_finder(*this);

	path_finder.set_path_type(k_path_search_shown_danger);
	for (i = m_armies.begin(); i != end; ++i)
	{
		t_army& army = **i;

		if (same_team(player, army.get_owner()))
			continue;
		if (!army.is_visible_to(team))
			continue;
		if (army.empty() || army.is_graveyard())
			continue;
		path_finder.set_army(&army);
		mark_attack_area(army, *this, path_finder);
	}
}

void t_adventure_map::display_path(t_adventure_path const& path, i32 movement)
{
	if (m_is_replay_map == true)
		return;

	t_adventure_path_point point;

	clear_path();

	i32 count = path.size();

	if (count > 0)
		mark_danger();
	while (count--)
	{
		t_direction        direction;
		t_direction        next_direction;
		t_path_arrow_color color;

		point = path[count];
		direction = point.direction;
		if (count == 0)
			next_direction = direction = k_direction_count;
		else
			next_direction = path[count - 1].direction;
		if (point.move_cost > movement)
			color = k_path_arrow_red;
		else if (get_adv_tile(point).is_dangerous(point.on_bridge))
			color = k_path_arrow_yellow;
		else
			color = k_path_arrow_green;

		t_path_arrow* arrow = new t_path_arrow(direction, next_direction, color);

		arrow->place(*this, point);
		m_path_arrows.push_back(arrow);
	}
}

void t_adventure_map::clear_selection()
{
	if (m_selection_marker == NULL)
		return;
	m_selection_marker->destroy();
	m_selection_marker = NULL;
}

void t_adventure_map::display_selection(t_adventure_object* object)
{
	if (m_is_replay_map == true || object->get_map_id() == k_no_object)
		return;

	t_adventure_frame* frame = NULL;

	if (m_map_window != NULL)
		frame = m_map_window->get_frame();
	if (frame != NULL && !frame->can_act())
		return;

	t_adv_map_point position = object->get_position();
	bool            is_floating = object->is_floating();

	clear_selection();
	if (!is_floating)
		object->float_object();
	m_selection_marker = new t_selection_marker(0);
	m_selection_marker->place(*this, position);
	if (!is_floating)
		object->sink_object();
}

i32 t_adventure_map::get_first_object_id() const
{
	return m_first_object_id;
}

i32 t_adventure_map::get_last_object_id() const
{
	return m_last_object_id;
}

i32 t_adventure_map::get_next_object_id(i32 object_id) const
{
	if (object_id == k_no_object)
		return k_no_object;
	assert(object_id < m_objects.size() && object_id >= 0);
	return m_objects[object_id].next;
}

t_abstract_adv_object& t_adventure_map::get_object(i32 object_id)
{
	assert(object_id != k_no_object && object_id < m_objects.size() && object_id >= 0);
	return *m_objects[object_id].object;
}

t_abstract_adv_object const& t_adventure_map::get_object(i32 object_id) const
{
	assert(object_id != k_no_object && object_id < m_objects.size() && object_id >= 0);
	return *m_objects[object_id].object;
}

t_level_map_point_2d t_adventure_map::get_object_pos(i32 object_id) const
{
	assert(object_id != k_no_object && object_id < m_objects.size() && object_id >= 0);
	return m_objects[object_id].object->get_position();
}

// Retail bug: it gives the next object, not the one before. Nobody calls it, so no player sees it.
i32 t_adventure_map::get_prev_object_id(i32 object_id) const
{
	if (object_id == k_no_object)
		return k_no_object;
	assert(object_id < m_objects.size() && object_id >= 0);
	return m_objects[object_id].next;
}

bool t_adventure_map::is_floating(i32 object_id) const
{
	return m_objects[object_id].object->is_floating();
}

i32 t_adventure_map::get_current_player_number() const
{
	return m_current_player_number;
}

t_player const& t_adventure_map::get_current_player() const
{
	return *m_players[m_current_player_number];
}

t_player& t_adventure_map::get_current_player()
{
	return *m_players[m_current_player_number];
}

bool t_adventure_map::has_human_players(i32 team) const
{
	for (i32 i = 0; i < m_players.size(); i++)
	{
		if (m_players[i]->get_team() == team && !m_players[i]->is_computer())
			return true;
	}
	return false;
}

i32 t_adventure_map::which_team_owns_all_towns() const
{
	i32  team = k_no_team;
	bool only_computers = true;

	for (i32 i = 0; i < m_players.size(); i++)
	{
		if (m_players[i]->get_town_count() > 0)
		{
			i32 owner_team = m_players[i]->get_team();

			if (team != k_no_team && team != owner_team)
				return k_no_team;
			if (!m_players[i]->is_computer())
				only_computers = false;
			team = owner_team;
		}
	}
	if (only_computers)
		team = k_no_team;
	return team;
}

void t_adventure_map::initialize_players(t_difficulty difficulty)
{
	for (i32 i = 0; i < m_players.size(); i++)
		m_players[i]->initialize(!has_human_players(m_players[i]->get_team()), difficulty);
	m_current_player_number = 0;
}

void t_adventure_map::set_current_player(i32 number)
{
	m_current_player_number = number;

	t_player& player = *m_players[m_current_player_number];

	if (player.is_local() && !player.is_computer())
		m_local_player_number = m_current_player_number;
}

void t_adventure_map::add_free_materials()
{
	t_player& player = get_local_player();

	player.gain(k_gold, 200000);
	for (t_material material = k_wood; material < k_material_count; enum_incr(material))
		player.gain(material, 300);
}

// The computer player gets the difference between its income and the normal one, a part of it
// on each day of the week.
static void adjust_ai_income(t_player& player, t_difficulty difficulty, i32 day)
{
	static float const k_multipliers[k_difficulty_count] = { 0.75f, 1.0f, 1.25f, 1.5f, 2.0f };

	if (!player.is_computer())
		return;

	float            multiplier = k_multipliers[difficulty];
	t_material_array income = player.get_income(day);

	for (t_material material = t_material(0); material < k_material_count; enum_incr(material))
	{
		double amount = income[material] * (multiplier - 1.0);
		i32    change = amount;
		i32    days = amount * 7.0 - change * 7.0 + 0.5; // of the week that bring one more

		// The day goes on from material to material, so that they do not all bring
		// one more on the same days.
		//
		//     day % 7    0  1  2  3  4  5  6
		//     gold       6  0  1  2  3  4  5
		//     wood       4  5  6  0  1  2  3
		//     ore        1  2  3  4  5  6  0
		//     crystal    4  5  6  0  1  2  3
		//     sulfur     6  0  1  2  3  4  5
		//     mercury    0  1  2  3  4  5  6
		//     gems       0  1  2  3  4  5  6
		//
		// A day brings one more of a material if its number here is less than `days`.
		day = (day - material + 6) % k_days_in_week;
		if (day < days)
			change++;
		if (-change > player.get_funds()[material])
			change = -player.get_funds()[material];
		player.gain(material, change);
	}
}

void t_adventure_map::process_new_day()
{
	m_day++;
	if (m_day % k_days_in_month == 0)
		do_new_month();

	i32 id = m_first_object_id;

	while (id != k_no_object)
	{
		m_objects[id].object->preprocess_new_day();
		id = m_objects[id].next;
	}
	id = m_first_object_id;
	while (id != k_no_object)
	{
		m_objects[id].object->process_new_day();
		id = m_objects[id].next;
	}
	id = m_first_object_id;
	while (id != k_no_object)
	{
		m_objects[id].object->update_state();
		id = m_objects[id].next;
	}

	std::vector<u8> team_is_human;
	i32                        i;

	team_is_human.resize(m_players.size());
	for (i = 0; i < team_is_human.size(); i++)
		team_is_human[i] = false;
	for (i = 0; i < m_players.size(); i++)
	{
		if (!m_players[i]->is_computer())
			team_is_human[m_players[i]->get_team()] = true;
	}
	// Retail bug: the "!" stands inside the brackets: team 0 looks at team 1, and every other team
	// looks at team 0. Each day a computer player should have 0.75 to 2 times its income, by the
	// difficulty, unless a human is in its team. That is what happens while the only humans are in
	// team 0. If they are in team 1, only team 0 gets it, and if they are in a later team, nobody
	// does: the computer players keep the plain income, too much on the easiest level and too
	// little on the hard ones. With humans in both team 0 and team 1, the computer players in
	// these two teams get it too.
	for (i = 0; i < m_players.size(); i++)
	{
		if (team_is_human[!m_players[i]->get_team()])
			adjust_ai_income(*m_players[i], m_player_difficulty, m_day);
	}

	t_caravan_set::iterator caravan;

	for (caravan = m_caravans.begin(); caravan != m_caravans.end(); caravan++)
		(*caravan)->process_new_day();
}

void t_adventure_map::do_new_month()
{
	static std::bitset<k_creature_count> const& water_creatures = get_respawn_as_water_creature();
	static std::bitset<k_creature_count> const& land_creatures = get_respawn_as_land_creature();

	i32                      chance = 50;
	t_creature_traits const& traits = get_traits(m_next_month_creature);
	bool                     has_respawned = false;

	std::list<t_respawn_point>::iterator i = m_respawn_points.begin();

	while (i != m_respawn_points.end())
	{
		bool can_respawn = true;

		if (i->get_on_water())
		{
			if (!water_creatures[m_next_month_creature])
				can_respawn = false;
		}
		else if (!land_creatures[m_next_month_creature] || i->get_alignment() != traits.alignment)
			can_respawn = false;
		if (can_respawn && i->get_current_xp(m_day) < traits.experience)
			can_respawn = false;
		if (can_respawn && has_respawned && random(1, 100) > chance)
			can_respawn = false;
		if (can_respawn && i->respawn(*this))
		{
			has_respawned = true;
			i = m_respawn_points.erase(i);
		}
		else
			i++;
	}
	choose_next_month_creature();
}

// The last of these groups is that of the creatures of the sea.
i32 const          k_water_group = k_town_type_count;
u32 const k_group_count = k_town_type_count + 1;

i32 const k_early_level_limit = 2; // no creature above it is chosen for the first change of the month

// Chooses the creature whose armies appear at the start of the next month, by what was defeated.
void t_adventure_map::choose_next_month_creature()
{
	static std::bitset<k_creature_count> const& water_creatures = get_respawn_as_water_creature();
	static std::bitset<k_creature_count> const& land_creatures = get_respawn_as_land_creature();

	t_static_vector<i32, k_creature_count> creature_counts;

	std::fill(creature_counts.begin(), creature_counts.end(), 0);

	i32 roll = 0;

	t_static_vector<i32, k_group_count> group_experience;

	std::fill(group_experience.begin(), group_experience.end(), 0);

	t_static_vector<i32, k_group_count> group_counts;

	std::fill(group_counts.begin(), group_counts.end(), 0);

	std::bitset<k_group_count> possible_groups;

	possible_groups.reset();

	std::list<t_respawn_point>  army_points;
	std::list<t_respawn_point>* points;

	if (m_respawn_points.empty())
	{
		// Nobody was defeated yet: the armies that stand on the map tell what there is.
		std::list<t_counted_ptr<t_army> >::iterator i;

		for (i = get_armies_begin(); i != get_armies_end(); i++)
		{
			if ((*i)->get_owner_color() == k_player_gray)
				army_points.push_back(i->get()->get_respawn_data());
		}
		points = &army_points;
	}
	else
		points = &m_respawn_points;

	i32                                  day = (m_day / k_days_in_month + 1) * k_days_in_month;
	std::list<t_respawn_point>::iterator point;

	for (point = points->begin(); point != points->end(); point++)
	{
		i32 experience = point->get_current_xp(day);

		if (point->get_on_water())
		{
			group_experience[k_water_group] += experience;
			group_counts[k_water_group]++;
		}
		else
		{
			group_experience[point->get_alignment()] += experience;
			group_counts[point->get_alignment()]++;
		}
		for (t_creature_type creature = t_creature_type(0); creature < k_creature_count; enum_incr(creature))
		{
			t_creature_traits const& traits = get_traits(creature);

			if (traits.experience <= experience)
			{
				if (point->get_on_water())
				{
					if (water_creatures[creature])
					{
						creature_counts[creature]++;
						possible_groups[k_water_group] = true;
					}
				}
				else if (land_creatures[creature] && traits.alignment == point->get_alignment())
				{
					creature_counts[creature]++;
					possible_groups[traits.alignment] = true;
				}
			}
		}
	}

	std::list<t_creature_type> creatures;
	i32                        total = 0;

	i32 group;
	for (group = 0; group < k_group_count; group++)
	{
		if (possible_groups[group])
			total += group_experience[group];
	}
	if (total > 0)
	{
		roll = random(total);

		for (group = 0; group < group_experience.size(); group++)
		{
			if (possible_groups[group])
			{
				roll -= group_experience[group];
				if (roll <= 0)
					break;
			}
		}
		assert(group < group_experience.size());
		if (group >= group_experience.size())
			group = k_town_might;
		// The creatures of level 3 and 4 wait for the second month, and at first only
		// those count that a quarter of the places of their group can have.
		for (i32 pass = 0; creatures.empty() && pass < 2; pass++)
		{
			for (t_creature_type creature = t_creature_type(0); creature < k_creature_count; enum_incr(creature))
			{
				t_creature_traits const& traits = get_traits(creature);

				if (traits.expansion > get_expansion_version())
					continue;
				if (group == k_water_group)
				{
					if (!water_creatures[creature])
						continue;
				}
				else
				{
					if (!land_creatures[creature])
						continue;
					if (traits.alignment != group)
						continue;
				}
				if (pass == 0)
				{
					if (creature_counts[creature] * 4 < group_counts[group])
						continue;
					if (traits.level > k_early_level_limit && day <= k_days_in_month)
						continue;
				}
				else if (creature_counts[creature] == 0)
					continue;
				creatures.push_back(creature);
			}
		}
	}
	if (creatures.empty())
	{
		for (t_creature_type creature = t_creature_type(0); creature < k_creature_count; enum_incr(creature))
		{
			t_creature_traits const& traits = get_traits(creature);

			if (traits.level == k_lowest_creature_level && get_expansion() >= traits.expansion)
				creatures.push_back(creature);
		}
	}
	m_previous_month_creature = m_next_month_creature;

	std::list<t_creature_type>::iterator result = creatures.begin();

	std::advance(result, random(creatures.size()));
	m_next_month_creature = *result;
}

t_artifact_type t_adventure_map::get_random_artifact(t_artifact_level level)
{
	i32             count = 0;
	t_artifact_type type;

	m_used_artifacts.set(k_artifact_parchment);
	m_used_artifacts.set(k_artifact_scroll);
	m_used_artifacts |= ~m_allowed_artifacts;
	for (type = t_artifact_type(0); type < k_artifact_type_count; enum_incr(type))
	{
		if (!is_cut(type) && get_level(type) == level && !m_used_artifacts[type])
		{
			if (::get_expansion_version(type) <= get_expansion_version())
				count++;
		}
	}
	if (count == 0)
	{
		for (type = t_artifact_type(0); type < k_artifact_type_count; enum_incr(type))
		{
			if (!is_cut(type) && get_level(type) == level && type != k_artifact_parchment && type != k_artifact_scroll
       && m_allowed_artifacts[type])
			{
				if (::get_expansion_version(type) <= get_expansion_version())
				{
					m_used_artifacts.reset(type);
					count++;
				}
			}
		}
	}
	if (count == 0)
	{
		for (type = t_artifact_type(0); type < k_artifact_type_count; enum_incr(type))
		{
			if (!is_cut(type) && get_level(type) == level && type != k_artifact_parchment && type != k_artifact_scroll)
			{
				if (::get_expansion_version(type) <= get_expansion_version())
				{
					m_used_artifacts.reset(type);
					count++;
				}
			}
		}
	}

	i32 index = random(count);

	for (type = t_artifact_type(0); type < k_artifact_type_count; enum_incr(type))
	{
		if (!is_cut(type) && get_level(type) == level && !m_used_artifacts[type]
      && ::get_expansion_version(type) <= get_expansion_version() && --index < 0)
			break;
	}
	m_used_artifacts.set(type);
	m_used_artifacts |= ~m_allowed_artifacts;
	return type;
}

t_artifact_type t_adventure_map::get_random_artifact(t_artifact_type const* artifacts, i32 artifact_count)
{
	i32 count = 0;
	i32 i;

	m_used_artifacts.set(k_artifact_parchment);
	m_used_artifacts.set(k_artifact_scroll);
	m_used_artifacts |= ~m_allowed_artifacts;
	for (i = 0; i < artifact_count; i++)
	{
		if (!m_used_artifacts[artifacts[i]])
			count++;
	}
	if (count == 0)
	{
		for (i = 0; i < artifact_count; i++)
		{
			if (artifacts[i] != k_artifact_parchment && artifacts[i] != k_artifact_scroll
       && m_allowed_artifacts[artifacts[i]])
			{
				if (::get_expansion_version(artifacts[i]) <= get_expansion_version())
				{
					m_used_artifacts.reset(artifacts[i]);
					count++;
				}
			}
		}
	}
	if (count == 0)
	{
		for (i = 0; i < artifact_count; i++)
		{
			if (artifacts[i] != k_artifact_parchment && artifacts[i] != k_artifact_scroll)
			{
				if (::get_expansion_version(artifacts[i]) <= get_expansion_version())
				{
					m_used_artifacts.reset(artifacts[i]);
					count++;
				}
			}
		}
	}

	count = random(count);
	for (i = 0; i < artifact_count; i++)
	{
		if (!m_used_artifacts[artifacts[i]] && --count < 0)
			break;
	}
	m_used_artifacts.set(artifacts[i]);
	m_used_artifacts |= ~m_allowed_artifacts;
	return artifacts[i];
}

t_artifact_type t_adventure_map::get_random_potion()
{
	i32             count = 0;
	t_artifact_type type;

	m_used_artifacts |= ~m_allowed_artifacts;
	for (type = t_artifact_type(0); type < k_artifact_type_count; enum_incr(type))
	{
		if (!is_cut(type) && !m_used_artifacts[type] && get_slot(type) == k_artifact_slot_potion)
		{
			if (::get_expansion_version(type) <= get_expansion_version())
				count++;
		}
	}
	if (count == 0)
	{
		for (type = t_artifact_type(0); type < k_artifact_type_count; enum_incr(type))
		{
			if (!is_cut(type) && get_slot(type) == k_artifact_slot_potion && m_allowed_artifacts[type])
			{
				if (::get_expansion_version(type) <= get_expansion_version())
				{
					m_used_artifacts.reset(type);
					count++;
				}
			}
		}
	}
	if (count == 0)
	{
		for (type = t_artifact_type(0); type < k_artifact_type_count; enum_incr(type))
		{
			if (!is_cut(type) && get_slot(type) == k_artifact_slot_potion)
			{
				if (::get_expansion_version(type) <= get_expansion_version())
				{
					m_used_artifacts.reset(type);
					count++;
				}
			}
		}
	}

	i32 index = count;

	index = random(index);

	for (type = t_artifact_type(0); type < k_artifact_type_count; enum_incr(type))
	{
		if (!is_cut(type) && !m_used_artifacts[type] && get_slot(type) == k_artifact_slot_potion
      && ::get_expansion_version(type) <= get_expansion_version() && --index < 0)
			break;
	}
	m_used_artifacts.set(type);
	m_used_artifacts |= ~m_allowed_artifacts;
	return type;
}

std::string t_adventure_map::get_random_name(t_qualified_adv_object_type const& type)
{
	i32 index = get_random_name_list_index(type);

	if (index == -1)
		return "";
	else
	{
		t_string_vector const& names = get_random_name_list(index);

		if (m_used_names.size() <= index)
			m_used_names.resize(index + 1);

		t_bool_array& used = m_used_names[index];

		assert(used.size() == 0 || used.size() == names.size());
		if (used.size() < names.size())
			used.resize(names.size());

		t_bool_array::iterator i;
		i32                    count = 0;

		for (i = used.begin(); i != used.end(); i++)
		{
			if (!*i)
				count++;
		}
		if (count == 0)
		{
			for (i = used.begin(); i != used.end(); i++)
				*i = false;
			count = used.size();
		}

		i32                             number = random(1, count);
		t_string_vector::const_iterator name = names.begin();

		for (i = used.begin(); i != used.end(); i++, name++)
		{
			if (!*i)
			{
				if (--number == 0)
				{
					*i = true;
					return *name;
				}
			}
		}
		assert(false);
		return get_string(type, "name");
	}
}

t_spell t_adventure_map::get_random_parchment(i32 level)
{
	i32                        count = 0;
	std::bitset<k_spell_count> level_spells;
	std::bitset<k_spell_count> spells;
	t_spell                    spell;

	for (spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (get_spell_level(spell) == level && is_teachable(spell))
			level_spells[spell] = true;
	}
	spells = level_spells;
	spells &= get_allowed_spells();
	if (spells.none())
		spells = level_spells;
	spells = select_spells(spells);

	count = spells.count();

	i32 index = random(count);

	for (spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (spells[spell])
		{
			if (--index < 0)
				break;
		}
	}
	increment_spell_count(spell);
	return spell;
}

void t_adventure_map::reuse(t_artifact_type artifact)
{
	if (artifact != k_artifact_parchment && artifact != k_artifact_scroll && m_allowed_artifacts[artifact])
		m_used_artifacts.reset(artifact);
}

t_hero* t_adventure_map::create_hero(t_default_hero const& default_hero, t_town_type alignment) const
{
	t_hero* hero = new t_hero(default_hero, alignment);

	m_default_heroes.use(default_hero.biography_id, default_hero.portrait_id);
	hero->process_new_day(NULL, false, NULL, 0);
	return hero;
}

i32 t_adventure_map::get_player_number(t_player_color color) const
{
	i32 number = m_players.size();

	while (number--)
	{
		if (m_players[number]->get_color() == color)
			break;
	}
	return number;
}

i32 t_adventure_map::get_or_add_player_number(t_player_color color)
{
	assert(color >= 0 && color < k_player_color_count);

	i32 last_team = 0;
	i32 number = m_players.size();

	while (number--)
	{
		if (m_players[number]->get_color() == color)
			return number;
		if (m_players[number]->get_team() > last_team)
			last_team = m_players[number]->get_team();
	}

	t_counted_ptr<t_player> player = new t_player(this, true, last_team + 1);

	player->set_color(color);
	player->set_name(k_text_computer_player);
	m_players.push_back(player);
	assert(m_players.size() <= k_max_players);
	return m_players.size() - 1;
}

bool t_adventure_map::is_hotseat() const
{
	i32 i;

	for (i = 0; i < m_players.size(); i++)
	{
		if (m_players[i]->is_local() && !m_players[i]->is_computer())
			break;
	}
	for (i++; i < m_players.size(); i++)
	{
		if (m_players[i]->is_local() && !m_players[i]->is_computer())
			return true;
	}
	return false;
}

bool t_adventure_map::is_network() const
{
	return get_network_manager()->is_active();
}

bool t_adventure_map::is_multiplayer() const
{
	i32 i;

	for (i = 0; i < m_players.size(); i++)
	{
		if (!m_players[i]->is_computer())
			break;
	}
	for (i++; i < m_players.size(); i++)
	{
		if (!m_players[i]->is_computer())
			return true;
	}
	return false;
}

void t_adventure_map::add(t_army* army)
{
	m_armies.push_back(army);
}

void t_adventure_map::remove(t_army* army)
{
	t_counted_ptr<t_army> counted_army = army;

	assert(std::find(m_armies.begin(), m_armies.end(), counted_army) != m_armies.end());
	m_armies.remove(counted_army);
}

void t_adventure_map::add(t_ownable_garrisonable_adv_object* garrison)
{
	m_garrisons.push_back(garrison);
}

void t_adventure_map::remove(t_ownable_garrisonable_adv_object* garrison)
{
	t_counted_ptr<t_ownable_garrisonable_adv_object> counted_garrison = garrison;

	assert(std::find(m_garrisons.begin(), m_garrisons.end(), counted_garrison) != m_garrisons.end());
	m_garrisons.remove(counted_garrison);
}

void t_adventure_map::add(t_town* town)
{
	m_towns.push_back(town);
}

void t_adventure_map::remove(t_town* town)
{
	t_counted_ptr<t_town> counted_town = town;

	assert(std::find(m_towns.begin(), m_towns.end(), counted_town) != m_towns.end());
	m_towns.remove(counted_town);
}

void t_adventure_map::add_ferry(t_counted_const_ptr<t_adv_ferry> const& ferry)
{
	t_ferry_group_map::value_type value(ferry, 0);

	std::pair<t_ferry_group_map::iterator, bool> result(m_ferry_group_numbers.insert(value));

	assert(result.second);
	m_ferry_groups.clear();
	m_ferry_groups_valid = false;
}

void t_adventure_map::calculate_ferry_groups_push(t_level_map_point_2d const& point, t_level_map_point_2d_list& points,
                                                  t_bool_array& tested) const
{
	if (is_valid(point))
	{
		i32 index = point.row * get_size() + point.column;

		assert(index < tested.size());
		if (!tested[index])
		{
			tested[index] = true;
			if (!is_land(point))
				points.push_back(point);
		}
	}
}

static i32 const k_no_ferry_group = -1; // not looked at yet

// Gives the ferry its group. The points of the water around it come into the list.
void t_adventure_map::calculate_ferry_groups_add_ferry(t_adv_ferry const* ferry, t_level_map_point_2d_list& points,
                                                       t_bool_array& tested, i32 group_number, t_ferry_group& group,
                                                       std::map<t_adv_ferry const*, t_level_map_point_2d_list> const& ferry_points) const
{
	t_ferry_group_map::iterator number = m_ferry_group_numbers.find(ferry);

	assert(number != m_ferry_group_numbers.end());
	if (number->second == k_no_ferry_group)
	{
		number->second = group_number;
		group.push_back(ferry);

		t_level_map_point_2d_list const&          neighbors = ferry_points.find(ferry)->second;
		t_level_map_point_2d_list::const_iterator i;

		for (i = neighbors.begin(); i != neighbors.end(); i++)
			calculate_ferry_groups_push(*i, points, tested);
	}
	else
		assert(number->second == group_number);
}

// That the two loops over the footprint have no braces is ours, not proven.
void t_adventure_map::calculate_ferry_groups() const
{
	typedef std::map<t_adv_ferry const*, t_level_map_point_2d_list> t_ferry_point_map;
	typedef std::multimap<t_level_map_point_2d, t_adv_ferry const*> t_point_map;

	m_ferry_groups.clear();

	t_ferry_point_map           ferry_points;
	t_point_map                 point_ferries;
	t_ferry_group_map::iterator ferry;

	for (ferry = m_ferry_group_numbers.begin(); ferry != m_ferry_group_numbers.end(); ferry++)
	{
		ferry->second = k_no_ferry_group;

		t_level_map_point_2d      position = ferry->first->get_position();
		t_footprint const&        footprint = ferry->first->get_footprint();
		t_map_point_2d            point;
		t_map_point_2d            size = footprint.get_size();
		t_level_map_point_2d_list points;

		for (point.row = 0; point.row < size.row; point.row++)
			for (point.column = 0; point.column < size.column; point.column++)
				if (footprint.is_cell_impassable(point))
				{
					t_level_map_point_2d center = position + point;

					if (is_valid(center) && is_ocean(center))
						points.push_back(center);

					t_direction direction;

					for (direction = t_direction(0); direction < k_direction_count; enum_incr(direction))
					{
						t_level_map_point_2d neighbor = center + get_direction_offset(direction);

						if (is_valid(neighbor) && is_ocean(neighbor))
							points.push_back(neighbor);
					}
				}

		std::pair<t_ferry_point_map::iterator, bool> result
			= ferry_points.insert(t_ferry_point_map::value_type(ferry->first.get(), points));

		assert(result.second);

		t_level_map_point_2d_list::iterator i;

		for (i = points.begin(); i != points.end(); i++)
			point_ferries.insert(t_point_map::value_type(*i, ferry->first.get()));
	}

	i32 group_number = 0;

	for (ferry = m_ferry_group_numbers.begin(); ferry != m_ferry_group_numbers.end(); ferry++)
	{
		if (ferry->second != k_no_ferry_group)
			continue;

		t_ferry_group group;
		i32           size = get_size();
		t_bool_array  tested;

		tested.resize(square(size), false);

		t_level_map_point_2d_list points;

		calculate_ferry_groups_add_ferry(ferry->first.get(), points, tested, group_number, group, ferry_points);
		while (!points.empty())
		{
			t_level_map_point_2d point = points.front();

			points.pop_front();
			assert(is_valid(point) && is_ocean(point));
			if (!is_valid(point) || is_land(point))
				continue;

			t_point_map::iterator i = point_ferries.find(point);

			while (i != point_ferries.end() && i->first == point)
			{
				calculate_ferry_groups_add_ferry(i->second, points, tested, group_number, group, ferry_points);
				i++;
			}

			t_direction direction;

			for (direction = t_direction(0); direction < k_direction_count; enum_incr(direction))
			{
				t_level_map_point_2d neighbor = point + get_direction_offset(direction);

				calculate_ferry_groups_push(neighbor, points, tested);
			}
		}
		assert(!group.empty());
		m_ferry_groups.push_back(group);
		group_number++;
		assert(group_number == m_ferry_groups.size());
	}
	m_ferry_groups_valid = true;
}

void t_adventure_map::add_gateway(t_counted_ptr<t_gateway> const& gateway)
{
	i32 type = gateway->get_gateway_type();

	assert(type >= 0 && type < k_gateway_type_count);
	if (type >= 0 && type < k_gateway_type_count)
	{
#ifndef NDEBUG
		std::vector<t_counted_ptr<t_gateway> >::iterator i;

		for (i = m_gateways[type].begin(); i != m_gateways[type].end(); i++)
			assert(gateway != *i);
#endif
		m_gateways[type].push_back(gateway);
	}
}

void t_adventure_map::add_magi_eye(t_adv_magi_eye& eye)
{
	m_magi_eyes.push_back(eye);
}

void t_adventure_map::add_subterranean_gate(t_counted_ptr<t_adv_subterranean_gate> gate)
{
#ifndef NDEBUG
	std::vector<t_counted_ptr<t_adv_subterranean_gate> >::iterator i;

	for (i = m_subterranean_gates.begin(); i != m_subterranean_gates.end(); i++)
		assert(gate != *i);
#endif
	m_subterranean_gates.push_back(gate);
}

void t_adventure_map::add_teleporter_exit(t_counted_ptr<t_adv_teleporter_exit> const& exit)
{
	i32 type = exit->get_teleporter_type();

	assert(type >= 0 && type < k_gateway_type_count);
	if (type >= 0 && type < k_gateway_type_count)
	{
#ifndef NDEBUG
		std::vector<t_counted_ptr<t_adv_teleporter_exit> >::iterator i;

		for (i = m_teleporter_exits[type].begin(); i != m_teleporter_exits[type].end(); i++)
			assert(exit != *i);
#endif
		m_teleporter_exits[type].push_back(exit);
	}
}

void t_adventure_map::add_whirlpool(t_counted_ptr<t_adv_whirlpool> const& whirlpool)
{
#ifndef NDEBUG
	std::vector<t_counted_ptr<t_adv_whirlpool> >::iterator i;

	for (i = m_whirlpools.begin(); i != m_whirlpools.end(); i++)
		assert(whirlpool != *i);
#endif
	m_whirlpools.push_back(whirlpool);
}

// Never called.
std::vector<t_counted_const_ptr<t_adv_ferry> > t_adventure_map::get_ferries() const
{
	std::vector<t_counted_const_ptr<t_adv_ferry> > result;

	result.reserve(m_ferry_group_numbers.size());

	t_ferry_group_map::const_iterator i;

	for (i = m_ferry_group_numbers.begin(); i != m_ferry_group_numbers.end(); i++)
		result.push_back(i->first);
	return result;
}

std::vector<t_counted_const_ptr<t_adv_ferry> > t_adventure_map::get_ferries_in_group(
	t_counted_const_ptr<t_adv_ferry> ferry) const
{
	if (!m_ferry_groups_valid)
		calculate_ferry_groups();

	t_ferry_group_map::const_iterator i = m_ferry_group_numbers.find(ferry);

	assert(i != m_ferry_group_numbers.end());
	if (i == m_ferry_group_numbers.end())
	{
		t_ferry_group result;

		result.push_back(ferry);
		return result;
	}

	assert(i->second >= 0 && i->second < m_ferry_groups.size());
	if (i->second >= 0 && i->second < m_ferry_groups.size())
		return m_ferry_groups[i->second];
	else
	{
		t_ferry_group result;

		result.push_back(ferry);
		return result;
	}
}

std::vector<t_counted_ptr<t_gateway> > t_adventure_map::get_gateways(i32 type)
{
	assert(type >= 0 && type < k_gateway_type_count);
	if (type >= 0 && type < k_gateway_type_count)
		return m_gateways[type];
	return std::vector<t_counted_ptr<t_gateway> >();
}

// Never called.
std::vector<t_counted_const_ptr<t_gateway> > t_adventure_map::get_gateways(i32 type) const
{
	std::vector<t_counted_const_ptr<t_gateway> > result;

	assert(type >= 0 && type < k_gateway_type_count);
	if (type >= 0 && type < k_gateway_type_count)
	{
		std::vector<t_counted_ptr<t_gateway> >::const_iterator i;

		result.reserve(m_gateways[type].size());
		for (i = m_gateways[type].begin(); i != m_gateways[type].end(); i++)
			result.push_back(t_counted_const_ptr<t_gateway>(*i));
	}
	return result;
}

std::vector<t_counted_ptr<t_adv_teleporter_exit> > t_adventure_map::get_teleporter_exits(i32 type)
{
	assert(type >= 0 && type < k_gateway_type_count);
	if (type >= 0 && type < k_gateway_type_count)
		return m_teleporter_exits[type];
	return std::vector<t_counted_ptr<t_adv_teleporter_exit> >();
}

// Never called.
std::vector<t_counted_const_ptr<t_adv_teleporter_exit> > t_adventure_map::get_teleporter_exits(i32 type) const
{
	std::vector<t_counted_const_ptr<t_adv_teleporter_exit> > result;

	assert(type >= 0 && type < k_gateway_type_count);
	if (type >= 0 && type < k_gateway_type_count)
	{
		std::vector<t_counted_ptr<t_adv_teleporter_exit> >::const_iterator i;

		result.reserve(m_teleporter_exits[type].size());
		for (i = m_teleporter_exits[type].begin(); i != m_teleporter_exits[type].end(); i++)
			result.push_back(t_counted_const_ptr<t_adv_teleporter_exit>(*i));
	}
	return result;
}

std::vector<t_counted_ptr<t_adv_whirlpool> > t_adventure_map::get_whirlpools()
{
	return m_whirlpools;
}

// Never called.
std::vector<t_counted_const_ptr<t_adv_whirlpool> > t_adventure_map::get_whirlpools() const
{
	std::vector<t_counted_const_ptr<t_adv_whirlpool> >           result;
	std::vector<t_counted_ptr<t_adv_whirlpool> >::const_iterator i;

	result.reserve(m_whirlpools.size());
	for (i = m_whirlpools.begin(); i != m_whirlpools.end(); i++)
		result.push_back(t_counted_const_ptr<t_adv_whirlpool>(*i));
	return result;
}

void t_adventure_map::remove_ferry(t_counted_const_ptr<t_adv_ferry> const& ferry)
{
	size_t count = m_ferry_group_numbers.erase(ferry);

	assert(count == 1);
	m_ferry_groups.clear();
	m_ferry_groups_valid = false;
}

void t_adventure_map::remove_gateway(t_counted_ptr<t_gateway> const& gateway)
{
	i32 type = gateway->get_gateway_type();

	assert(type >= 0 && type < k_gateway_type_count);
	if (type >= 0 && type < k_gateway_type_count)
	{
		std::vector<t_counted_ptr<t_gateway> >::iterator i;

		for (i = m_gateways[type].begin(); i != m_gateways[type].end(); i++)
		{
			if (gateway == *i)
			{
				m_gateways[type].erase(i);
				return;
			}
		}
		assert(false);
	}
}

void t_adventure_map::remove_subterranean_gate(t_counted_ptr<t_adv_subterranean_gate> const& gate)
{
	std::vector<t_counted_ptr<t_adv_subterranean_gate> >::iterator i;

	for (i = m_subterranean_gates.begin(); i != m_subterranean_gates.end(); i++)
	{
		if (gate == *i)
		{
			m_subterranean_gates.erase(i);
			return;
		}
	}
	assert(false);
}

void t_adventure_map::remove_teleporter_exit(t_counted_ptr<t_adv_teleporter_exit> const& exit)
{
	i32 type = exit->get_teleporter_type();

	assert(type >= 0 && type < k_gateway_type_count);
	if (type >= 0 && type < k_gateway_type_count)
	{
		std::vector<t_counted_ptr<t_adv_teleporter_exit> >::iterator i;

		for (i = m_teleporter_exits[type].begin(); i != m_teleporter_exits[type].end(); i++)
		{
			if (exit == *i)
			{
				m_teleporter_exits[type].erase(i);
				return;
			}
		}
		assert(false);
	}
}

void t_adventure_map::remove_whirlpool(t_counted_ptr<t_adv_whirlpool> const& whirlpool)
{
	std::vector<t_counted_ptr<t_adv_whirlpool> >::iterator i;

	for (i = m_whirlpools.begin(); i != m_whirlpools.end(); i++)
	{
		if (whirlpool == *i)
		{
			m_whirlpools.erase(i);
			return;
		}
	}
	assert(false);
}

void t_adventure_map::add_to_total_income(i32 amount)
{
	m_total_income += amount;
}

void t_adventure_map::add_obelisk(t_adv_obelisk& obelisk)
{
	m_obelisks.push_back(obelisk);
	m_obelisk_counts[obelisk.get_major_subtype()]++;
}

t_level_map_point_2d t_adventure_map::get_obelisk_artifact_position(t_obelisk_color color) const
{
	return m_obelisk_artifact_positions[color];
}

void t_adventure_map::set_obelisk_artifact_position(t_obelisk_color color, t_level_map_point_2d const& position)
{
	m_obelisk_artifact_positions[color] = position;
}

bool t_adventure_map::write_events(std::streambuf& stream) const
{
	i32 i;
	i32 count;

	put<u16>(stream, t_abstract_script_action::get_version());
	count = m_timed_events.size();
	put<u16>(stream, count);
	for (i = 0; i < count; i++)
	{
		if (!m_timed_events[i]->write(stream))
			return false;
	}
	count = m_triggerable_events.size();
	put<u16>(stream, count);
	for (i = 0; i < count; i++)
	{
		if (!m_triggerable_events[i]->write(stream))
			return false;
	}
	count = m_continuous_events.size();
	put<u16>(stream, count);
	for (i = 0; i < count; i++)
	{
		if (!m_continuous_events[i]->write(stream))
			return false;
	}
	count = m_placed_events.size();
	put<u16>(stream, count);
	for (i = 0; i < count; i++)
	{
		if (!m_placed_events[i]->write(stream))
			return false;
	}
	return true;
}

// What it has for versions below 8 is never reached: the game refuses saved games from before
// version 12.
bool t_adventure_map::read_events(std::streambuf& stream, i32 version)
{
	if (version < k_saved_game_version_with_events)
		return true;

	t_timed_event_vector       timed_events;
	t_triggerable_event_vector triggerable_events;
	t_continuous_event_vector  continuous_events;
	t_placed_event_vector      placed_events;
	i32                        script_version = get<u16>(stream);
	i32                        count = get<u16>(stream);

	timed_events.reserve(count);
	while (count > 0)
	{
		t_counted_ptr<t_global_timed_event> event(new t_global_timed_event);

		bool success;

		if (version < k_saved_game_version_with_separate_event_lists)
			success = read_old_timed_event(stream, version, *event);
		else
			success = event->read(stream, script_version);
		if (!success)
			return false;
		timed_events.push_back(event);
		count--;
	}
	count = get<u16>(stream);
	if (version < k_saved_game_version_with_separate_event_lists)
	{
		// The triggerable and the continuous events stand in one list.
		while (count > 0)
		{
			std::string name;

			if (!read_string16(stream, name))
				return false;

			bool is_continuous = get<bool>(stream);

			if (version >= 1)
			{
				get<bool>(stream);
				get<bool>(stream);
			}

			t_counted_ptr<t_abstract_script_action> script = t_abstract_script_action::reconstruct(stream, version);

			if (script.get() == NULL)
				return false;
			if (is_continuous)
			{
				t_counted_ptr<t_global_continuous_event> event(new t_global_continuous_event);

				event->set_script(script);
				continuous_events.push_back(event);
			}
			else
			{
				t_counted_ptr<t_global_triggerable_event> event(new t_global_triggerable_event);

				event->set_name(name);
				event->set_script(script);
				triggerable_events.push_back(event);
			}
			count--;
		}
	}
	else
	{
		// The space is reserved in the members, although the events go to the local arrays first.
		m_triggerable_events.reserve(count);
		while (count > 0)
		{
			t_counted_ptr<t_global_triggerable_event> event(new t_global_triggerable_event);

			if (!event->read(stream, script_version))
				return false;
			triggerable_events.push_back(event);
			count--;
		}
		count = get<u16>(stream);
		m_continuous_events.reserve(count);
		while (count > 0)
		{
			t_counted_ptr<t_global_continuous_event> event(new t_global_continuous_event);

			if (!event->read(stream, script_version))
				return false;
			continuous_events.push_back(event);
			count--;
		}
		if (version > k_last_saved_game_version_without_placed_events)
		{
			count = get<u16>(stream);
			m_placed_events.reserve(count);
			while (count > 0)
			{
				t_counted_ptr<t_global_placed_event> event(new t_global_placed_event);

				if (!event->read(stream, script_version))
					return false;
				placed_events.push_back(event);
				count--;
			}
		}
	}
	m_timed_events.swap(timed_events);
	m_triggerable_events.swap(triggerable_events);
	m_continuous_events.swap(continuous_events);
	m_placed_events.swap(placed_events);
	return true;
}

std::vector<t_counted_ptr<t_adv_subterranean_gate> > const& t_adventure_map::get_subterranean_gates()
{
	return m_subterranean_gates;
}

i32 const k_all_obelisk_colors = -1;

// Never called.
std::vector<t_adv_obelisk> t_adventure_map::get_obelisk_list(i32 color)
{
	std::vector<t_adv_obelisk> result;

	for (i32 i = 0; i < m_obelisks.size(); i++)
	{
		if (color == k_all_obelisk_colors)
			result.push_back(m_obelisks[i]);
		else if (m_obelisks[i].get_major_subtype() == color)
			result.push_back(m_obelisks[i]);
	}
	return result;
}

void t_adventure_map::set_boolean_script_variable(std::string const& name, bool value)
{
	t_boolean_variable_map::iterator i = m_boolean_script_variables.find(name);

	if (i == m_boolean_script_variables.end())
		m_boolean_script_variables.insert(t_boolean_variable_map::value_type(name, value));
	else
		(*i).second = value;
}

void t_adventure_map::set_numeric_script_variable(std::string const& name, i32 value)
{
	t_numeric_variable_map::iterator i = m_numeric_script_variables.find(name);

	if (i == m_numeric_script_variables.end())
		m_numeric_script_variables.insert(t_numeric_variable_map::value_type(name, value));
	else
		i->second = value;
}

bool t_adventure_map::get_numeric_script_variable(std::string const& name, i32& value) const
{
	t_numeric_variable_map::const_iterator i = m_numeric_script_variables.find(name);

	if (i == m_numeric_script_variables.end())
		return false;
	value = i->second;
	return true;
}

// That it is written here and not in another function is ours, not proven.
bool t_adventure_map::get_boolean_script_variable(std::string const& name, bool& value) const
{
	t_boolean_variable_map::const_iterator i = m_boolean_script_variables.find(name);

	if (i == m_boolean_script_variables.end())
		return false;
	value = (*i).second;
	return true;
}

// Retail bug: the number of the next object is taken before the script of an object runs. If the
// script removes just that one, as remove_by_deletion_marker does at once, the loop goes on with an
// object that is not there. The same in the two functions below.
void t_adventure_map::process_timed_events(t_adventure_frame* frame)
{
	t_counted_ptr<t_adventure_map> self = this; // a script may end the game
	i32                            count = m_timed_events.size();

	for (i32 i = 0; i < count; i++)
	{
		t_counted_ptr<t_global_timed_event>& event = m_timed_events[i];

		if (event->is_active_on_day(get_day()) && event->ownership_test(&get_current_player()))
		{
			event->execute_effects(get_current_player(), frame);
			frame->update();

			t_abstract_script_action const& script = event->get_script();

			script.execute(t_script_context_global(this));
			if (is_game_over())
				return;
			frame->update();
			if (t_abstract_script_action::pending_removal())
			{
				t_abstract_script_action::clear_removal();
				event = new t_global_timed_event;
			}
		}
	}

	i32 object_id = get_first_object_id();

	while (object_id != k_no_object)
	{
		t_counted_ptr<t_adventure_object> object = &get_adv_object(object_id);

		object_id = get_next_object_id(object_id);
#if HOMM4_FIX_BUGS
		t_counted_ptr<t_adventure_object> next;

		if (object_id != -1)
			next = &get_adv_object(object_id);
#endif

		bool is_changed = object->process_timed_events(*this, true);

		if (is_game_over())
			return;
		if (is_changed)
			object->update_state();
#if HOMM4_FIX_BUGS
		// The script may have taken the next object off the map. Then go on behind this one, and
		// stop if this one is gone as well.
		if (next != 0 && next->get_map_id() != object_id)
			object_id = object->get_map_id() >= 0 ? get_next_object_id(object->get_map_id()) : -1;
#endif
	}
	process_continuous_events(frame);
}

// The loop over the objects does not ask is_game_over(), as the one above does, so the events of
// the other objects still run after the end of the game. The same in the function below.
void t_adventure_map::process_continuous_events(t_adventure_frame* frame)
{
	i32 count = m_continuous_events.size();

	for (i32 i = 0; i < count; i++)
	{
		t_counted_ptr<t_global_continuous_event>& event = m_continuous_events[i];
		t_abstract_script_action const&           script = event->get_script();

		script.execute(t_script_context_global(this));
		if (is_game_over())
			return;
		frame->update();
		if (t_abstract_script_action::pending_removal())
		{
			t_abstract_script_action::clear_removal();
			event = new t_global_continuous_event;
		}
	}

	i32 object_id = get_first_object_id();

	while (object_id != k_no_object)
	{
		t_counted_ptr<t_adventure_object> object = &get_adv_object(object_id);

		object_id = get_next_object_id(object_id);
#if HOMM4_FIX_BUGS
		t_counted_ptr<t_adventure_object> next;

		if (object_id != -1)
			next = &get_adv_object(object_id);
#endif
		if (object->process_continuous_events(*this))
			object->update_state();
#if HOMM4_FIX_BUGS
		// The script may have taken the next object off the map. Then go on behind this one, and
		// stop if this one is gone as well.
		if (next != 0 && next->get_map_id() != object_id)
			object_id = object->get_map_id() >= 0 ? get_next_object_id(object->get_map_id()) : -1;
#endif
	}
}

void t_adventure_map::process_triggerable_events(std::string const& name, t_adventure_frame* frame)
{
	i32 count = m_triggerable_events.size();

	for (i32 i = 0; i < count; i++)
	{
		t_counted_ptr<t_global_triggerable_event>& event = m_triggerable_events[i];

		if (string_insensitive_compare(event->get_name(), name) == 0)
		{
			event->execute_effects(get_current_player(), frame);
			if (frame != NULL)
				frame->update();

			t_abstract_script_action const& script = event->get_script();

			script.execute(t_script_context_global(this));
			if (is_game_over())
				return;
			if (frame != NULL)
				frame->update();
			if (t_abstract_script_action::pending_removal())
			{
				t_abstract_script_action::clear_removal();
				event = new t_global_triggerable_event;
			}
		}
	}

	i32 object_id = get_first_object_id();

	while (object_id != k_no_object)
	{
		t_counted_ptr<t_adventure_object> object = &get_adv_object(object_id);

		object_id = get_next_object_id(object_id);
#if HOMM4_FIX_BUGS
		t_counted_ptr<t_adventure_object> next;

		if (object_id != -1)
			next = &get_adv_object(object_id);
#endif
		if (object->process_triggerable_events(*this, name))
			object->update_state();
#if HOMM4_FIX_BUGS
		// The script may have taken the next object off the map. Then go on behind this one, and
		// stop if this one is gone as well.
		if (next != 0 && next->get_map_id() != object_id)
			object_id = object->get_map_id() >= 0 ? get_next_object_id(object->get_map_id()) : -1;
#endif
	}
}

void t_adventure_map::process_placed_events(std::string const& name, t_army& army, t_counted_ptr<t_adventure_object> object)
{
	i32 count = m_placed_events.size();

	for (i32 i = 0; i < count; i++)
	{
		t_counted_ptr<t_global_placed_event>& event = m_placed_events[i];

		if (string_insensitive_compare(event->get_name(), name) == 0 && event->ownership_test(&get_current_player()))
		{
			if (event->get_message().size() != 0)
				get_map_window()->halt_movement();

			t_adventure_frame* frame = army.get_adventure_frame();

			event->execute_effects(*army.get_owner(), frame);
			frame->update();

			t_abstract_script_action const& script = event->get_script();

			t_adv_map_point map_position = army.get_position();
			script.execute(t_script_context_army(this, &army.get_creatures(), army.get_owner(), NULL, NULL,
                                        &map_position, object.get()));
			if (is_game_over())
				return;
			frame->update();
			post_execute_validate(&army);
			if (t_abstract_script_action::pending_removal())
			{
				t_abstract_script_action::clear_removal();
				event = new t_global_placed_event;
			}
			process_continuous_events(frame);
		}
	}
}

// Is there something in the way that will not go away?
bool t_adventure_map::is_permanently_blocked(t_adv_map_point const& point) const
{
	t_adventure_tile const& tile = m_tiles.get(point);

	if (!tile.is_blocked(point.on_bridge))
		return false;
	if (!tile.is_trigger(point.on_bridge))
		return true;

	i32 const* i = tile.triggers_begin(point.on_bridge);
	i32 const* end = tile.triggers_end(point.on_bridge);

	for (; i != end; i++)
	{
		if (!get_adv_object(*i).is_removable())
			return true;
	}
	return false;
}

// A boat needs land beside it, and a way from there over the water.
//
// What blocks a side of the boat closes the two corners beside it, too. Here the northeast is
// blocked (#), and with it the north and the east (x):
//
//                N  x
//          NW .        #  NE
//       W .      boat      x  E
//          SW .        .  SE
//                S  .
//
// Retail bug: an "else" is missing behind the test of the edge. For a cell at the edge of the map
// the game asks for the terrain of tiles that are not there, and what it finds in their place
// decides whether that side is free.
bool t_adventure_map::can_place_new_boat(t_adv_map_point const& point, bool ignore_objects) const
{
	bool                         has_land = false;
	static t_map_point_2d const* offsets = get_direction_offsets();

	if (!is_valid(point) || is_land(point))
		return false;
	if (point.on_bridge)
		return false;
	if (ignore_objects ? is_permanently_blocked(point) : is_blocked(point))
		return false;
	if (!ignore_objects)
	{
		t_adventure_tile const& tile = get_adv_tile(point);
		i32 const*              i = tile.triggers_begin(false);

		while (i != tile.triggers_end(false))
		{
			if (get_adv_object(*i).is_actor())
				return false;
			i++;
		}
	}

	bool        blocked[k_direction_count];
	t_direction direction;

	for (direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
	{
		t_adv_map_point neighbor = point + offsets[direction];

#if HOMM4_FIX_BUGS
		if (!is_valid(neighbor))
		{
			blocked[direction] = true;
			continue;
		}
#else
		if (!is_valid(neighbor))
			blocked[direction] = true;
#endif
		if (is_land(neighbor))
		{
			blocked[direction] = true;
			has_land = true;
		}
		else
			blocked[direction] = ignore_objects ? is_permanently_blocked(neighbor) : is_blocked(neighbor);
	}
	if (!has_land)
		return false;
	for (direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction, 2))
	{
		if (!blocked[direction])
			continue;
		blocked[clockwise(direction, 1)] = true;
		blocked[counter_clockwise(direction, 1)] = true;
	}
	for (direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
	{
		if (!blocked[direction])
			return true;
	}
	return false;
}

// Retail bug: the numbers of the scripts lose their upper 16 bits: 100,000 is -31,072 after the
// game is loaded.
bool t_adventure_map::write_script_variable_maps(std::streambuf& stream) const
{
	put<u16>(stream, m_numeric_script_variables.size());
	for (t_numeric_variable_map::const_iterator numeric_variable = m_numeric_script_variables.begin();
      numeric_variable != m_numeric_script_variables.end(); ++numeric_variable)
	{
		if (!write_string16(stream, numeric_variable->first))
			return false;
		put<i16>(stream, numeric_variable->second);
	}
	put<u16>(stream, m_boolean_script_variables.size());
	for (t_boolean_variable_map::const_iterator boolean_variable = m_boolean_script_variables.begin();
      boolean_variable != m_boolean_script_variables.end(); ++boolean_variable)
	{
		if (!write_string16(stream, boolean_variable->first))
			return false;
		put<bool>(stream, boolean_variable->second);
	}
	return true;
}

bool t_adventure_map::write_deletion_marker_map(std::streambuf& stream) const
{
	put<u16>(stream, m_deletion_markers.size());
	for (t_deletion_marker_map::const_iterator i = m_deletion_markers.begin(); i != m_deletion_markers.end(); ++i)
	{
		if (!write_string16(stream, i->first))
			return false;

		std::list<t_adv_map_point> const& points = i->second;

		put<u16>(stream, points.size());

		std::list<t_adv_map_point>::const_iterator point = points.begin();

		while (point != points.end())
		{
			stream << *point;
			point++;
		}
	}
	return true;
}

// Only the numeric variables are emptied first, not the boolean ones. insert() keeps a value that
// is there already.
bool t_adventure_map::read_script_variable_maps(std::streambuf& stream, i32 version)
{
	if (version > k_last_saved_game_version_without_script_variables)
	{
		std::string name;

		m_numeric_script_variables.clear();

		i32 i;
		i32 count = get<u16>(stream);

		for (i = 0; i < count; i++)
		{
			if (!read_string16(stream, name))
				return false;

			i32 value = get<i16>(stream);

			m_numeric_script_variables.insert(t_numeric_variable_map::value_type(name, value));
		}

		count = get<u16>(stream);
		for (i = 0; i < count; i++)
		{
			if (!read_string16(stream, name))
				return false;

			bool value = get<bool>(stream);

			m_boolean_script_variables.insert(t_boolean_variable_map::value_type(name, value));
		}
	}
	return true;
}

bool t_adventure_map::read_deletion_marker_map(std::streambuf& stream, i32 version)
{
	if (version > k_last_saved_game_version_without_deletion_markers)
	{
		std::string name;

		m_deletion_markers.clear();

		i32 count = get<u16>(stream);

		for (i32 i = 0; i < count; i++)
		{
			if (!read_string16(stream, name))
				return false;

			std::list<t_adv_map_point> points;
			i32                        point_count = get<u16>(stream);

			for (i32 j = 0; j < point_count; j++)
			{
				t_adv_map_point point;

				stream >> point;
				points.push_back(point);
			}
			m_deletion_markers.insert(t_deletion_marker_map::value_type(name, points));
		}
	}
	return true;
}

// That it is written here and not in another function is ours, not proven.
void t_adventure_map::add_deletion_marker(std::string const& name, t_adv_map_point const& point)
{
	t_deletion_marker_map::iterator i = m_deletion_markers.find(name);

	if (i == m_deletion_markers.end())
	{
		std::list<t_adv_map_point> points;

		points.push_back(point);
		m_deletion_markers.insert(t_deletion_marker_map::value_type(name, points));
	}
	else
		(*i).second.push_back(point);
}

void t_adventure_map::remove_by_deletion_marker(std::string const& name)
{
	t_deletion_marker_map::iterator i = m_deletion_markers.find(name);

	if (i == m_deletion_markers.end())
		return;

	std::list<t_adv_map_point> const&             points = i->second;
	std::list<t_counted_ptr<t_adventure_object> > objects;

	for (std::list<t_adv_map_point>::const_iterator point = points.begin(); point != points.end();)
	{
		t_adventure_tile const& tile = m_tiles.get(*point++);
		i32                     count = tile.get_intersecting_object_count();

		for (i32 j = 0; j < count; j++)
		{
			t_stationary_adventure_object* object
				= dynamic_cast<t_stationary_adventure_object*>(&get_object(tile.get_intersecting_object_id(j)));

			if (object == NULL)
				continue;
			if (!object->is_deleted_by_deletion_marker())
				continue;
			objects.push_back(object);
		}
	}
	while (!objects.empty())
	{
		if (objects.front()->is_on_map())
			objects.front()->destroy();
		objects.pop_front();
	}
}

void t_adventure_map::add_mapped_name(std::string const& name, t_hero* hero)
{
	if (m_mapped_heroes.find(name) == m_mapped_heroes.end())
		m_mapped_heroes.insert(t_mapped_hero_map::value_type(name, hero));
}

void t_adventure_map::add_mapped_name(std::string const& name, t_town* town)
{
	if (m_mapped_towns.find(name) == m_mapped_towns.end())
		m_mapped_towns.insert(t_mapped_town_map::value_type(name, town));
}

t_hero* t_adventure_map::get_mapped_hero(std::string const& name)
{
	t_mapped_hero_map::iterator i = m_mapped_heroes.find(name);

	if (i == m_mapped_heroes.end())
		return NULL;
	return i->second;
}

t_hero const* t_adventure_map::get_mapped_hero(std::string const& name) const
{
	t_mapped_hero_map::const_iterator i = m_mapped_heroes.find(name);

	if (i == m_mapped_heroes.end())
		return NULL;
	return i->second;
}

t_town* t_adventure_map::get_mapped_town(std::string const& name)
{
	t_mapped_town_map::iterator i = m_mapped_towns.find(name);

	if (i == m_mapped_towns.end())
		return NULL;
	return i->second;
}

t_town const* t_adventure_map::get_mapped_town(std::string const& name) const
{
	t_mapped_town_map::const_iterator i = m_mapped_towns.find(name);

	if (i == m_mapped_towns.end())
		return NULL;
	return i->second;
}

void t_adventure_map::set_obelisk_completed(t_obelisk_color color, bool completed)
{
	assert(color >= 0 && color < k_obelisk_color_count);
	m_obelisk_completed.set(color, completed);
}

bool t_adventure_map::get_obelisk_completed(t_obelisk_color color) const
{
	assert(color >= 0 && color < k_obelisk_color_count);
	return m_obelisk_completed.test(color);
}

void t_adventure_map::set_obelisk_treasure_placed(t_obelisk_color color, bool placed)
{
	assert(color >= 0 && color < k_obelisk_color_count);
	m_obelisk_treasures_placed.set(color, placed);
}

bool t_adventure_map::get_obelisk_treasure_placed(t_obelisk_color color) const
{
	assert(color >= 0 && color < k_obelisk_color_count);
	return m_obelisk_treasures_placed.test(color);
}

bool t_adventure_map::read_obelisk_data(std::streambuf& stream, i32 version)
{
	for (t_obelisk_color color = k_obelisk_gold; color < k_obelisk_color_count; enum_incr(color))
	{
		std::list<t_obelisk_marker>& markers = m_obelisk_markers[color];

		if (version >= k_saved_game_version_with_obelisk_markers)
		{
			i32 count = get<i32>(stream);

			while (count != 0)
			{
				count--;

				std::list<t_obelisk_marker>::iterator i = markers.insert(markers.end(), t_obelisk_marker());

				if (!i->read(stream))
					return false;
			}
		}
		m_obelisk_data[color].read(color, stream, version);
	}
	return true;
}

bool t_adventure_map::write_obelisk_data(std::streambuf& stream) const
{
	for (t_obelisk_color color = k_obelisk_gold; color < k_obelisk_color_count; enum_incr(color))
	{
		std::list<t_obelisk_marker> const& markers = m_obelisk_markers[color];

		put<i32>(stream, markers.size());

		std::list<t_obelisk_marker>::const_iterator i;

		for (i = markers.begin(); i != markers.end(); i++)
		{
			if (!i->write(stream))
				return false;
		}
		m_obelisk_data[color].write(stream);
	}
	return true;
}

std::list<t_counted_ptr<t_adv_shipyard> >& t_adventure_map::get_shipyards()
{
	return m_shipyards;
}

void t_adventure_map::add_shipyard(t_adv_shipyard& shipyard)
{
	t_counted_ptr<t_adv_shipyard> counted_shipyard = &shipyard;

	assert(std::find(m_shipyards.begin(), m_shipyards.end(), counted_shipyard) == m_shipyards.end());
	m_shipyards.push_back(counted_shipyard);
}

void t_adventure_map::remove_shipyard(t_adv_shipyard& shipyard)
{
	m_shipyards.remove(t_counted_ptr<t_adv_shipyard>(&shipyard));
}

bool t_adventure_map::read_allowed_artifacts(std::streambuf& stream, i32 version)
{
	if (version < k_saved_game_version_with_allowed_lists)
	{
		for (t_artifact_type artifact = t_artifact_type(0); artifact < k_artifact_type_count; enum_incr(artifact))
			m_allowed_artifacts.set(artifact, !is_cut(artifact) && allowed_by_default(artifact));
	}
	else if (!m_allowed_artifacts.read(stream, function_2_handler(handle_allowed_artifacts)))
		return false;
	return true;
}

bool t_adventure_map::read_allowed_heroes(std::streambuf& stream, i32 version)
{
	if (version < k_saved_game_version_with_allowed_lists)
	{
		for (i32 i = 0; i < get_hero_portrait_count(); i++)
			m_allowed_heroes[i] = hero_allowed_by_default(i);
	}
	else
	{
		if (!m_allowed_heroes.read(stream))
			return false;

		if (m_allowed_heroes.size() < get_hero_portrait_count())
		{
			i32 count = m_allowed_heroes.size();

			m_allowed_heroes.resize(get_hero_portrait_count());
			for (i32 i = count; i < get_hero_portrait_count(); i++)
				m_allowed_heroes[i] = hero_allowed_by_default(i);
		}
		else if (m_allowed_heroes.size() > get_hero_portrait_count())
			return false;
	}
	m_default_heroes.set_allowed_portrait_list(m_allowed_heroes);
	return true;
}

bool t_adventure_map::read_allowed_skills(std::streambuf& stream, i32 version)
{
	if (version < k_saved_game_version_with_allowed_lists)
		m_allowed_skills.set();
	else if (!m_allowed_skills.read(stream))
		return false;
	return true;
}

bool t_adventure_map::read_allowed_spells(std::streambuf& stream, i32 version)
{
	if (version < k_saved_game_version_with_allowed_lists)
	{
		for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
			m_allowed_spells.set(spell, is_teachable(spell));
	}
	else
	{
		i32            i;
		u16 bit_count = get<u16>(stream);

		if (bit_count > m_allowed_spells.size())
			return false;

		u16               byte_count = (bit_count + 7) / 8;
		t_owned_array<u8> buffer(new u8[byte_count]);

		if (::read(stream, buffer.get(), byte_count) == 0)
			return false;
		for (i = 0; i < bit_count; i++)
			m_allowed_spells.set(i, (buffer[i / 8] >> i % 8) & 1);
		for (; i < m_allowed_spells.size(); i++)
			m_allowed_spells.set(i, is_teachable(static_cast<t_spell>(i)));
	}
	return true;
}

bool t_adventure_map::write_allowed_artifacts(std::streambuf& stream) const
{
	return m_allowed_artifacts.write(stream);
}

bool t_adventure_map::write_allowed_heroes(std::streambuf& stream) const
{
	return m_allowed_heroes.write(stream);
}

bool t_adventure_map::write_allowed_skills(std::streambuf& stream) const
{
	return m_allowed_skills.write(stream);
}

bool t_adventure_map::write_allowed_spells(std::streambuf& stream) const
{
	u16 bit_count = m_allowed_spells.size();

	put<u16>(stream, bit_count);

	u16               byte_count = (bit_count + 7) / 8;
	t_owned_array<u8> buffer(new u8[byte_count]);

	memset(buffer.get(), 0, byte_count);
	for (i32 i = 0; i < bit_count; i++)
	{
		if (m_allowed_spells.test(i))
			buffer[i / 8] |= 1 << i % 8;
	}
	if (::write(stream, buffer.get(), byte_count) == 0)
		return false;
	return true;
}

bool t_adventure_map::read_carryover_artifacts(std::streambuf& stream, i32 version)
{
	if (version >= k_saved_game_version_with_carryover)
	{
		if (!m_carry_in_artifacts.read(stream, false) || !m_carry_out_artifacts.read(stream, false))
			return false;
	}
	else
	{
		m_carry_in_artifacts.reset();
		m_carry_out_artifacts.reset();
	}
	return true;
}

bool t_adventure_map::write_carryover_artifacts(std::streambuf& stream) const
{
	return m_carry_in_artifacts.write(stream) && m_carry_out_artifacts.write(stream);
}

bool t_adventure_map::read_carryover_data(std::streambuf& stream, i32 version)
{
	if (version >= k_saved_game_version_with_carryover && get<i8>(stream))
	{
		t_counted_ptr<t_carryover_data> carry_in_data = new t_carryover_data;

		if (!carry_in_data->read(stream))
			return false;
		m_carry_in_data = carry_in_data;
		if (version >= k_saved_game_version_with_carry_out_data)
		{
			t_counted_ptr<t_carryover_data> carry_out_data = new t_carryover_data;

			if (!carry_out_data->read(stream))
				return false;
			m_carry_out_data = carry_out_data;
		}
		else
			m_carry_out_data = new t_carryover_data(*m_carry_in_data);
	}
	else
	{
		m_carry_in_data = NULL;
		m_carry_out_data = NULL;
	}
	return true;
}

bool t_adventure_map::write_carryover_data(std::streambuf& stream) const
{
	if (m_carry_in_data.get() != NULL)
	{
		assert(m_carry_out_data.get() != NULL);
		put<bool>(stream, true);
		if (!m_carry_in_data->write(stream) || !m_carry_out_data->write(stream))
			return false;
	}
	else
		put<bool>(stream, false);
	return true;
}

void t_adventure_map::remove_visibility(i32 team, t_level_map_point_2d const& point, t_map_point_2d const& size, i32 scouting_range,
                                        t_vector_set<t_visibility_point>& changes)
{
	if (scouting_range == 0)
		return;

	// In halves of a cell.
	t_map_point_2d center = t_map_point_2d(point) * 2 + size;
	t_map_rect_2d  rect = get_visibility_rect(center, scouting_range, get_size());

	t_map_segment_overlay<t_tile_visibility_data> overlay(rect, t_tile_visibility_data(false));
	i32                                           player_count = get_player_count();

	for (i32 i = 0; i < player_count; i++)
	{
		t_player const& player = get_player(i);

		if (player.get_team() == team)
			player.mark_visibility(point.level, overlay);
	}

	t_level_map_point_2d position(0, 0, point.level);

	for (position.row = rect.top_left.row; position.row < rect.bottom_right.row; position.row++)
	{
		i32 start = get_row_start(position.row);

		if (start < rect.top_left.column)
			start = rect.top_left.column;

		i32 end = get_row_end(position.row);

		if (end > rect.bottom_right.column)
			end = rect.bottom_right.column;

		for (position.column = start; position.column < end; position.column++)
		{
			t_tile_visibility_data data = overlay[position];
			t_abstract_tile&       tile = get_tile(position);

			if (tile.get_visibility(team) != k_tile_visible)
				continue;

			t_visibility_point old_state(position, tile.get_visibility(team), tile.get_anti_stealth(team));

			if (!data.is_visible())
			{
				tile.set_visibility(team, k_tile_explored, k_mastery_none);
				changes.insert(old_state);
			}
			else if (tile.get_anti_stealth(team) > data.get_anti_stealth())
			{
				tile.set_anti_stealth(team, data.get_anti_stealth());
				changes.insert(old_state);
			}
		}
	}
}

namespace
{
	void do_increase_visibility(t_abstract_adventure_tile& tile, t_map_point_2d const& point, i32 team,
                             t_tile_visibility visibility, t_skill_mastery anti_stealth, t_increase_visibility_type type,
                             t_vector_set<t_visibility_point>& changes)
	{
		assert(team >= 0 && team < k_max_players);
		if (type == k_increase_visibility_land)
		{
			if (is_water_terrain(tile.get_terrain()))
				return;
		}
		else if (type == k_increase_visibility_water)
		{
			if (!is_water_terrain(tile.get_terrain()))
				return;
		}

		t_tile_visibility  old_visibility = tile.get_visibility(team);
		t_visibility_point old_state(point, old_visibility, tile.get_anti_stealth(team));

		if (visibility > old_visibility)
		{
			tile.set_visibility(team, visibility, anti_stealth);
			changes.insert(old_state);
		}
		else if (visibility == k_tile_visible && anti_stealth > tile.get_anti_stealth(team))
		{
			tile.set_anti_stealth(team, anti_stealth);
			changes.insert(old_state);
		}
	}
}

void t_adventure_map::increase_visibility(i32 team, t_level_map_point_2d const& point, t_map_point_2d const& size,
                                          i32 scouting_range, t_tile_visibility visibility,
                                          t_vector_set<t_visibility_point>& changes, t_increase_visibility_type type)
{
	increase_visibility(team, point, size, scouting_range, 0, visibility, k_mastery_none, changes, type);
}

void t_adventure_map::increase_visibility(i32 team, t_level_map_point_2d const& point, t_map_point_2d const& size,
                                          i32 scouting_range, i32 attack_range, t_skill_mastery anti_stealth,
                                          t_vector_set<t_visibility_point>& changes)
{
	increase_visibility(team, point, size, scouting_range, attack_range, k_tile_visible, anti_stealth, changes,
                     k_increase_visibility_all);
}

void t_adventure_map::increase_visibility(i32 team, t_level_map_point_2d const& point, t_map_point_2d const& size,
                                          i32 scouting_range, i32 attack_range, t_tile_visibility visibility,
                                          t_skill_mastery anti_stealth, t_vector_set<t_visibility_point>& changes,
                                          t_increase_visibility_type type)
{
	assert(team >= 0 && team < k_max_players);
	assert(visibility >= k_tile_unexplored && visibility < k_tile_visibility_count);
	assert(anti_stealth >= k_mastery_none && anti_stealth < k_skill_mastery_count);
	if (scouting_range <= 0)
		return;

	// In halves of a cell.
	i32                  square_radius = scouting_range * scouting_range * 4;
	t_map_point_2d       center = t_map_point_2d(point) * 2 + size;
	t_map_rect_2d        rect = get_visibility_rect(center, scouting_range, get_size());
	t_level_map_point_2d position(0, 0, point.level);

	for (position.row = rect.top_left.row; position.row < rect.bottom_right.row; position.row++)
	{
		i32 start = get_row_start(position.row);

		if (start < rect.top_left.column)
			start = rect.top_left.column;

		i32 end = get_row_end(position.row);

		if (end > rect.bottom_right.column)
			end = rect.bottom_right.column;

		for (position.column = start; position.column < end; position.column++)
		{
			i32 row = position.row * 2 - center.row + 1;
			i32 column = position.column * 2 - center.column + 1;

			i32 distance = row * row + column * column;

			if (distance <= square_radius)
				do_increase_visibility(get_tile(position), position, team, visibility, anti_stealth, type, changes);
		}
	}
	if (attack_range <= 0)
		return;
	if (anti_stealth < k_mastery_grandmaster)
		enum_incr(anti_stealth);
	rect = t_map_rect_2d(point, size);
	rect.top_left -= t_map_point_2d(attack_range, attack_range);
	if (rect.top_left.row < 0)
		rect.top_left.row = 0;
	if (rect.top_left.column < 0)
		rect.top_left.column = 0;
	rect.bottom_right += t_map_point_2d(attack_range, attack_range);

	i32 map_size = get_size();

	if (rect.bottom_right.row > map_size)
		rect.bottom_right.row = map_size;
	if (rect.bottom_right.column > map_size)
		rect.bottom_right.column = map_size;
	for (position.row = rect.top_left.row; position.row < rect.bottom_right.row; position.row++)
	{
		i32 start = get_row_start(position.row);

		if (start < rect.top_left.column)
			start = rect.top_left.column;

		i32 end = get_row_end(position.row);

		if (end > rect.bottom_right.column)
			end = rect.bottom_right.column;

		for (position.column = start; position.column < end; position.column++)
			do_increase_visibility(get_tile(position), position, team, visibility, anti_stealth, type, changes);
	}
}

void t_adventure_map::on_visibility_changed(i32 team, i32 level, t_vector_set<t_visibility_point>& changes)
{
	assert(team >= 0 && team < k_max_players);

	t_map_point_set points;

	build_visibility_difference_set(*this, team, level, changes).swap(points);
	if (m_shroud_transition_maps[team].get() != NULL)
	{
		t_shroud_transition_calculator  calculator;
		t_map_point_set const&          test_points = build_transition_test_set(*this, points);
		t_map_point_set::const_iterator end = test_points.end();

		for (t_map_point_set::const_iterator i = test_points.begin(); i != end; i++)
		{
			if (calculator.set_transitions(*this, team, t_level_map_point_2d(*i, level)))
				points.insert(*i);
		}
	}
	t_map_renderer::on_visibility_changed(*this, team, level, changes, points);
	t_mini_map_renderer::on_visibility_changed(*this, team, level, points);
}

t_shroud_transition_map* t_adventure_map::get_shroud_transition_map_ptr(i32 team)
{
	assert(team >= 0 && team < k_max_players);
	return m_shroud_transition_maps[team].get();
}

t_shroud_transition_map const* t_adventure_map::get_shroud_transition_map_ptr(i32 team) const
{
	assert(team >= 0 && team < k_max_players);
	return m_shroud_transition_maps[team].get();
}

void t_adventure_map::create_shroud_transition_maps()
{
	for (i32 team = 0; team < k_max_players; team++)
	{
		t_owned_ptr<t_shroud_transition_map> transition_map;

		if (has_human_players(team))
			transition_map.reset(new t_shroud_transition_map(get_size(), get_num_levels()));
		m_shroud_transition_maps[team].swap(transition_map);
	}
}

void t_adventure_map::rebuild_shroud_transitions(i32 team)
{
	t_shroud_transition_calculator calculator;
	i32                            size = get_size();
	i32                            level_count = get_num_levels();

	for (i32 level = 0; level < level_count; level++)
	{
		t_map_point_2d point;

		for (point.row = 0; point.row < size; point.row++)
		{
			i32 end = get_row_end(point.row);

			for (point.column = get_row_start(point.row); point.column < end; point.column++)
				calculator.set_transitions(*this, team, t_level_map_point_2d(point, level));
		}
	}
}

void t_adventure_map::rebuild_shroud_transitions()
{
	create_shroud_transition_maps();
	for (i32 team = 0; team < k_max_players; team++)
	{
		if (m_shroud_transition_maps[team].get() == NULL)
			continue;
		rebuild_shroud_transitions(team);
	}
}

// After a player has changed between a human and the computer.
void t_adventure_map::update_shroud_transition_maps()
{
	for (i32 team = 0; team < k_max_players; team++)
	{
		if (has_human_players(team))
		{
			if (m_shroud_transition_maps[team].get() == NULL)
			{
				t_owned_ptr<t_shroud_transition_map> transition_map;

				transition_map.reset(new t_shroud_transition_map(get_size(), get_num_levels()));
				m_shroud_transition_maps[team].swap(transition_map);
				rebuild_shroud_transitions(team);
			}
		}
		else if (m_shroud_transition_maps[team].get() != NULL)
			m_shroud_transition_maps[team].reset();
	}
}

bool t_adventure_map::write_shroud_transition_maps(std::streambuf& stream) const
{
	std::bitset<k_max_players> is_present;
	i32                        team;

	for (team = 0; team < k_max_players; team++)
	{
		if (m_shroud_transition_maps[team].get() != NULL)
			is_present[team] = true;
	}
	put_bitset(stream, is_present);
	for (team = 0; team < k_max_players; team++)
	{
		if (m_shroud_transition_maps[team].get() == NULL)
			continue;

		t_shroud_transition_map const& transition_map = *m_shroud_transition_maps[team];
		i32                            size = get_size();
		i32                            level_count = get_num_levels();

		for (i32 level = 0; level < level_count; level++)
		{
			t_map_point_2d point;

			for (point.row = 0; point.row < size; point.row++)
			{
				i32 row_end = get_row_end(point.row);

				for (point.column = get_row_start(point.row); point.column < row_end; point.column++)
				{
					std::vector<t_shroud_transition> const& transitions
						= transition_map.get_transitions(t_level_map_point_2d(point, level));

					put<u8>(stream, transitions.size());

					std::vector<t_shroud_transition>::const_iterator end = transitions.end();
					std::vector<t_shroud_transition>::const_iterator i = transitions.begin();

					for (; i != end; i++)
					{
						t_shroud_transition const& transition = *i;

						put<u8>(stream, transition.get_visibility());
						put<u16>(stream, transition.get_id());
						put<u8>(stream, transition.get_mask_set());
					}
				}
			}
		}
	}
	return true;
}

bool t_adventure_map::read_shroud_transition_maps(std::streambuf& stream, i32 version)
{
	if (version < k_saved_game_version_with_shroud_transitions)
	{
		rebuild_shroud_transitions();
		return true;
	}

	std::bitset<k_max_players> is_present = get_bitset<k_max_players>(stream);

	for (i32 team = 0; team < k_max_players; team++)
	{
		if (!is_present[team])
			continue;

		i32                                  size = get_size();
		i32                                  level_count = get_num_levels();
		t_owned_ptr<t_shroud_transition_map> transition_map(new t_shroud_transition_map(size, level_count));

		for (i32 level = 0; level < level_count; level++)
		{
			t_map_point_2d point;

			for (point.row = 0; point.row < size; point.row++)
			{
				i32 row_end = get_row_end(point.row);

				for (point.column = get_row_start(point.row); point.column < row_end; point.column++)
				{
					std::vector<t_shroud_transition>           transitions(get<u8>(stream));
					std::vector<t_shroud_transition>::iterator i = transitions.begin();
					std::vector<t_shroud_transition>::iterator end = transitions.end();

					for (; i != end; i++)
					{
						t_shroud_transition& transition = *i;
						t_tile_visibility    visibility = static_cast<t_tile_visibility>(get<u8>(stream));

						if (visibility < 0 || visibility >= k_tile_visibility_count)
							return false;
						transition.set_visibility(visibility);
						transition.set_id(get<u16>(stream));
						transition.set_mask_set(get<u8>(stream));
					}
					transition_map->take_transitions(t_level_map_point_2d(point, level), transitions);
				}
			}
		}
		m_shroud_transition_maps[team].swap(transition_map);
	}
	return true;
}

bool t_adventure_map::read_terrain_map(std::streambuf& stream, i32 version)
{
	t_adv_map_point point;
	i32             tile_version = get_tile_version_from_saved_game_version(version);
	i32             level_count = m_tiles.get_levels();
	i32             size = m_tiles.get_size();

	for (point.level = 0; point.level < level_count; point.level++)
	{
		for (point.row = 0; point.row < size; point.row++)
		{
			point.column = m_tiles.get_row_start(point.row);

			t_adventure_tile* tile = &m_tiles.get(point);
			i32               count = m_tiles.get_row_size(point.row);

			while (count--)
			{
				tile->read(stream, tile_version);
				tile++;
			}
		}
	}
	return true;
}

bool t_adventure_map::read_monthly_creatures(std::streambuf& stream, i32 version)
{
	if (version < k_saved_game_version_with_monthly_creatures)
		choose_next_month_creature();
	else
	{
		m_previous_month_creature = static_cast<t_creature_type>(get<u16>(stream));
		m_next_month_creature = static_cast<t_creature_type>(get<u16>(stream));

		i32 count = get<u16>(stream);

		if (count > 0)
		{
			u16 respawn_version = get<u16>(stream);

			while (count > 0)
			{
				m_respawn_points.push_back(t_respawn_point(stream, respawn_version));
				count--;
			}
		}
	}
	return true;
}

bool t_adventure_map::write_monthly_creatures(std::streambuf& stream) const
{
	put<u16>(stream, m_previous_month_creature);
	put<u16>(stream, m_next_month_creature);
	put<u16>(stream, m_respawn_points.size());
	if (!m_respawn_points.empty())
	{
		put<u16>(stream, t_respawn_point::get_version());

		std::list<t_respawn_point>::const_iterator i;

		for (i = m_respawn_points.begin(); i != m_respawn_points.end(); i++)
		{
			if (!i->write(stream))
				return false;
		}
	}
	return true;
}

// What the player sees now, for the replay of the next turns of the others.
bool t_adventure_map::record_replay_shroud(t_memory_buffer& terrain, t_memory_buffer& shroud)
{
	{
		terrain.clear_buffer();

		t_deflate_filter filter(terrain);

		write_terrain_map(filter);
		filter.pubsync();
	}
	{
		shroud.clear_buffer();

		t_deflate_filter filter(shroud);

		write_shroud_transition_maps(filter);
		filter.pubsync();
	}
	terrain.compact();
	shroud.compact();
	return true;
}

bool t_adventure_map::use_replay_shroud()
{
	t_player&        player = get_current_player();
	t_memory_buffer& terrain = player.get_replay_terrain_buffer();
	t_memory_buffer& shroud = player.get_replay_shroud_buffer();

	if (terrain.size() == 0 || shroud.size() == 0)
		return false;
	terrain.reset_for_read();

	t_inflate_filter terrain_filter(terrain);

	read_terrain_map(terrain_filter, m_event_header.version);
	shroud.reset_for_read();

	t_inflate_filter shroud_filter(shroud);

	read_shroud_transition_maps(shroud_filter, m_event_header.version);
	return true;
}

// A copy of the map as it was before the events that it has recorded.
t_counted_ptr<t_adventure_map> t_adventure_map::create_replay_map(t_progress_handler* handler)
{
	t_memory_buffer buffer;

	{
		t_deflate_filter filter(buffer);

		write(filter, handler, NULL);
		filter.pubsync();
	}
	handler->increment(1);
	buffer.pubsync();
	buffer.reset_for_read();

	t_saved_game_header header;
	t_inflate_filter    header_filter(buffer);

	if (!::read(header_filter, header, handler))
		return NULL;
	m_event_header = header;
	buffer.reset_for_read();

	t_inflate_filter               stream(buffer);
	t_counted_ptr<t_adventure_map> map = new t_adventure_map(header.size, header.level_count, header.terrain_random_seed,
                                                          header.player_difficulty, header.turn_duration, m_guards_can_move,
                                                          header.expansion);

	if (!map->read(stream, handler, NULL))
		return NULL;
	map->set_event_header(m_event_header);
	map->stop_event_record();
	map->rollback_replay_events(m_current_player_number);
	map->use_replay_shroud();
	map->set_is_replay_map(true);

	// Retail bug: these are the armies of this map, not those of the copy. Nothing comes of it: an
	// army of the copy that an undone event changed has had its update_state there.
	std::list<t_counted_ptr<t_army> >::iterator i;

	for (i = m_armies.begin(); i != m_armies.end(); i++)
		(*i)->update_state();
	return map;
}

void t_adventure_map::cache_adventure_object_state(t_adventure_object* object)
{
	m_replay_object_caches->insert(object);
}

void t_adventure_map::attach_event_to_state_cache(t_adventure_object* object, t_adventure_event_base* event)
{
	if (object == NULL)
		return;

	u32 global_id = object->get_global_id();

	if (m_replay_object_caches->is_empty(global_id))
		return;
	event->set_adventure_manager_for_memory_cache(this);
	event->set_cache_for_memory_cache(m_replay_object_caches->get_memory_cache(object));
	event->set_global_id_for_memory_cache(global_id);
}

// The other computers of a network game show what happens here.
void t_adventure_map::send_event(t_adventure_event_base* event)
{
	if (get_network_manager()->is_active() && (get_current_player().is_local() || m_is_processing_new_day))
	{
		t_counted_ptr<t_network_message> message = new t_network_message(k_message_adventure_event);

		put<u32>(*message, 1);
		put<u32>(*message, event->get_event_type());
		if (!event->write(*message))
			return;
		get_network_manager()->send(k_all_network_players, message);
	}
}

void t_adventure_map::attach_event_to_adventure_map(t_adventure_object* object, t_adventure_event_base* event)
{
	assert(object != NULL && event != NULL);
	if (!event->is_valid())
		return;
	event->set_players_turn_on(m_current_player_number);
	event->set_event_tick(m_event_tick);
	m_event_buffer.push_back(event);
	attach_event_to_state_cache(object, event);
	send_event(event);
}

// The same for the events of the caravans, which are not objects of the map.
void t_adventure_map::attach_event_to_adventure_map(t_adventure_event_base* event)
{
	assert(event != NULL);
	if (!event->is_valid())
		return;
	event->set_players_turn_on(m_current_player_number);
	event->set_event_tick(m_event_tick);
	m_event_buffer.push_back(event);
	send_event(event);
}

// Never called.
void t_adventure_map::memory_cache_refrence_remove(u32 global_id)
{
	m_replay_object_caches->remove(global_id);
}

t_adventure_object_cache_manager* t_adventure_map::get_cache_manager()
{
	return m_replay_object_caches;
}

bool t_adventure_map::record_mover_event(t_army* army, t_adventure_path const& path, bool only_today, t_adv_map_point start)
{
	if (!army->is_event_recordable() || !m_recording_events)
		return false;

	t_counted_ptr<t_adventure_event_base> event = new t_adventure_event_mover(army, path, only_today, start);

	attach_event_to_adventure_map(army, event.get());
	return true;
}

bool t_adventure_map::record_look_trigger_event(t_actor* actor, t_direction direction)
{
	if (!actor->is_event_recordable() || !m_recording_events)
		return false;

	t_counted_ptr<t_adventure_event_base> event = new t_adventure_event_look_trigger(actor, direction);

	attach_event_to_adventure_map(actor, event.get());
	return true;
}

// That an "else" stands behind the return is ours, not proven.
bool t_adventure_map::record_placement_event(t_adventure_object* object, t_level_map_point_2d position)
{
	if (!object->is_event_recordable() || !m_recording_events)
		return false;
	else
	{
		t_counted_ptr<t_adventure_event_base> event = new t_adventure_event_place(object);

		cache_adventure_object_state(object);
		attach_event_to_adventure_map(object, event.get());
		return true;
	}
}

bool t_adventure_map::record_remove_event(t_adventure_object* object)
{
	if (!object->is_event_recordable() || !m_recording_events)
		return false;

	u32         global_id = object->get_global_id();
	t_level_map_point_2d position = object->get_position();

	if (global_id == k_no_global_id)
		return false;

	t_counted_ptr<t_adventure_event_base> event;

	if (m_replay_object_caches->is_empty(global_id))
		event = new t_adventure_event_remove(object, position);
	else
	{
		t_adventure_object_memory_cache*              cache = m_replay_object_caches->get_memory_cache(object);
		t_counted_ptr<t_memory_buffer_counted> const& state = cache->get_data_buffer();

		if (state == NULL)
			return false;
		event = new t_adventure_event_remove(object, position, state);
	}
	attach_event_to_adventure_map(object, event.get());
	return true;
}

bool t_adventure_map::record_set_action_event(t_actor* actor, t_adv_actor_action_id action)
{
	if (!actor->is_event_recordable() || !m_recording_events)
		return false;

	switch (action)
	{
	case k_adv_actor_action_attack:
		break;
	default:
		return false;
	}

	t_counted_ptr<t_adventure_event_base> event = new t_adventure_event_set_action(actor, action);

	attach_event_to_adventure_map(actor, event.get());
	return true;
}

bool t_adventure_map::record_set_owner_event(t_owned_adv_object* object, i32 player_number)
{
	if (!object->is_event_recordable() || !m_recording_events)
		return false;

	t_counted_ptr<t_adventure_event_base> event = new t_adventure_event_set_owner(object, player_number);

	attach_event_to_adventure_map(object, event.get());
	return true;
}

// Never called.
bool t_adventure_map::record_set_owner_event(t_army* army, i32 player_number)
{
	if (!army->is_event_recordable() || !m_recording_events)
		return false;

	t_counted_ptr<t_adventure_event_base> event = new t_adventure_event_set_owner(army, player_number);

	attach_event_to_adventure_map(army, event.get());
	return true;
}

bool t_adventure_map::record_teleport_event(t_adventure_object* object, t_adv_map_point from, t_level_map_point_2d to)
{
	if (!object->is_event_recordable() || !m_recording_events)
		return false;

	t_counted_ptr<t_adventure_event_base> event = new t_adventure_event_teleport(object, from, to);

	attach_event_to_adventure_map(object, event.get());
	return true;
}

bool t_adventure_map::record_update_event(t_adventure_object* object, bool has_new_model)
{
	if (!object->is_event_recordable() || !m_recording_events)
		return false;

	u32         global_id = object->get_global_id();
	t_level_map_point_2d position = object->get_position();

	if (global_id == k_no_global_id)
		return false;
	if (m_replay_object_caches->is_empty(global_id))
		return false;

	t_adventure_object_memory_cache*              cache = m_replay_object_caches->get_memory_cache(object);
	t_counted_ptr<t_memory_buffer_counted> const& state = cache->get_data_buffer();

	if (state == NULL)
		return false;

	t_counted_ptr<t_adventure_event_update> event = new t_adventure_event_update(object, position, state, has_new_model);

	if (event->is_unchanged())
		return false;
	m_replay_object_caches->update(object);
	attach_event_to_adventure_map(object, event.get());
	return true;
}

bool t_adventure_map::record_update_event(t_caravan* caravan)
{
	if (!m_recording_events)
		return false;

	t_caravan_memory_cache* cache = m_replay_caravan_caches->get_memory_cache(caravan);

	if (cache == NULL)
		return false;

	t_counted_ptr<t_memory_buffer_counted> const& state = cache->get_data_buffer();
	u16                                version = cache->get_version();

	if (!state)
		return false;

	t_counted_ptr<t_adventure_event_update_caravan> event = new t_adventure_event_update_caravan(caravan, state, version);

	if (event->is_unchanged())
		return false;
	m_replay_caravan_caches->update(caravan);
	attach_event_to_adventure_map(event.get());
	return true;
}

bool t_adventure_map::record_visiblity_event(t_army* army, t_adv_map_point const& point, t_direction direction,
                                             t_adventure_object* object)
{
	if (!army->is_event_recordable() || !m_recording_events)
		return false;

	t_counted_ptr<t_adventure_event_base> event = new t_adventure_event_visiblity(army, point, direction, object);

	attach_event_to_adventure_map(army, event.get());
	return true;
}

bool t_adventure_map::record_adv_spell_effect(t_army* army, k_spell_effects_event_id effect, bool run_modal)
{
	if (!army->is_event_recordable() || !m_recording_events)
		return false;

	t_counted_ptr<t_adventure_event_base> event
		= new t_adventure_event_spells_effect(army->get_global_id(), effect, run_modal);

	attach_event_to_adventure_map(army, event.get());
	return true;
}

bool t_adventure_map::read_winloss_strings(std::streambuf& stream, i32 version)
{
	t_player_color color;

	if (version < k_saved_game_version_with_conditions)
	{
		for (color = k_player_red; color < k_max_players; enum_incr(color))
		{
			m_victory_condition_strings[color] = k_default_victory_condition;
			m_loss_condition_strings[color] = k_default_loss_condition;
		}
	}
	else if (version < k_saved_game_version_with_player_conditions)
	{
		std::string loss_condition;
		std::string victory_condition;

		if (!read_string16(stream, loss_condition) || !read_string16(stream, victory_condition))
			return false;
		for (color = k_player_red; color < k_max_players; enum_incr(color))
		{
			m_loss_condition_strings[color] = loss_condition;
			m_victory_condition_strings[color] = victory_condition;
		}
	}
	else
	{
		for (color = k_player_red; color < k_max_players; enum_incr(color))
		{
			if (!read_string16(stream, m_loss_condition_strings[color]))
				return false;
			if (!read_string16(stream, m_victory_condition_strings[color]))
				return false;
		}
	}
	return true;
}

t_saved_game_header const& t_adventure_map::get_event_header()
{
	return m_event_header;
}

void t_adventure_map::set_event_header(t_saved_game_header const& header)
{
	m_event_header = header;
}

void t_adventure_map::update_event_buffer()
{
	u32 first_tick = m_event_tick;

	for (std::vector<t_counted_ptr<t_player> >::iterator i = m_players.begin(); i != m_players.end(); i++)
	{
		t_player* player = i->get();

		if (player != NULL && !player->is_eliminated() && player->get_last_event_tick() < first_tick)
			first_tick = (*i)->get_last_event_tick();
	}

	std::list<t_counted_ptr<t_adventure_event_base> >::iterator event = m_event_buffer.begin();
	std::list<t_counted_ptr<t_adventure_event_base> >::iterator last = m_event_buffer.end();
	i32 count = m_event_buffer.size(); // Never read

	if (event != m_event_buffer.end() && (*event)->get_event_tick() >= first_tick)
		return;
	while (event != m_event_buffer.end())
	{
		if ((*event)->get_event_tick() >= first_tick)
		{
			last = event;
			break;
		}
		event++;
	}
	m_event_buffer.erase(m_event_buffer.begin(), last);
	count = m_event_buffer.size();
}

void t_adventure_map::start_event_record()
{
	m_recording_events = true;
	for (i32 object_id = m_first_object_id; object_id != k_no_object; object_id = m_objects[object_id].next)
		m_objects[object_id].object->on_event_record_start();
}

void t_adventure_map::stop_event_record()
{
	m_recording_events = false;
}

void t_adventure_map::increment_event_tick()
{
	m_event_tick++;
}

// Takes all recorded events back, the last one first. The number of the player is not used.
void t_adventure_map::rollback_replay_events(i32 player_number)
{
	std::list<t_counted_ptr<t_adventure_event_base> >::const_iterator event = m_event_buffer.end();
	i32                                                               count = m_event_buffer.size();

	while (count > 0)
	{
		event--;
		count--;
		(*event)->undo_event(this, m_event_header);
	}
}

u32 t_adventure_map::get_event_tick() const
{
	return m_event_tick;
}

bool t_adventure_map::write_terrain_map(std::streambuf& stream) const
{
	t_adv_map_point point;
	i32             level_count = m_tiles.get_levels();
	i32             size = m_tiles.get_size();

	for (point.level = 0; point.level < level_count; point.level++)
	{
		for (point.row = 0; point.row < size; point.row++)
		{
			point.column = m_tiles.get_row_start(point.row);

			t_adventure_tile const* tile = &m_tiles.get(point);
			i32                     count = m_tiles.get_row_size(point.row);

			while (count--)
			{
				tile->write(stream);
				tile++;
			}
		}
	}
	return true;
}

bool t_adventure_map::write_winloss_strings(std::streambuf& stream) const
{
	for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
	{
		if (!write_string16(stream, m_loss_condition_strings[color]))
			return false;
		if (!write_string16(stream, m_victory_condition_strings[color]))
			return false;
	}
	return true;
}

void t_adventure_map::add_caravan(t_counted_ptr<t_caravan> caravan)
{
	m_caravans.insert(caravan);
	caravan->assign_id();
	if (m_recording_events)
	{
		t_counted_ptr<t_adventure_event_base> event = new t_adventure_events_create_caravan(caravan.get());

		attach_event_to_adventure_map(event.get());
		m_replay_caravan_caches->insert(caravan.get());
	}
}

void t_adventure_map::remove_caravan(t_counted_ptr<t_caravan> caravan)
{
	t_caravan_set::iterator i;

	i = m_caravans.find(caravan);
	while (i != m_caravans.end() && *i != caravan)
		i++;
	if (i == m_caravans.end())
		assert(false);
	else
		m_caravans.erase(i);
	if (m_recording_events)
	{
		t_counted_ptr<t_adventure_event_base> event = new t_adventure_events_destroy_caravan(caravan.get());

		attach_event_to_adventure_map(event.get());
		m_replay_caravan_caches->remove(caravan.get());
	}
}

bool t_adventure_map::read_caravans(std::streambuf& stream, i32 version)
{
	if (version < k_saved_game_version_with_caravans)
		return true;
	if (version < k_saved_game_version_with_caravan_caches)
		m_next_caravan_id = 1;
	else
		m_next_caravan_id = get<u32>(stream);

	u32 count = get<u32>(stream);

	if (count > 0)
	{
		u16 caravan_version = get<u16>(stream);

		while (count > 0)
		{
			t_counted_ptr<t_caravan> caravan = new t_caravan(this, -1, NULL, NULL, k_no_player_number);

			if (!caravan->read(stream, caravan_version))
				return false;
			m_caravans.insert(caravan);
			get_player(caravan->get_owner_number()).add(caravan.get());
			caravan->read_postplacement(*this);
			count--;
		}
	}
	if (version >= k_saved_game_version_with_caravan_caches)
	{
		if (!m_replay_caravan_caches->read(stream))
			return false;
	}
	else
		m_replay_caravan_caches->attach_caravans_to_their_cache(this);
	return true;
}

bool t_adventure_map::write_caravans(std::streambuf& stream) const
{
	put(stream, m_next_caravan_id);
	put<u32>(stream, m_caravans.size());
	if (!m_caravans.empty())
	{
		put<u16>(stream, t_caravan::get_caravan_version());

		t_caravan_set::const_iterator i;

		for (i = m_caravans.begin(); i != m_caravans.end(); i++)
		{
			if (!(*i)->write(stream))
				return false;
		}
	}
	if (!m_replay_caravan_caches->write(stream))
		return false;
	return true;
}

// Never called.
t_ai_importance t_adventure_map::get_ai_importance_for_artifact(t_artifact const& artifact) const
{
	t_artifact_type                        type = artifact.get_icon();
	t_spell                                spell = k_spell_none;
	t_artifact_effect_list const&          effects = artifact.get_effects();
	t_artifact_effect_list::const_iterator i;

	for (i = effects.begin(); spell == k_spell_none && i != effects.end(); i++)
	{
		t_counted_ptr<t_artifact_effect> effect = *i;
		t_artifact_prop::t_single_spell* spell_effect = dynamic_cast<t_artifact_prop::t_single_spell*>(effect.get());

		if (spell_effect != NULL)
			spell = spell_effect->get_spell();
	}
	return get_ai_importance_for_artifact(type, spell);
}

// Never called.
t_ai_importance t_adventure_map::get_ai_importance_for_artifact(t_artifact_type type, t_spell spell) const
{
	if (type == k_artifact_parchment || type == k_artifact_scroll)
	{
		t_spell_ai_importance_map const&          spells =
			type == k_artifact_parchment ? m_parchment_importance : m_scroll_importance;
		t_spell_ai_importance_map::const_iterator i = spells.find(spell);

		if (i == spells.end())
			return k_ai_importance_normal;
		return i->second;
	}

	t_artifact_ai_importance_map::const_iterator i = m_artifact_importance.find(type);

	if (i == m_artifact_importance.end())
		return k_ai_importance_normal;
	return i->second;
}

bool t_adventure_map::read_ai_importance_maps(std::streambuf& stream, i32 version)
{
	if (version < k_saved_game_version_with_ai_importance)
	{
		m_artifact_importance.clear();
		m_parchment_importance.clear();
		m_scroll_importance.clear();
		return true;
	}
	return m_artifact_importance.read(stream) && m_parchment_importance.read(stream) && m_scroll_importance.read(stream);
}

bool t_adventure_map::read_ai_importance_maps_from_map(std::streambuf& stream, t_map_header const& header)
{
	if (header.version < k_map_version_with_ai_importance)
	{
		m_artifact_importance.clear();
		m_parchment_importance.clear();
		m_scroll_importance.clear();
		return true;
	}
	return m_artifact_importance.read(stream) && m_parchment_importance.read(stream) && m_scroll_importance.read(stream);
}

bool t_adventure_map::write_ai_importance_maps(std::streambuf& stream) const
{
	return m_artifact_importance.write(stream) && m_parchment_importance.write(stream) && m_scroll_importance.write(stream);
}

bool t_adventure_map::read_cut_scene_info(std::streambuf& stream, i32 version)
{
	if (version >= k_saved_game_version_with_cut_scenes)
	{
		if (!m_prologue.read(stream) || !m_epilogue.read(stream))
			return false;
	}
	else
	{
		m_prologue = t_scenario_cut_scene_info();
		m_epilogue = t_scenario_cut_scene_info();
	}
	return true;
}

bool t_adventure_map::write_cut_scene_info(std::streambuf& stream) const
{
	return m_prologue.write(stream) && m_epilogue.write(stream);
}

t_counted_ptr<t_carryover_data> t_adventure_map::build_carry_out_data()
{
	if (!m_carry_out_data_stored)
		store_carry_out_data();
	return m_carry_out_data.get();
}

// Takes from all players the heroes and artifacts that go on to the next map of the campaign.
void t_adventure_map::store_carry_out_data()
{
	if (!m_carry_out_data)
		m_carry_out_data = new t_carryover_data;
	m_carry_out_data_stored = true;

	bool is_human_found = false;

	for (i32 player_number = 0; player_number < get_player_count(); player_number++)
	{
		t_player& player = get_player(player_number);
		bool      is_first_human = false;

		if (!player.is_computer())
		{
			if (!is_human_found)
				is_first_human = true;
			is_human_found = true;
		}

		t_creature_stack_set const&          stacks = build_creature_stack_set(*this, player_number);
		t_creature_stack_set::const_iterator end = stacks.end();
		t_creature_stack_set::const_iterator i = stacks.begin();

		for (; i != end; i++)
		{
			t_creature_stack const& stack = **i;

			if (stack.get_hero() != NULL)
			{
				t_hero const&                        hero = *stack.get_hero();
				t_counted_ptr<t_hero_carryover_data> hero_data = new t_hero_carryover_data;

				hero_data->set_player_color(player.get_color());
				hero.store(*hero_data);
				strip_extra_artifacts(*hero_data, m_carry_out_artifacts);
				if (is_first_human || m_can_choose_position)
					m_carry_out_data->add_for_human(hero_data);
				else
					m_carry_out_data->add(hero_data, player.get_color());
			}
			else if (is_first_human || m_can_choose_position)
			{
				assert(stack.get_creature() != NULL);

				t_creature const& creature = *stack.get_creature();

				add_artifacts_to_carryover_data(creature, m_carry_out_artifacts, player,
                                    *m_carry_out_data);
			}
		}
	}
}

bool t_adventure_map::has_empty_boat(t_player const& player)
{
	std::list<t_counted_ptr<t_army> >::const_iterator i;
	std::list<t_counted_ptr<t_army> >::const_iterator end = m_armies.end();

	for (i = m_armies.begin(); i != end; i++)
	{
		t_counted_ptr<t_army> army = *i;

		if (army->is_boat() && army->empty() && army->get_owner() == &player)
			return true;
	}
	return false;
}

t_counted_const_ptr<t_carryover_data> t_adventure_map::get_carry_in_data()
{
	return m_carry_in_data;
}

// Never called.
t_carryover_data const* t_adventure_map::get_carry_out_data() const
{
	return m_carry_out_data.get();
}

// Never called.
t_carryover_data* t_adventure_map::get_carry_out_data()
{
	return m_carry_out_data.get();
}

bool t_adventure_map::is_game_over()
{
	return m_game_over || m_map_window == NULL || !m_map_window->get_frame()->is_open();
}

i32 t_adventure_map::get_team_lighthouse_count(i32 player_number) const
{
	if (player_number < 0)
		return 0;

	i32             count = 0;
	t_player const& player = *m_players[player_number];
	i32             team = player.get_team();

	for (i32 i = 0; i < m_players.size(); i++)
	{
		if (m_players[i]->get_team() == team)
			count += m_players[i]->get_lighthouse_count();
	}
	return count;
}

void t_adventure_map::begin_neutral_turn()
{
	for (i32 object_id = get_first_object_id(); object_id != k_no_object; object_id = get_next_object_id(object_id))
	{
		t_adventure_object& object = get_adv_object(object_id);

		if (object.get_owner() == NULL)
			object.on_begin_turn();
	}
}

i32 t_adventure_map::get_next_player(i32 number) const
{
	while (true)
	{
		number = (number + 1) % m_players.size();
		if (!m_players[number]->is_eliminated())
			break;
		if (number == m_current_player_number)
			break;
	}
	return number;
}

i32 t_adventure_map::get_next_player() const
{
	return get_next_player(m_current_player_number);
}

i32 t_adventure_map::get_next_human_player() const
{
	i32 number = m_current_player_number;

	do
	{
		number = (number + 1) % m_players.size();
	} while ((m_players[number]->is_eliminated() || m_players[number]->is_computer()) && number != m_current_player_number);
	return number;
}

void t_adventure_map::process_day_end(t_adventure_frame* frame)
{
	m_is_neutral_turn = true;
	get_ai().do_neutral_player();
	if (is_game_over())
		return;
	for (i32 object_id = get_first_object_id(); object_id != k_no_object; object_id = get_next_object_id(object_id))
	{
		t_adventure_object& object = get_adv_object(object_id);

		if (object.get_owner() == NULL)
			object.on_end_turn();
	}
	m_is_neutral_turn = false;
	set_current_player(get_next_player());

	t_flag_guard guard(m_is_processing_new_day);

	frame->net_send_hold_updates(true);
	process_new_day();
	frame->net_send_hold_updates(false);
	frame->set_day(get_day());
	if (get_winning_team() != k_no_team)
		decrement_victory_timer();
}

void t_adventure_map::set_next_player(t_adventure_frame* frame)
{
	i32 old_player_number = m_current_player_number;
	i32 player_number = get_next_player();

	if (player_number <= old_player_number)
	{
		begin_neutral_turn();
		process_day_end(frame);
		return;
	}
	set_current_player(player_number);
}

// Retail bug: if an army without an owner began the saved combat, the next day begins here, but
// nobody does for the next player what do_end_turn() does. A human gets no start_human_turn(): the
// timed events of that day, the caravans, the messages, the limit of the turn and the automatic
// save are lost. See t_saved_combat::launch.
void t_adventure_map::resume_turn(t_adventure_frame* frame)
{
#if HOMM4_FIX_BUGS
	if (m_is_neutral_turn)
	{
		process_day_end(frame);
		if (is_game_over())
			return;
		// The day that has begun needs what do_end_turn() does for its first player after
		// set_next_player(). A player at another computer is left as before: start_saved_game()
		// begins the playback for that one.
		if (get_current_player().is_local())
		{
			get_current_player().on_begin_turn();
			frame->do_end_turn(true);
			return;
		}
	}
#else
	if (m_is_neutral_turn)
		process_day_end(frame);
#endif
	if (is_game_over())
		return;

	t_player& player = get_current_player();

	if (player.is_computer())
	{
		get_ai().do_turn(frame);
		if (!is_game_over())
			frame->do_end_turn(false);
	}
}

std::bitset<k_spell_count> t_adventure_map::select_spells(std::bitset<k_spell_count> const& spells) const
{
	std::bitset<k_spell_count> result;

	if (spells.none())
		return spells;

	t_spell spell;

	for (spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (spells.test(spell))
			break;
	}

	i32 lowest_count = m_spell_counts[spell];

	for (; spell < k_spell_count; enum_incr(spell))
	{
		if (!spells.test(spell))
			continue;
		if (lowest_count > m_spell_counts[spell])
			lowest_count = m_spell_counts[spell];
	}
	for (spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (!spells.test(spell))
			continue;
		if (m_spell_counts[spell] > lowest_count)
			continue;
		result.set(spell);
	}
	return result;
}

void t_adventure_map::add_defeated_hero(t_hero* hero)
{
	t_counted_ptr<t_hero> defeated_hero = hero;

	if (std::find(m_defeated_heroes.begin(), m_defeated_heroes.end(), defeated_hero) == m_defeated_heroes.end())
		m_defeated_heroes.push_back(defeated_hero);
	else
		assert(false);
}

void t_adventure_map::store_map_score(i32 score, i32 days)
{
	assert(is_multi_scenario());
	if (m_carry_out_data == NULL)
		m_carry_out_data = new t_carryover_data;
	assert(m_carry_out_data->get_scenario_score_count() == get_map_number());
	m_carry_out_data->add_scenario_score(score, days);
}

bool t_adventure_map::is_password_protected() const
{
	return m_password_protected;
}

i32 t_adventure_map::get_expansion_version() const
{
	return m_expansion;
}
