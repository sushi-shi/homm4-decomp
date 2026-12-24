#include "precompiled.h"

#include "adventure_map.h"

#include <list>

#include "adv_object_type.h"
#include "adv_subterranean_gate.h"
#include "adventure_object.h"
#include "army.h"
#include "artifact_properties.h"
#include "creature.h"
#include "direction.h"
#include "enum_operators.h"
#include "hero.h"
#include "hero_carryover_data.h"
#include "hero_portrait.h"
#include "map_header.h"
#include "map_rect_2d.h"
#include "object_registration.h"
#include "owned_adv_object.h"
#include "owned_array.h"
#include "player_setup.h"
#include "progress_handler.h"
#include "abstract_script_action.h"
#include "spell_properties.h"
#include "streambuf_operators.h"
#include "town_list.h"
#include "visibility_point.h"
#include "va.h"

namespace
{
	unsigned int const k_first_global_id = 1;

	int const k_map_progress = 500000; // each of the big parts of the map counts as much as this many bytes

	// To the cell on the other side of each of the two edges that a tile counts for itself.
	DATA(0x00a99340)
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

	VA(0x004cab00, 0x30)
	int get_tile_version_from_map_version(int version)
	{
		if (version >= 26)
			return 4;
		if (version >= 19)
			return 3;
		if (version >= 8)
			return 2;
		if (version >= 6)
			return 1;
		return 0;
	}

	// Of the saved games before the events had a version of their own.
	VA(0x004cab30, 0x19c)
	bool read_old_timed_event(std::streambuf& stream, int version, t_global_timed_event& event)
	{
		int first_day = get<unsigned short>(stream);
		int interval = get<unsigned short>(stream);

		if (version >= 1)
		{
			get<bool>(stream);
			get<bool>(stream);
		}

		t_counted_ptr<t_abstract_script_action> script = t_abstract_script_action::reconstruct(stream, version);

		if (!script)
			return false;
		event.set_first_occurrence(first_day);
		event.set_recurrence_interval(interval);
		event.set_script(script);
		return true;
	}

	// The artifacts that a map is too old to know. Nobody has found them yet.
	VA(0x004cacd0, 0x8)
	void handle_used_artifacts(t_artifact_type artifact, bool& value)
	{
		value = false;
	}

	VA(0x004cace0, 0x36)
	void handle_allowed_artifacts(t_artifact_type artifact, bool& value)
	{
		value = !is_cut(artifact) && allowed_by_default(artifact);
	}

	typedef t_vector_set<t_map_point_2d>     t_map_point_set;
	typedef t_vector_set<t_visibility_point> t_visibility_point_set;

	// The points whose visibility differs from that on the map.
	VA(0x004cad20, 0x167)
	t_map_point_set build_visibility_difference_set(t_adventure_map const& map, int player_number, int level,
	                                                t_visibility_point_set const& points)
	{
		t_map_point_set                        result;
		t_visibility_point_set::const_iterator end = points.end();
		t_visibility_point_set::const_iterator i = points.begin();

		for (; i != end; i++)
		{
			assert(map.is_valid(*i));

			t_adventure_tile const& tile = map.get_adv_tile(t_level_map_point_2d(*i, level));
			t_tile_visibility       old_visibility = tile.get_visibility(player_number);

			if (i->get_visibility() != old_visibility)
				result.insert(*i);
		}
		return result;
	}

	// The points and all cells next to them.
	VA(0x004cae90, 0x194)
	t_map_point_set build_transition_test_set(t_adventure_map const& map, t_map_point_set const& points)
	{
		t_map_point_set                 result = points;
		t_map_point_set::const_iterator end = points.end();
		t_map_point_set::const_iterator i = points.begin();

		for (; i != end; i++)
		{
			assert(map.is_valid(*i));
			for (t_direction direction = t_direction(0); direction < k_direction_count; enum_incr(direction))
			{
				t_map_point_2d neighbor = *i + get_direction_offset(direction);

				if (map.is_valid(neighbor))
					result.insert(neighbor);
			}
		}
		return result;
	}

