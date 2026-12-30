#include "precompiled.h"

#include "adventure_object.h"

#include <math.h>

#include "abstract_adventure_map.h"
#include "adv_object_icon_type.h"
#include "adventure_ai.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "adventure_path_finder.h"
#include "adventure_sounds.h"
#include "army.h"
#include "army_array.h"
#include "creature_array.h"
#include "creature_array_wrapper.h"
#include "creature_stack.h"
#include "direction.h"
#include "enum_operators.h"
#include "footprint.h"
#include "function_handler.h"
#include "handler.h"
#include "hero.h"
#include "map_renderer.h"
#include "map_segment_overlay.h"
#include "mini_map_renderer.h"
#include "options.h"
#include "player.h"
#include "streambuf_operators.h"
#include "tile_visibility_data.h"
#include "vector_set.h"
#include "visibility_point.h"

// Evidence: the places of the asserts and the lengths of their conditions are those of the debug
// build, the words are ours.

namespace
{

struct t_find_adjacent_space_helper_data
{
	t_adventure_map const*                     map;
	t_creature_array const*                    army;
	bool                                       at_sea;
	t_handler_2<t_adv_map_point const&, bool&> filter;
};

class t_find_nearby_space_scanner
{
public:
	bool find_nearby_space(t_adv_map_point& result, t_adventure_path_finder& finder, t_creature_array const& army);

private:
	void pathfinder_callback(t_adventure_path_point const& point, bool& done);

	t_creature_array const* m_army;
	t_adv_map_point*        m_result;
	bool                    m_found;
	t_adventure_map const*  m_map;
};

}

VA(0x004f93b0, 0xdf)
t_adventure_object::t_adventure_object()
{
	m_global_id = k_no_global_id;
	m_map = NULL;
	m_map_id = k_no_object;
	m_floating = false;
	m_move_count = 0;
	m_event_recordable = true;
}

VA(0x004f9490, 0x9f)
t_adventure_object::~t_adventure_object()
{
	stop_owner_sound(this);
}

VA(0x004f9530, 0x14)
std::auto_ptr<t_abstract_adv_object> t_adventure_object::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(NULL);
}

void t_adventure_object::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                          t_adventure_frame* frame)
{
}

VA(0x004f9550, 0x4)
bool t_adventure_object::is_event_recordable() const
{
	return m_event_recordable;
}

VA(0x004f9560, 0xa)
void t_adventure_object::set_event_recordable(bool recordable)
{
	m_event_recordable = recordable;
}

VA(0x004f9570, 0x1b)
std::string t_adventure_object::get_balloon_help() const
{
	return get_name();
}

void t_adventure_object::initialize(t_adventure_map& map)
{
}

bool t_adventure_object::is_bridge() const
{
	return false;
}

bool t_adventure_object::is_ramp() const
{
	return false;
}

VA(0x004f9590, 0x16a)
void t_adventure_object::place(t_adventure_map& map, t_adv_map_point const& point)
{
	assert(&map != NULL);
	update_state();
	m_floating = false;
	m_map = &map;
	m_position = point;
	if (m_global_id == k_no_global_id)
		m_global_id = map.get_new_global_adventure_id();
	m_map_id = map.place_object(this, point);
	set_adventure_manager_for_memory_cache(m_map);

	t_player* owner = get_owner();

	if (owner != NULL)
	{
		int                              team = owner->get_team();
		t_vector_set<t_visibility_point> changes;

		map.increase_visibility(team, m_position, get_footprint().get_size(), get_scouting_range(), get_attack_range(),
		                        get_anti_stealth_level(), changes);
		if (!changes.empty())
			map.on_visibility_changed(team, m_position.level, changes);
	}
}

bool t_adventure_object::preplacement(t_adventure_map& map, int pass)
{
	return false;
}

VA(0x004f9700, 0x17)
void t_adventure_object::destroy()
{
	if (m_map != NULL && m_map_id >= 0)
		m_map->remove_object(this);
}

VA(0x004f9720, 0x8)
void t_adventure_object::on_adventure_map_destruction()
{
	m_map = NULL;
}