	// Those that a creature dwelling on the water, and an army there, may be replaced by.
	VA(0x004cb030, 0x78)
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
	                                     t_player_color color, t_carryover_data& carryover_data)
	{
		int count = creature.get_backpack_count();

		for (int i = 0; i < count; i++)
		{
			t_artifact const& artifact = creature.get_backpack_slot(i);

			if (allowed[artifact.get_icon()])
				carryover_data.add(artifact, color);
		}
	}

	// Leaves the hero only with the artifacts that go on to the next map.
	VA(0x004cb0d0, 0x297)
	void strip_extra_artifacts(t_hero_carryover_data& hero, t_artifact_set const& allowed)
	{
		for (t_artifact_slot slot = t_artifact_slot(0); slot < k_artifact_slot_count; enum_incr(slot))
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

	int compute_power(t_hero const& hero)
	{
		int power = 0;

		for (t_skill_type skill = t_skill_type(0); skill < k_skill_type_count; enum_incr(skill))
			power += hero.get_skill(skill) + 1;
		return power;
	}

	typedef t_vector_set<t_creature_stack*> t_creature_stack_set;

	// The stacks of the player, and its heroes in the prisons of the towns.
	VA(0x004cb4e0, 0x19c)
	t_creature_stack_set build_creature_stack_set(t_adventure_map const& map, int player_number)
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

	// Gives the artifacts of the map before to the best hero of each player, or to its best creatures.
	//
	// by_color: each player gets those that its color had. Else the first human player gets all.
	VA(0x004cb680, 0x2f6)
	void distribute_artifacts(t_carryover_data& carryover_data, t_adventure_map& map, bool by_color)
	{
		t_artifact_set const& allowed = map.get_carry_in_artifacts();

		carryover_data.take_artifacts_from_heroes(allowed);

		std::vector<t_carryover_artifact> artifacts = carryover_data.retrieve_artifacts(allowed);

		if (artifacts.empty())
			return;

		bool is_done = false;

		for (int player_number = 0; player_number < map.get_player_count(); player_number++)
		{
			if (!by_color && is_done)
				break;

			t_player& player = map.get_player(player_number);

			if (!by_color && player.is_computer())
				continue;
			is_done = true;

			t_creature_stack_set stacks = build_creature_stack_set(map, player_number);

			if (stacks.empty())
				continue;

			t_hero*                              best_hero = 0;
			int                                  best_power = 0;
			t_creature_stack_set::const_iterator end = stacks.end();
			t_creature_stack_set::const_iterator stack = stacks.begin();

			for (; stack != end; stack++)
			{
				t_hero* hero = (*stack)->get_hero();

				if (hero == 0)
					continue;

				int power = compute_power(*hero);

				if (best_hero == 0 || power > best_power)
				{
					best_hero = hero;
					best_power = power;
				}
			}
			if (best_hero != 0)
			{
				give_artifacts(*best_hero, artifacts, by_color, player.get_color());
				continue;
			}

			t_creature_stack* best_creature = 0;
			int               best_value = 0;

			for (stack = stacks.begin(); stack != end; stack++)
			{
				t_creature* creature = (*stack)->get_creature();

				if (creature == 0)
					continue;

				int value = creature->get_experience_value(-1);

				if (best_creature == 0 || value > best_value)
				{
					best_creature = creature;
					best_value = value;
				}
			}
			if (best_creature != 0)
				give_artifacts(*best_creature, artifacts, by_color, player.get_color());
		}
	}

	void mark_cell_as_impassable(t_adventure_map& map, t_adv_map_point point, t_adventure_tile& tile)
	{
		for (int i = 0; i < 2; i++)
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
	}

	VA(0x004cb980, 0x20f)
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

VA(0x004cbb90, 0x7a)
t_map_rect_2d get_visibility_rect(t_map_point_2d const& point, int size, int map_size)
{
	int top = (point.row - 2 * size) / 2;
	int left = (point.column - 2 * size) / 2;
	int bottom = (point.row + 2 * size + 1) / 2 + 1;
	int right = (point.column + 2 * size + 1) / 2 + 1;

	t_map_rect_2d result;

	result.right = right < map_size ? right : map_size;
	result.bottom = bottom < map_size ? bottom : map_size;
	result.left = left > 0 ? left : 0;
	result.top = top > 0 ? top : 0;
	return result;
}

namespace
{
	VA(0x004ced20, 0x46f)
	bool read_objects(std::streambuf& stream, t_object_position_list& objects, t_progress_handler* handler, int version)
	{
		int                  count = get<int>(stream);
		t_level_map_point_2d position;
		std::string          name;
		int                  progress;

		handler->increment(4);
		if (count > 0)
			progress = k_map_progress / count;
		while (count-- != 0)
		{
			t_counted_ptr<t_adventure_object> object;

			position.row = get<int>(stream);
			position.column = get<int>(stream);
			position.level = get<int>(stream);

			bool is_army = get<unsigned char>(stream) != 0;

			handler->increment(progress);
			if (!is_army)
			{
				if (!read_string16(stream, name))
					return false;

				t_counted_ptr<t_stationary_adventure_object> stationary_object;

				stationary_object = create_adv_object(name);
				if (version >= 14)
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
				if (version < 5)
				{
					if (!read_string16(stream, name))
						return false;
					if (version >= 4)
						get<short>(stream);
					continue;
				}
				object = new t_army;
			}
			if (version >= 4 && !object->read_from_map(stream, handler))
				return false;
			objects.push_back(t_object_position(object.get(), position));
		}
		return true;
	}
}

VA(0x004cf1c0, 0x277)
void t_adventure_map::read_heights(std::streambuf& stream, t_progress_handler* handler)
{
	int                         size = m_tiles.get_size();
	int                         level_count = m_tiles.get_levels();
	t_isometric_vertex_map<int> heights(size, 32, level_count, 0);
	t_level_map_point_2d        point;

	for (point.level = 0; point.level < level_count; point.level++)
	{
		for (point.row = 0; point.row < size + 1; point.row++)
		{
			int start = get_vertex_row_start(point.row);
			int end = get_vertex_row_end(point.row);

			for (point.column = start; point.column < end; point.column++)
				heights.get(point) = get<unsigned char>(stream);
			handler->increment(end - start);
		}
	}
	apply_height_map(heights);

	t_level_map_point_2d vertex_point;

	for (vertex_point.level = 0; vertex_point.level < level_count; vertex_point.level++)
	{
		for (vertex_point.row = 0; vertex_point.row < size + 1; vertex_point.row++)
		{
			int start = get_vertex_row_start(vertex_point.row);
			int end = get_vertex_row_end(vertex_point.row);

			for (vertex_point.column = start; vertex_point.column < end; vertex_point.column++)
			{
				t_adventure_tile_vertex& vertex = m_vertices.get(vertex_point);

				vertex.set_bridge_height(vertex.get_height());
			}
		}
	}
}

VA(0x004cfa90, 0x260)
bool t_adventure_map::read_timed_events_from_map(std::streambuf& stream, t_map_header const& header)
{
	int                  count = get<unsigned short>(stream);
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

VA(0x004cfcf0, 0x23d)
bool t_adventure_map::read_triggerable_events_from_map(std::streambuf& stream, t_map_header const& header)
{
	int                        count = get<unsigned short>(stream);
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

VA(0x004cff50, 0x23d)
bool t_adventure_map::read_continuous_events_from_map(std::streambuf& stream, t_map_header const& header)
{
	int                       count = get<unsigned short>(stream);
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

VA(0x004d0200, 0x280)
bool t_adventure_map::read_placed_events_from_map(std::streambuf& stream, t_map_header const& header)
{
	if (header.version < 12)
		return true;

	int                   count = get<unsigned short>(stream);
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
	for (t_obelisk_color color = t_obelisk_color(0); color < k_obelisk_color_count; enum_incr(color))
	{
		if (!m_obelisk_data[color].read_from_map(color, stream, header.version))
			return false;
	}
	return true;
}

VA(0x004d0530, 0x215)
bool t_adventure_map::read_player_data_body_from_map(std::streambuf& stream, t_map_header const& header)
{
	if (header.version >= 16)
	{
		int count = header.player_count;

		while (count != 0)
		{
			t_player_color color = static_cast<t_player_color>(get<unsigned char>(stream));
			int            number = 0;

			while (number < m_players.size() && m_players[number]->get_color() != color)
				number++;
			if (number >= m_players.size())
				return false;
			if (get<bool>(stream))
			{
				unsigned short max_level = get<unsigned short>(stream);

				m_players[number]->set_max_level(max_level);
			}
			else
				m_players[number]->clear_max_level();
			if (header.version < 23)
				m_players[number]->set_ai_importance(k_ai_importance_normal);
			else
				m_players[number]->set_ai_importance(static_cast<t_ai_importance>(get<unsigned char>(stream)));
			count--;
		}
	}
	return true;
}

VA(0x004d0750, 0x1c4)
bool t_adventure_map::read_allowed_artifacts_from_map(std::streambuf& stream, t_map_header const& header)
{
	bool is_changed = false;

	if (header.version >= 18)
		is_changed = get<unsigned char>(stream) != 0;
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

VA(0x004d0920, 0x2ed)
bool t_adventure_map::read_allowed_heroes_from_map(std::streambuf& stream, t_map_header const& header)
{
	bool is_changed = false;

	if (header.version >= 18)
		is_changed = get<unsigned char>(stream) != 0;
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
	bool is_changed = false;

	if (header.version >= 18)
		is_changed = get<unsigned char>(stream) != 0;
	if (is_changed)
	{
		if (!m_allowed_skills.read(stream))
			return false;
	}
	else
		m_allowed_skills = ~t_skill_set();
	return true;
}

VA(0x004d0c10, 0x2f3)
bool t_adventure_map::read_allowed_spells_from_map(std::streambuf& stream, t_map_header const& header)
{
	int  spell;
	bool is_changed = false;

	if (header.version >= 18)
		is_changed = get<unsigned char>(stream) != 0;
	if (is_changed)
	{
		unsigned short count = get<unsigned short>(stream);

		if (count > m_allowed_spells.size())
			return false;

		unsigned short               size = (count + 7) / 8;
		t_owned_array<unsigned char> data(new unsigned char[size]);

		if (!::read(stream, data.get(), size))
			return false;
		for (spell = 0; spell < count; spell++)
			m_allowed_spells.set(spell, data[spell / 8] >> spell % 8 & 1);
	}
	else
		spell = 0;
	for (; spell < m_allowed_spells.size(); spell++)
		m_allowed_spells.set(spell, is_teachable(static_cast<t_spell>(spell)));
	return true;
}

bool t_adventure_map::read_carryover_artifacts_from_map(std::streambuf& stream, t_map_header const& header)
{
	if (header.version >= 22)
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

VA(0x004d1080, 0x24f)
bool t_adventure_map::read_cut_scene_info_from_map(std::streambuf& stream, t_map_header const& header)
{
	if (header.version >= 24)
	{
		m_prologue = header.prologue;
		m_epilogue = header.epilogue;
	}
	else if (header.version >= 21)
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

bool t_adventure_map::read_ai_importance_maps_from_map(std::streambuf& stream, t_map_header const& header)
{
	if (header.version < 23)
	{
		m_artifact_importance.clear();
		m_spell_importance.clear();
		m_unknown_6b4.clear();
		return true;
	}
	return m_artifact_importance.read(stream) && m_spell_importance.read(stream) && m_unknown_6b4.read(stream);
}

void t_adventure_map::read_tile(std::streambuf& stream, t_adventure_tile& tile, t_level_map_point_2d const& point,
                                t_map_header const& header)
{
	tile.read(stream, get_tile_version_from_map_version(header.version));
}

// Evidence: in both builds the list "waiting" is destroyed before the objects are placed. A block that ends there, or a
// function of its own, would explain it. The debug map has no such function, so the list stands here in the plain form
// and is destroyed at the end. The debug build also has nine more bytes, the length of one x++, before the first ++object of
// the loop that places the objects. With a block all statements agree (98.24%).
VA(0x004d12d0, 0xca8)
bool t_adventure_map::read_from_map(std::streambuf& stream, t_campaign_file_ref const& campaign, int map_number,
                                    bool is_multi_scenario, bool can_choose_position, t_progress_handler* handler,
                                    t_player_setup const* setups, t_difficulty difficulty, int unknown_9f8,
                                    t_counted_ptr<t_carryover_data> carryover_data, bool guards_can_move,
                                    bool unknown_618)
{
	t_map_header header;

	m_global_id_factory.set_id_counter(k_first_global_id);
	m_guards_can_move = guards_can_move;
	m_unknown_618 = unknown_618;
	if (handler != 0)
		handler->increment_maximum(k_map_progress);
	if (!::read(stream, header, handler))
		return false;
	initialize(header.size, header.level_count, header.unknown_30, difficulty, unknown_9f8, header.expansion);
	m_victory_condition = header.victory_condition;
	m_loss_condition = header.loss_condition;
	m_carry_in_data = carryover_data;
	if (m_carry_in_data != 0)
	{
		m_carry_out_data = new t_carryover_data(*m_carry_in_data);
		if (is_multi_scenario && can_choose_position)
			m_carry_out_data->distribute_human_heroes();
	}
	else
		m_carry_out_data = 0;
	m_is_carry_out_data_stored = true;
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

	m_campaign = campaign;
	m_map_number = map_number;
	m_is_multi_scenario = is_multi_scenario;
	m_can_choose_position = can_choose_position;
	m_unknown_36c = header.unknown_30;
	m_day = 0;
	set_map_name(header.name);
	set_map_difficulty(static_cast<t_difficulty>(header.difficulty));
	set_map_description(header.description);

	for (point.level = 0; point.level < header.level_count; point.level++)
	{
		for (point.row = 0; point.row < header.size; point.row++)
		{
			point.column = m_tiles.get_row_start(point.row);

			t_adventure_tile* tile = &m_tiles.get(point);
			int               count = m_tiles.get_row_size(point.row);

			while (count-- != 0)
			{
				read_tile(stream, *tile, point, header);
				tile++;
			}
		}
	}
	if (header.version >= 2)
		read_heights(stream, handler);
	mark_lava_rivers(*this);

	t_object_position_list::iterator end = objects.end();
	t_object_position_list::iterator object;
	std::list<t_adventure_object*>   waiting;

	for (object = objects.begin(); object != end; ++object)
	{
		if (object->object->preplacement(*this, 0))
			waiting.push_back(object->object.get());
	}

	int pass = 1;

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

	for (object = objects.begin(); object != end; ++object)
		object->object->place(*this, t_adv_map_point(object->position, false));

	int id;

	for (id = get_first_object_id(); id != -1; id = get_next_object_id(id))
		get_adv_object(id).initialize(*this);
	for (t_player_color color = t_player_color(0); color < k_player_color_count; enum_incr(color))
	{
		m_loss_condition_strings[color] = header.loss_condition;
		m_victory_condition_strings[color] = header.victory_condition;
	}
	m_standard_victory_condition = header.unknown_64;
	if (m_standard_victory_condition)
	{
		if (which_team_owns_all_towns() == -1)
		{
			bool has_opponent = false;

			for (int i = 0; i < m_players.size(); i++)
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
	for (int i = 0; i < m_players.size(); i++)
	{
		m_players[i]->record_replay_shroud();
		if (m_players[i]->is_computer() && m_players[i]->has_lost())
			m_players[i]->eliminate();
	}
	choose_next_month_creature();
	start_event_record();
	t_adv_subterranean_gate::calculate_pairs(this);
	if (m_carry_out_data != 0)
		distribute_artifacts(*m_carry_out_data, *this, is_multi_scenario && can_choose_position);
	m_is_carry_out_data_stored = false;
	return true;
}

VA(0x004e4c50, 0x3e)
void t_adventure_map::start_event_record()
{
	m_is_recording_events = true;
	for (int id = m_first_object_id; id != -1; id = m_objects[id].next)
		get_adv_object(id).unknown_64();
}

VA(0x004e4c90, 0x8)
void t_adventure_map::stop_event_record()
{
	m_is_recording_events = false;
}

VA(0x004e5430, 0x33)
t_counted_ptr<t_carryover_data> t_adventure_map::build_carry_out_data()
{
	if (!m_is_carry_out_data_stored)
		store_carry_out_data();
	return m_carry_out_data;
}

// Takes from all players the heroes and artifacts that go on to the next map of the campaign.
VA(0x004e5470, 0x405)
void t_adventure_map::store_carry_out_data()
{
	if (m_carry_out_data == 0)
		m_carry_out_data = new t_carryover_data;
	m_is_carry_out_data_stored = true;

	bool is_human_found = false;

	for (int player_number = 0; player_number < get_player_count(); player_number++)
	{
		t_player& player = get_player(player_number);
		bool      is_first_human = false;

		if (!player.is_computer())
		{
			if (!is_human_found)
				is_first_human = true;
			is_human_found = true;
		}

		t_creature_stack_set                 stacks = build_creature_stack_set(*this, player_number);
		t_creature_stack_set::const_iterator end = stacks.end();
		t_creature_stack_set::const_iterator i = stacks.begin();

		for (; i != end; i++)
		{
			t_creature_stack& stack = **i;

			if (stack.get_hero() != 0)
			{
				t_hero const&                        hero = *stack.get_hero();
				t_counted_ptr<t_hero_carryover_data> hero_data = new t_hero_carryover_data;

				hero_data->set_player_color(player.get_color());
				hero.store(*hero_data);
				strip_extra_artifacts(*hero_data, m_carry_out_artifacts);
				if (!is_first_human && !m_can_choose_position)
					m_carry_out_data->add(hero_data, player.get_color());
				else
					m_carry_out_data->add_for_human(hero_data);
			}
			else if (is_first_human || m_can_choose_position)
			{
				t_creature const& creature = *stack.get_creature();

				add_artifacts_to_carryover_data(creature, m_carry_out_artifacts, player.get_color(),
				                                *m_carry_out_data);
			}
		}
	}
}

VA(0x004e5990, 0x20)
t_counted_ptr<t_carryover_data> t_adventure_map::get_carry_in_data()
{
	return m_carry_in_data;
}

VA(0x004e62e0, 0x7)
int t_adventure_map::get_expansion_version() const
{
	return m_expansion;
}