VA(0x004f9730, 0xe8)
void t_adventure_object::on_removed()
{
	assert(m_map_id >= 0);
	m_map_id = k_no_object;

	t_player* owner = get_owner();

	if (owner != NULL)
	{
		assert(m_map != NULL);

		int                              team = owner->get_team();
		t_vector_set<t_visibility_point> changes;

		m_map->remove_visibility(team, m_position, get_footprint().get_size(), get_scouting_range(), changes);
		if (!changes.empty())
			m_map->on_visibility_changed(team, m_position.level, changes);
	}
}

int t_adventure_object::get_scouting_range() const
{
	return 0;
}

int t_adventure_object::get_version() const
{
	return 0;
}

VA(0x004f9820, 0x4a)
void t_adventure_object::on_move_begin()
{
	if (!is_on_map())
		return;
	if (m_move_count++ > 0)
		return;
	t_map_renderer::on_moving_adv_object(*m_map, m_map_id);
	t_mini_map_renderer::on_moving_adv_object(*m_map, m_map_id);
	float_object();
}

VA(0x004f9870, 0x4c)
void t_adventure_object::on_move_end()
{
	if (!is_on_map())
		return;
	if (m_move_count == 0 || --m_move_count > 0)
		return;
	sink_object();
	t_map_renderer::on_adv_object_moved(*m_map, m_map_id);
	t_mini_map_renderer::on_adv_object_moved(*m_map, m_map_id);
}

VA(0x004f98c0, 0x257)
void t_adventure_object::move(t_adv_map_point const& point)
{
	t_adv_map_point old_position = m_position;

	if (point == old_position)
		return;
	on_move_begin();
	m_position = point;

	t_player* owner = get_owner();

	if (owner != NULL)
	{
		assert(m_map != NULL);

		int                              team = owner->get_team();
		t_map_point_2d                   size = get_footprint().get_size();
		t_vector_set<t_visibility_point> changes;

		m_map->remove_visibility(team, old_position, size, get_scouting_range(), changes);
		if (m_position.level != old_position.level && !changes.empty())
		{
			m_map->on_visibility_changed(team, old_position.level, changes);
			changes.clear();
		}
		m_map->increase_visibility(team, m_position, size, get_scouting_range(), get_attack_range(),
		                           get_anti_stealth_level(), changes);
		if (!changes.empty())
			m_map->on_visibility_changed(team, m_position.level, changes);
	}
	on_move_end();
}

bool t_adventure_object::is_triggered_by(t_creature_array const& army) const
{
	return true;
}

bool t_adventure_object::blocks_army(t_creature_array const& army, t_path_search_type search_type) const
{
	return false;
}

void t_adventure_object::left_double_click(t_mouse_event const& event, t_adventure_frame* frame)
{
}

void t_adventure_object::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
}

void t_adventure_object::update_state()
{
}

void t_adventure_object::preprocess_new_day()
{
}

void t_adventure_object::process_new_day()
{
}

VA(0x004f9b20, 0xba)
bool t_adventure_object::get_trigger_cell(t_adv_map_point& result) const
{
	t_footprint const& footprint = get_footprint();
	t_map_point_2d     point;
	t_map_point_2d     size = footprint.get_size();

	for (point.row = 0; point.row < size.row; point.row++)
	{
		for (point.column = 0; point.column < size.column; point.column++)
		{
			if (footprint.is_trigger_cell(point))
			{
				result = m_position + point;
				return true;
			}
		}
	}
	return false;
}

VA(0x004f9be0, 0x2b6)
bool t_adventure_object::scan_adjacent_spaces(t_handler_3<t_adv_map_point const&, t_adv_map_point const&, bool&> handler,
                                              t_adv_map_point& result) const
{
	if (m_map == NULL)
		return false;

	static t_map_point_2d const* offsets = get_direction_offsets();

	t_footprint const& footprint = get_footprint();
	t_adv_map_point    position;
	t_adv_map_point    adjacent_position;
	t_map_point_2d     point;
	// Chosen for the match, not proven: the debug build has two points more here that nothing
	// reads; the names are ours.
	t_map_point_2d     cell;
	t_map_point_2d     size = footprint.get_size();
	t_map_point_2d     trigger;
	t_map_point_2d     offset;
	t_direction        direction;

	for (point.row = 0; point.row < size.row; point.row++)
	{
		for (point.column = 0; point.column < size.column; point.column++)
		{
			if (!footprint.is_trigger_cell(point))
				continue;
			position = m_position + point;
			for (direction = t_direction(0); direction < k_direction_count; enum_incr(direction))
			{
				offset = offsets[direction];
				adjacent_position = position + offset;
				if (!m_map->is_valid(adjacent_position))
					continue;
				if (m_map->is_ramp_open(m_position + point, direction))
					adjacent_position.on_bridge = !adjacent_position.on_bridge;
				if (m_map->get_trigger_object(adjacent_position, static_cast<t_direction>((direction - 4) & 7), NULL) == NULL)
					continue;

				bool found = false;

				handler(adjacent_position, position, found);
				if (found)
				{
					result = adjacent_position;
					return true;
				}
			}
		}
	}
	return false;
}

VA(0x004f9ea0, 0x94)
bool t_adventure_object::find_adjacent_space(t_adv_map_point& result, t_creature_array const& army,
                                             t_handler_2<t_adv_map_point const&, bool&> filter) const
{
	return find_adjacent_space(result, army, army.is_boat(), filter);
}

VA(0x004fa120, 0x117)
static void find_adjacent_space_helper(t_adv_map_point const& point, bool& found, t_find_adjacent_space_helper_data& data)
{
	if (!data.map->is_open(point, *data.army))
		return;
	if ((!point.on_bridge && data.map->is_ocean(point)) != data.at_sea)
		return;
	if (data.map->get_adv_tile(point).has_ramp() && !point.on_bridge)
		return;

	bool is_excluded = false;

	data.filter(point, is_excluded);
	if (is_excluded)
		return;
	found = true;
}

VA(0x004f9f40, 0x1db)
bool t_adventure_object::find_adjacent_space(t_adv_map_point& result, t_creature_array const& army, bool at_sea,
                                             t_handler_2<t_adv_map_point const&, bool&> filter) const
{
	t_find_adjacent_space_helper_data data;

	data.map = m_map;
	data.army = &army;
	data.at_sea = at_sea;
	data.filter = filter;

	t_handler_3<t_adv_map_point const&, bool&, t_find_adjacent_space_helper_data&> helper
	    = function_3_handler(find_adjacent_space_helper);
	t_handler_2<t_adv_map_point const&, bool&> handler = add_3rd_argument<t_adv_map_point const&, bool&, t_find_adjacent_space_helper_data&>(helper, data);

	t_handler_3<t_adv_map_point const&, t_adv_map_point const&, bool&> scan_handler
	    = new t_discard_2nd_handler_3<t_adv_map_point const&, t_adv_map_point const&, bool&>(handler);

	return scan_adjacent_spaces(scan_handler, result);
}

bool t_find_nearby_space_scanner::find_nearby_space(t_adv_map_point& result, t_adventure_path_finder& finder,
                                                    t_creature_array const& army)
{
	m_map = finder.get_map();
	m_army = &army;
	m_found = false;
	m_result = &result;
	finder.handler_based_search(bound_handler(*this, &t_find_nearby_space_scanner::pathfinder_callback));
	return m_found;
}

VA(0x004fa260, 0x17b)
void t_find_nearby_space_scanner::pathfinder_callback(t_adventure_path_point const& point, bool& done)
{
	done = false;
	if (!m_map->is_open(point, *m_army))
		return;
	if ((!point.on_bridge && m_map->is_ocean(point)) != m_army->is_boat())
		return;
	if (m_map->get_adv_tile(point).has_ramp() && !point.on_bridge)
		return;
	// A cell where the army can be attacked is taken only if there is no other.
	if (!point.enemy_near || !m_found)
	{
		m_found = true;
		*m_result = point;
		if (!point.enemy_near)
			done = true;
	}
}

VA(0x004fa3e0, 0x2cd)
bool t_adventure_object::find_nearby_space(t_adv_map_point& result, t_creature_array const& army) const
{
	if (m_map == NULL)
		return false;

	t_adventure_path_finder                 finder(*m_map);
	t_counted_ptr<t_creature_array_wrapper> army_clone
		= new t_creature_array_wrapper(m_map, army.get_owner_number(), k_creature_array_wrapper_movement);
	int                                     index;

	for (index = 0; index < t_creature_array::k_size; index++)
		army_clone->add(army[index].clone(), t_creature_array::k_any_slot);
	if (!start_object_adjacent_pathfind(finder, *this, *army_clone, k_path_search_nearby_space,
	                                    bound_handler(*army_clone, &t_creature_array_wrapper::set_position)))
		return false;

	t_find_nearby_space_scanner scanner;

	return scanner.find_nearby_space(result, finder, army);
}

VA(0x004fa6b0, 0x20)
t_bitmap_cursor const& t_adventure_object::get_cursor(t_adventure_map_window const& window, t_army const* army) const
{
	return window.get_activate_cursor();
}

VA(0x004fa6d0, 0xf)
t_adventure_map_window* t_adventure_object::get_map_window() const
{
	if (m_map == NULL)
		return NULL;
	return m_map->get_map_window();
}

VA(0x004fa6e0, 0x1a)
t_adventure_frame* t_adventure_object::get_adventure_frame() const
{
	t_adventure_map_window* window = get_map_window();

	if (window == NULL)
		return NULL;
	return window->get_frame();
}

VA(0x004fa700, 0x8)
t_adventure_ai const* t_adventure_object::get_ai() const
{
	return &m_map->get_ai();
}

VA(0x004fa710, 0x4)
t_adventure_map* t_adventure_object::get_map() const
{
	return m_map;
}

VA(0x004fa720, 0x18)
void t_adventure_object::float_object()
{
	if (m_floating)
		return;
	m_floating = true;
	m_map->float_object(m_map_id);
}

VA(0x004fa740, 0x18)
void t_adventure_object::sink_object()
{
	if (!m_floating)
		return;
	m_floating = false;
	m_map->sink_object(m_map_id);
}

VA(0x004fa760, 0x40)
bool t_adventure_object::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	unsigned short version = get<unsigned short>(stream);

	return version == 0;
}

bool t_adventure_object::is_removable() const
{
	return false;
}

VA(0x004fa7a0, 0x4)
bool t_adventure_object::uses_bridge_heights() const
{
	return m_position.on_bridge;
}

// Marks what the object sees with its power to see hidden armies. In the square that it can attack
// this power is one level higher.
//
// Distances are doubled, so that the middle of each object is a whole number: that of cell 3 is
// 3 * 2 + 1 = 7, that of the cells 3 and 4 is 3 * 2 + 2 = 8.
//
// An army on one cell (@) with a scouting range of 4 sees o and #, and can attack those of #:
//
//     . . . . . o . . . . .
//     . . . o o o o o . . .
//     . . o # # # # # o . .
//     . . o # # # # # o . .
//     . o o # # @ # # o o .
//     . . o # # # # # o . .
//     . . o # # # # # o . .
//     . . . o o o o o . . .
//     . . . . . o . . . . .
VA(0x004fa7b0, 0x3b4)
void t_adventure_object::mark_visibility(int level, t_map_segment_overlay<t_tile_visibility_data>& overlay) const
{
	// Evidence: place and length of the assertion are those of the debug build. It asks a
	// function of t_adv_object_map_info for a pointer or a number; which one is ours.
	assert(get_owner() != NULL);
	if (!is_on_map() || m_position.level != level)
		return;
	assert(m_map != NULL);

	int scouting_range = get_scouting_range();

	if (scouting_range == 0)
		return;

	t_skill_mastery anti_stealth = get_anti_stealth_level();
	int             range_squared = scouting_range * scouting_range * 4;
	t_map_point_2d  size = get_footprint().get_size();
	t_map_point_2d  position = m_position;
	t_map_point_2d  center = position * 2 + size;
	t_map_rect_2d   rect = get_visibility_rect(center, scouting_range, m_map->get_size());

	t_map_rect_2d const& extent = overlay.get_extent();

	if (intersect(rect, extent))
	{
		rect = intersection(rect, extent);

		t_map_point_2d point;

		for (point.row = rect.top_left.row; point.row < rect.bottom_right.row; point.row++)
		{
			int start = m_map->get_row_start(point.row);

			if (start < rect.top_left.column)
				start = rect.top_left.column;

			int end = m_map->get_row_end(point.row);

			if (end > rect.bottom_right.column)
				end = rect.bottom_right.column;
			for (point.column = start; point.column < end; point.column++)
			{
				int row_distance = point.row * 2 - center.row + 1;
				int column_distance = point.column * 2 - center.column + 1;
				int distance_squared = row_distance * row_distance + column_distance * column_distance;

				if (distance_squared <= range_squared)
				{
					t_tile_visibility_data& data = overlay[point];

					if (!data.is_visible() || data.get_anti_stealth() < anti_stealth)
						data = t_tile_visibility_data(anti_stealth);
				}
			}
		}
	}

	int attack_range = get_attack_range();

	if (attack_range == 0)
		return;
	if (anti_stealth < k_mastery_grandmaster)
		enum_incr(anti_stealth);
	rect = t_map_rect_2d(m_position, size);
	rect.top_left -= t_map_point_2d(attack_range, attack_range);
	if (rect.top_left.row < 0)
		rect.top_left.row = 0;
	if (rect.top_left.column < 0)
		rect.top_left.column = 0;
	rect.bottom_right += t_map_point_2d(attack_range, attack_range);

	int map_size = m_map->get_size();

	if (rect.bottom_right.row > map_size)
		rect.bottom_right.row = map_size;
	if (rect.bottom_right.column > map_size)
		rect.bottom_right.column = map_size;
	if (intersect(rect, extent))
	{
		rect = intersection(rect, extent);

		t_map_point_2d point;

		for (point.row = rect.top_left.row; point.row < rect.bottom_right.row; point.row++)
		{
			int start = m_map->get_row_start(point.row);

			if (start < rect.top_left.column)
				start = rect.top_left.column;

			int end = m_map->get_row_end(point.row);

			if (end > rect.bottom_right.column)
				end = rect.bottom_right.column;
			for (point.column = start; point.column < end; point.column++)
			{
				t_tile_visibility_data& data = overlay[point];

				if (!data.is_visible() || data.get_anti_stealth() < anti_stealth)
					data = t_tile_visibility_data(anti_stealth);
			}
		}
	}
}

VA(0x004fab70, 0x1ee)
void t_adventure_object::on_owner_changed(int new_player_number, int old_player_number)
{
	assert(new_player_number != old_player_number);
	if (is_on_map())
	{
		t_adventure_map* map = get_map();

		assert(map != NULL);

		int old_team;
		int new_team;

		if (old_player_number < 0)
			old_team = k_no_team;
		else
			old_team = map->get_player(old_player_number).get_team();
		if (new_player_number < 0)
			new_team = k_no_team;
		else
			new_team = map->get_player(new_player_number).get_team();
		if (new_team != old_team)
		{
			t_map_point_2d  size = get_footprint().get_size();
			int             scouting_range = get_scouting_range();
			int             attack_range = get_attack_range();
			t_skill_mastery anti_stealth = get_anti_stealth_level();

			if (old_team >= 0)
			{
				t_vector_set<t_visibility_point> changes;

				map->remove_visibility(old_team, m_position, size, scouting_range, changes);
				if (!changes.empty())
					map->on_visibility_changed(old_team, m_position.level, changes);
			}
			if (new_team >= 0)
			{
				t_vector_set<t_visibility_point> changes;

				map->increase_visibility(new_team, m_position, size, scouting_range, attack_range, anti_stealth, changes);
				if (!changes.empty())
					map->on_visibility_changed(new_team, m_position.level, changes);
			}
		}
	}
}

VA(0x004fad60, 0x12e)
void t_adventure_object::on_scouting_range_changed(int new_range, int old_range)
{
	assert(new_range != old_range);
	if (is_on_map())
	{
		t_player* owner = get_owner();

		if (owner != NULL)
		{
			t_adventure_map* map = get_map();

			assert(map != NULL);

			int                              team = owner->get_team();
			t_map_point_2d                   size = get_footprint().get_size();
			t_vector_set<t_visibility_point> changes;

			if (new_range < old_range)
				map->remove_visibility(team, m_position, size, old_range, changes);
			else
				map->increase_visibility(team, m_position, size, new_range, get_attack_range(), get_anti_stealth_level(),
				                         changes);
			if (!changes.empty())
				map->on_visibility_changed(team, m_position.level, changes);
		}
	}
}

bool t_adventure_object::process_timed_events(t_adventure_map& map, bool new_day)
{
	return false;
}

bool t_adventure_object::process_continuous_events(t_adventure_map& map)
{
	return false;
}

bool t_adventure_object::process_triggerable_events(t_adventure_map& map, std::string const& name)
{
	return false;
}

// Dead in retail (never called).
bool t_adventure_object::is_under_fog_of_war(int team) const
{
	return is_on_map() && ::is_under_fog_of_war(*m_map, team, m_position, get_footprint().get_size());
}

bool t_adventure_object::is_under_shroud(int team) const
{
	return is_on_map() && ::is_under_shroud(*m_map, team, m_position, get_footprint().get_size());
}

VA(0x004fae90, 0x29)
bool t_adventure_object::hidden_by_fog_of_war(int team) const
{
	return team >= 0 && !is_visible_to(team);
}

VA(0x004faec0, 0x69)
bool t_adventure_object::hidden_by_shroud(int team) const
{
	return get_enable_shroud() && team >= 0 && is_under_shroud(team);
}

void t_adventure_object::pathing_destination_query(t_adventure_path_point const& point, t_adventure_path_finder& finder) const
{
}

VA(0x004faf30, 0x4)
t_adventure_object* t_adventure_object::get_adventure_object()
{
	return this;
}

void t_adventure_object::on_begin_turn()
{
}

void t_adventure_object::on_end_turn()
{
}

void t_adventure_object::on_event_record_start()
{
}

t_adv_object_icon_type t_adventure_object::get_icon_type() const
{
	return k_adv_object_icon_none;
}

void t_adventure_object::on_combat_end(t_army* army, t_combat_result result, t_creature_array* losses,
                                       t_adventure_frame* frame)
{
}

bool t_adventure_object::trigger_event(t_army& army)
{
	return false;
}

int t_adventure_object::get_attack_range() const
{
	return 0;
}

t_skill_mastery t_adventure_object::get_anti_stealth_level() const
{
	return k_mastery_none;
}

// The best scouting skill of the player's heroes that have the object in their range, and at least
// master with the spell Visions. Objects of the own team are known fully.
VA(0x004faf40, 0x2b9)
t_skill_mastery t_adventure_object::get_information_level() const
{
	t_adventure_map* map = get_map();
	t_player&        player = map->get_local_player();
	t_adv_map_point  position;

	if (!get_trigger_cell(position))
		return k_mastery_none;

	t_adventure_tile& tile = map->get_adv_tile(position);
	int               team = player.get_team();

	if (tile.get_visibility(team) < k_tile_visible)
		return k_mastery_none;
	if (same_team(&player, get_owner()))
		return k_mastery_grandmaster;

	t_army_array const& armies = *player.get_armies();
	t_skill_mastery     result = k_mastery_none;
	int                 i;
	int                 j;

	for (i = 0; i < armies.size(); i++)
	{
		t_army const&        army = *armies[i];
		t_level_map_point_2d army_position = army.get_position();

		if (army_position.level != position.level)
			continue;

		double army_distance = distance(army_position - position);

		for (j = 0; j < t_creature_array::k_size; j++)
		{
			t_hero const* hero = army[j].get_hero();

			if (hero == NULL || hero->is_dead())
				continue;
			if (hero->compute_scouting_range() < army_distance)
				continue;

			t_skill_mastery level = hero->get_skill(k_skill_scouting);

			if (level < k_mastery_master && hero->is_spell_active(k_spell_visions))
				level = k_mastery_master;
			if (result < level)
				result = level;
		}
	}
	return result;
}
