// The battlefield: its cells, its creatures and what happens to them.
#include "precompiled.h"
#include "battlefield.h"

#include <string.h>

#include <algorithm>

#include "abstract_grail_data_source.h"
#include "animated_window.h"
#include "animation.h"
#include "animation_cache.h"
#include "attack_angle.h"
#include "attackable_obstacle.h"
#include "battlefield_metrics.h"
#include "battlefield_preset_map_in_game.h"
#include "battlefield_size.h"
#include "battlefield_terrain_map.h"
#include "battlefield_window.h"
#include "bitmap_group_cache.h"
#include "building_traits.h"
#include "button.h"
#include "cached_grail_data_source.h"
#include "castle_gate.h"
#include "combat_actor_model.h"
#include "combat_area_shader.h"
#include "combat_castle.h"
#include "combat_context.h"
#include "combat_creature.h"
#include "combat_footprint.h"
#include "combat_non_blocking_message_displayer.h"
#include "combat_object_model_cache.h"
#include "combat_obstacle_placer.h"
#include "combat_spell.h"
#include "combat_window.h"
#include "compound_object.h"
#include "counted_animation.h"
#include "creature_array.h"
#include "external_string.h"
#include "game_time.h"
#include "pointer_cache.h"
#include "random.h"
#include "scroll_menu.h"
#include "stationary_combat_object.h"
#include "terrain.h"
#include "timed_window.h"
#include "town.h"
#include "va.h"

VA(0x0055e0f0, 0x8d)
int get_area_attack_radius(t_combat_creature const& creature)
{
	switch (creature.get_creature_type())
	{
	case k_creature_catapult:
		return 80;
	case k_creature_cyclops:
	case k_creature_gargantuan:
	case k_creature_none:
		return 128;
	default:
		return 0;
	}
}

VA(0x0055e180, 0x23)
bool is_hero_or_catapult(t_combat_creature const& creature)
{
	t_creature_type type = creature.get_creature_type();

	if (type == k_creature_none || type == k_creature_catapult)
		return true;
	return false;
}

VA(0x0055e1b0, 0x28)
t_attack_angle const* t_attack_angle_list::get_closest() const
{
	t_attack_angle const* result = 0;
	const_iterator        angle = begin();
	const_iterator        stop = end();

	while (angle != stop)
	{
		if (result == 0 || angle->path_cost < result->path_cost)
			result = angle;
		++angle;
	}
	return result;
}

VA(0x0055e1e0, 0x28)
t_attack_angle const* t_attack_angle_list::get_farthest() const
{
	t_attack_angle const* result = 0;
	const_iterator        angle = begin();
	const_iterator        stop = end();

	while (angle != stop)
	{
		if (result == 0 || angle->path_cost > result->path_cost)
			result = angle;
		++angle;
	}
	return result;
}

VA(0x0055e210, 0x16c)
t_battlefield::t_missile_strike_data::t_missile_strike_data(bool is_physical_attack, t_combat_action_message const& message)
	: m_is_physical_attack(is_physical_attack), m_message(message)
{
}

VA(0x0055e380, 0x3)
bool t_battlefield::t_missile_strike_data::get_is_physical_attack() const
{
	return m_is_physical_attack;
}

VA(0x0055e390, 0x4)
t_combat_action_message const& t_battlefield::t_missile_strike_data::get_message() const
{
	return m_message;
}

DATA(0x00aa12b8)
static t_animation_cache const k_spell_cursor("cursor.combat.cast_spell");
DATA(0x00aa12b0)
static t_bitmap_group_cache const k_spell_cannot_cast_cursor("cursor.combat.no_cast");
DATA(0x00aa12a8)
static t_bitmap_group_cache const k_blocked_cursor("cursor.blocked");
DATA(0x00aa12a0)
static t_bitmap_group_cache const k_info_cursor("cursor.combat.info");
DATA(0x00aa1298)
static t_bitmap_group_cache const k_normal_cursor("cursor.combat.normal");
DATA(0x00aa1290)
static t_bitmap_group_cache const k_walk_cursor("cursor.combat.walk");
DATA(0x00aa1288)
static t_bitmap_group_cache const k_fly_cursor("cursor.combat.fly");
DATA(0x00aa1280)
static t_bitmap_group_cache const k_shoot_cursor("cursor.combat.shoot");
DATA(0x00aa1278)
static t_bitmap_group_cache const k_tower_cursor("cursor.combat.tower");

DATA(0x00aa11f8)
static t_bitmap_group_cache const k_melee_cursors[k_melee_cursor_count] =
{
	t_bitmap_group_cache("cursor.combat.melee.northeast"),
	t_bitmap_group_cache("cursor.combat.melee.east_northeast"),
	t_bitmap_group_cache("cursor.combat.melee.east"),
	t_bitmap_group_cache("cursor.combat.melee.east_southeast"),
	t_bitmap_group_cache("cursor.combat.melee.southeast"),
	t_bitmap_group_cache("cursor.combat.melee.south_southeast"),
	t_bitmap_group_cache("cursor.combat.melee.south"),
	t_bitmap_group_cache("cursor.combat.melee.south_southwest"),
	t_bitmap_group_cache("cursor.combat.melee.southwest"),
	t_bitmap_group_cache("cursor.combat.melee.west_southwest"),
	t_bitmap_group_cache("cursor.combat.melee.west"),
	t_bitmap_group_cache("cursor.combat.melee.west_northwest"),
	t_bitmap_group_cache("cursor.combat.melee.northwest"),
	t_bitmap_group_cache("cursor.combat.melee.north_northwest"),
	t_bitmap_group_cache("cursor.combat.melee.north"),
	t_bitmap_group_cache("cursor.combat.melee.north_northeast")
};

DATA(0x00aa1158)
static t_pointer_cache<t_combat_castle> const k_garrison_castle("garrison.garrison"); // for a place that is no town

static t_cached_ptr<t_combat_castle> get_castle(t_town const* town);
static t_cached_ptr<t_combat_castle> get_castle(t_town_image_level level, t_town_type type);
static void draw_moat(t_battlefield_terrain_map& map, int start, int end);
static void flatten_area(t_compound_object_model const& model, t_map_point_2d const& position, t_battlefield_terrain_map& map,
                         int height);

static void get_castle_objects(t_combat_castle const& castle, std::vector<t_combat_object_model_cache>& result, double scale)
{
	std::vector<t_combat_castle_item> const& items = castle.get_items();

	result.clear();
	result.reserve(items.size());
	for (int i = 0; i < items.size(); i++)
		result.push_back(get_combat_object_model_cache(items[i].model_name, scale));
}

static void flatten_castle(t_combat_castle const& castle, std::vector<t_cached_ptr<t_compound_object_model> > const& models,
                           t_battlefield_terrain_map& map, int height)
{
	std::vector<t_combat_castle_item> const& items = castle.get_items();

	for (int i = 0; i < items.size(); i++)
		flatten_area(*models[i], items[i].position, map, height);
}

// The first row before the castle.
static int find_castle_row(t_combat_castle const& castle, std::vector<t_cached_ptr<t_compound_object_model> > const& models)
{
	std::vector<t_combat_castle_item> const& items = castle.get_items();
	int                                      result = 0;
	t_cached_ptr<t_compound_object_model>    model;

	for (int i = 0; i < items.size(); i++)
	{
		model = models[i];

		t_map_point_2d position = items[i].position;
		int            row = (position.row >> 4) + model->get_footprint_size().row;

		if (row > result)
			result = row;
	}
	return result;
}

static int find_castle_inside_row(t_combat_castle const& castle, std::vector<t_cached_ptr<t_compound_object_model> > const& models)
{
	std::vector<t_combat_castle_item> const& items = castle.get_items();
	int                                      result = 0;

	for (int i = 0; i < items.size(); i++)
	{
		t_map_point_2d position = items[i].position;
		int            row = position.row >> 4;

		if (row > result)
			result = row;
	}
	return result;
}

VA(0x0055f840, 0x4b2)
t_battlefield::t_battlefield(t_creature_array* attacker, t_creature_array* defender, t_combat_escape_data const& escape_data, int seed)
	: t_idle_processor(0, 20), m_escape_data(&escape_data)
{
	m_view_size = compute_view_size_id(t_window::get_main_window()->get_client_rect().bottom_right());
	m_armies[0] = attacker;
	m_armies[1] = defender;
	initialize(seed);
}

VA(0x00560150, 0x633)
t_battlefield::t_battlefield(t_combat_context& context, t_screen_point const& view_size, t_battlefield_terrain_map& map,
                             t_combat_window* window,
                             std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > const& preset_maps, bool is_sea_battle,
                             t_combat_escape_data const* escape_data, int seed)
	: t_idle_processor(0, 20), m_map(map.get_size() * 2, 16, k_battlefield_size, t_battlefield_cell()),
	  m_vertices(map.get_size() * 2, 16, k_battlefield_size, t_battlefield_cell_vertex()), m_escape_data(escape_data),
	  m_view_size(compute_view_size_id(view_size))
{
	m_armies[0] = context.get_attacker();
	m_armies[1] = context.get_defender();
	initialize(seed);
	m_combat_window = window;
	m_is_sea_battle = is_sea_battle;
	m_castle_level = m_armies[1]->get_castle_level();

	t_town* town = context.get_town();

	m_is_town_battle = town != 0;

	t_cached_ptr<t_combat_castle> castle;
	t_town_type                   town_type;

	if (town != 0)
	{
		castle = get_castle(town);
		town_type = town->get_town_type();
	}
	else if (m_castle_level != k_town_image_village)
	{
		castle = k_garrison_castle.get();
		town_type = k_town_none;
	}
	initialize_map(context, map, castle, preset_maps, town_type);
	for (int i = 0; i < 2; i++)
	{
		m_magic_dampener_bonus[i] = m_armies[i]->get_magic_dampener_bonus();
		if (m_magic_dampener_bonus[i] < 0)
			m_magic_dampener_bonus[i] = 0;
		else if (m_magic_dampener_bonus[i] > 100)
			m_magic_dampener_bonus[i] = 100;
	}
}

VA(0x00560790, 0x39)
static t_cached_ptr<t_combat_castle> get_castle(t_town const* town)
{
	return get_castle(town->get_castle_level(), town->get_town_type());
}

VA(0x005607d0, 0x281)
static t_cached_ptr<t_combat_castle> get_castle(t_town_image_level level, t_town_type type)
{
	if (level == k_town_image_village)
		return t_cached_ptr<t_combat_castle>();

	static t_pointer_cache<t_combat_castle> s_castles[k_town_type_count][k_town_image_level_count - 1];
	static bool                             s_is_initialized = false;

	if (!s_is_initialized)
	{
		std::string name;

		s_is_initialized = true;
		for (int i = 0; i < k_town_type_count; i++)
		{
			for (int j = k_town_image_fort; j < k_town_image_level_count; j++)
			{
				name = k_town_keyword[i];
				name += ".";
				name += get_town_image_keyword(t_town_image_level(j));
				s_castles[i][j - 1] = t_pointer_cache<t_combat_castle>(name);
			}
		}
	}

	t_cached_ptr<t_combat_castle> result = s_castles[type][level - 1].get();

	if (result.get() == 0)
		result = s_castles[k_town_order][level - 1].get();
	return result;
}

VA(0x00560b50, 0x5f3)
t_battlefield::t_battlefield(t_combat_context& context, t_screen_point const& view_size, t_battlefield_terrain_map& map,
                             t_combat_window* window,
                             std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > const& preset_maps, bool is_sea_battle,
                             int const* magic_dampener_bonus, t_combat_escape_data const* escape_data,
                             t_town_image_level castle_level, t_town_type town_type, bool is_garrison, int seed)
	: t_idle_processor(0, 20), m_map(map.get_size() * 2, 16, k_battlefield_size, t_battlefield_cell()),
	  m_vertices(map.get_size() * 2, 16, k_battlefield_size, t_battlefield_cell_vertex()), m_escape_data(escape_data),
	  m_view_size(compute_view_size_id(view_size))
{
	m_armies[0] = context.get_attacker();
	m_armies[1] = context.get_defender();
	initialize(seed);
	m_combat_window = window;
	m_is_sea_battle = is_sea_battle;
	m_castle_level = castle_level;
	m_is_town_battle = town_type != k_town_none;

	t_cached_ptr<t_combat_castle> castle;

	if (castle_level != k_town_image_village)
	{
		if (is_garrison)
			castle = k_garrison_castle.get();
		else
			castle = get_castle(castle_level, town_type);
	}
	initialize_map(context, map, castle, preset_maps, town_type);
	for (int i = 0; i < 2; i++)
	{
		m_magic_dampener_bonus[i] = magic_dampener_bonus[i];
		if (m_magic_dampener_bonus[i] < 0)
			m_magic_dampener_bonus[i] = 0;
		else if (m_magic_dampener_bonus[i] > 100)
			m_magic_dampener_bonus[i] = 100;
	}
}

VA(0x00561150, 0x64e)
void t_battlefield::initialize(int seed)
{
	m_data_cache.initialize(*this);
	m_random.reset(new t_combat_random_number_generator(seed, this));
	m_has_acted = false;
	m_waits_for_remote_action = false;
	m_is_dialog_delay = false;
	for (int i = 0; i < 2; i++)
	{
		m_players[i] = m_armies[i]->get_owner();
		m_auto_combat[i] = false;
		m_unknown_328[i] = false;
		m_initial_morale[i] = 0;
		m_retreat_checked[i] = false;
		m_sanctuary_turns[i] = -1;
		m_sanctuary_speeds[i] = 0;
		m_lost_remote_player[i] = false;
	}
	m_castle_row = 0;
	m_castle_level = k_town_image_village;
	m_cursor_mode = k_combat_cursor_mode_ranged;
	m_next_side_is_defender = true;
	m_window = 0;
	m_turn = 0;
	m_combat_window = 0;
	m_is_sea_battle = false;
	m_next_battlefield_id = 1;
	m_next_stationary_object_id = 1;
	m_acting_creature = 0;
	m_remote_action_id = 0;
	m_action_id = 0;
	m_state = k_combat_state_none;
	m_end_animation_handler = bound_handler(*this, &t_battlefield::end_animation);
	m_resolve_attacks_handler = bound_handler(*this, &t_battlefield::resolve_attacks);
	m_blocked_cursor.create(k_blocked_cursor.get());
	m_normal_cursor.create(k_normal_cursor.get());
	m_walk_cursor.create(k_walk_cursor.get());
	m_fly_cursor.create(k_fly_cursor.get());
	m_shoot_cursor.create(k_shoot_cursor.get());
	m_message_displayer.reset(new t_combat_non_blocking_message_displayer(*this));
	for (i = 0; i < k_melee_cursor_count; i++)
		m_melee_cursors[i].create(k_melee_cursors[i].get());
	m_info_cursor.create(k_info_cursor.get());
	m_spell_cannot_cast_cursor.create(k_spell_cannot_cast_cursor.get());
	m_tower_cursor.create(k_tower_cursor.get());

	t_screen_rect rect;

	m_spell_cursor_animation = k_spell_cursor.get();
	rect = m_spell_cursor_animation->get_rect();
	m_spell_cursor = new t_mouse_window(t_screen_point(0, 0));
	m_spell_cursor->set_visible(false);
	m_spell_cursor->set_hot_spot(rect.size() / 2);
	new t_animated_window(m_spell_cursor_animation, t_screen_point(0, 0), 100, m_spell_cursor);
	m_animation_count = 0;
	for (i = 0; i < 2; i++)
		m_grail_data[i].reset(new t_cached_grail_data_source(m_armies[i]->get_grail_data()));
	m_sequence_loader.start();
}

VA(0x005617c0, 0x400)
void t_battlefield::initialize_map(t_combat_context& context, t_battlefield_terrain_map& map, t_cached_ptr<t_combat_castle> castle,
                                   std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > const& preset_maps,
                                   t_town_type town_type)
{
	t_map_point_2d corner;

	corner.column = map.get_tile_vertex_row_start(0);
	m_base_height = map.get_tile_vertex(corner).get_height();
	m_castle_row = 0;
	m_castle_inside_row = 0;

	std::vector<t_combat_object_model_cache>            caches;
	std::vector<t_cached_ptr<t_compound_object_model> > models;

	if (castle.get() != 0)
	{
		get_castle_objects(*castle, caches, get_model_scale());
		for (int i = 0; i < caches.size(); i++)
			models.push_back(caches[i].get());
		flatten_castle(*castle, models, map, m_base_height);
		m_castle_row = find_castle_row(*castle, models);
		m_castle_inside_row = find_castle_inside_row(*castle, models);
		if (m_castle_level >= k_town_image_citadel)
		{
			int row = (m_castle_row + 1) >> 1;

			draw_moat(map, row, row + 2);
		}
	}
	map.recalculate_vertex_lighting();
	initialize_cell_map(map);
	initialize_cell_vertex_map(map);
	if (castle.get() != 0)
		place_castle(*castle, caches, town_type);
	set_preset_passability_maps(preset_maps);
	set_forbidden_cells();

	t_combat_obstacle_placer placer(*this, castle.get() != 0, m_castle_row);

	placer.execute();
}

VA(0x00561bc0, 0x9e)
static void flatten_area(t_compound_object_model const& model, t_map_point_2d const& position, t_battlefield_terrain_map& map, int height)
{
	t_map_point_2d size = model.get_footprint_size();
	t_map_rect_2d  rect;
	t_map_point_2d point;

	size <<= 4;
	rect.top_left = position;
	rect.bottom_right = position + size;
	rect.top_left >>= 5;
	rect.bottom_right.row += 31;
	rect.bottom_right.column += 31;
	rect.bottom_right >>= 5;

	for (point.row = rect.top(); point.row <= rect.bottom(); point.row++)
	{
		for (point.column = rect.left(); point.column <= rect.right(); point.column++)
		{
			if (!map.is_valid(point))
				continue;
			map.reset_height(point, height);
		}
	}
}

VA(0x00561c60, 0x82)
static void draw_moat(t_battlefield_terrain_map& map, int start, int end)
{
	t_map_point_2d point;

	for (point.row = start; point.row < end; point.row++)
	{
		point.column = map.get_tile_row_start(point.row);

		int stop = map.get_tile_row_end(point.row);

		for (; point.column < stop; point.column++)
		{
			t_battlefield_terrain_tile& tile = map.get_tile(point);

			tile.set_terrain(k_terrain_river);
			tile.set_terrain_subtype(0);
		}
	}
	map.set_river_height();
}

VA(0x00561de0, 0x645)
t_battlefield::~t_battlefield()
{
	m_combat_window = 0;
	clear();
}

VA(0x00562430, 0x1e0)
void t_battlefield::clear()
{
	for (t_combat_object_list::iterator object = m_objects.begin(); object != m_objects.end(); ++object)
		(*object)->on_battlefield_destruction();
	m_attackable_obstacles.clear();
	m_attacks.clear();
	m_creatures.clear();
	m_default_spell = 0;
	m_drift_windows.clear();
	m_unknown_32c.clear();
	m_gate = 0;
	m_last_moused_creature = 0;
	m_objects.clear();
	m_delayed_actions.clear();
	m_selected_creatures.clear();
	m_spell = 0;
	m_target_creature = 0;
	m_stationary_objects.clear();
	m_message_displayer->erase_action_message();
	m_shading_creature = 0;
	while (!m_animations.empty())
		m_animations.front()->animation_ended();
}

VA(0x00562610, 0x7)
t_combat_window* t_battlefield::get_combat_window() const
{
	return m_combat_window;
}

static void mark_as_grass(t_compound_object_model const& model, t_map_point_2d const& position, t_battlefield& battlefield)
{
	t_map_point_2d size = model.get_footprint_size();
	t_map_rect_2d  rect;
	t_map_point_2d point;

	size <<= 4;
	rect.top_left = position;
	rect.bottom_right = position + size;
	rect.top_left >>= 4;
	rect.bottom_right.row += 15;
	rect.bottom_right.column += 15;
	rect.bottom_right >>= 4;

	for (point.row = rect.top(); point.row < rect.bottom(); point.row++)
	{
		for (point.column = rect.left(); point.column < rect.right(); point.column++)
		{
			if (!battlefield.is_valid(point))
				continue;
			battlefield.get_cell(point).set_terrain_type(k_terrain_grass, 0);
		}
	}
}

VA(0x00562620, 0x564)
void t_battlefield::place_castle(t_combat_castle const& castle, std::vector<t_combat_object_model_cache> const& models,
                                 t_town_type town_type)
{
	std::vector<t_combat_castle_item> const& items = castle.get_items();
	t_combat_object_model_cache              cache;
	t_cached_ptr<t_compound_object_model>    model;
	t_map_point_2d                           position;

	m_castle_row = 0;
	for (int i = 0; i < items.size(); i++)
	{
		cache = models[i];
		model = cache.get();
		position = items[i].position;

		int row = (position.row >> 4) + model->get_footprint_size().row;

		if (row > m_castle_row)
			m_castle_row = row;
		if (model->get_segments().size() == 1)
		{
			t_stationary_combat_object* object = new t_stationary_combat_object(*this, cache, true);

			if (!object->is_underlay())
				m_stationary_objects.push_back(object);
			place_object(object, position);
		}
		else
		{
			t_counted_ptr<t_compound_object> object;

			if (model->get_type() == k_obstacle_castle_gate)
			{
				m_gate = new t_castle_gate(*this, cache, town_type);
				object = m_gate.get();
				m_gate->enable_animation(false);
			}
			else
				object = new t_compound_object(cache);
			object->place(*this, position);

			std::vector<t_stationary_combat_object*> const& segments = object->get_segments();

			for (int j = 0; j < segments.size(); j++)
				m_stationary_objects.push_back(segments[j]);
		}
		mark_as_grass(*models[i].get(), items[i].position, *this);
	}
}

VA(0x00562c80, 0x204)
void t_battlefield::set_preset_passability_maps(std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > const& preset_maps)
{
	t_adv_map_point location = m_combat_window->get_context()->get_location();

	for (int i = 0; i < preset_maps.size(); i++)
	{
		t_counted_ptr<t_battlefield_passablity_map> map = preset_maps[i]->get_passability_map();

		if (map->get_size() != m_map.get_size())
			continue;
		for (unsigned int row = m_map.get_size(); row > 0; row--)
		{
			t_map_point_2d point(row - 1, m_map.get_row_start(row - 1));
			int            end = m_map.get_row_end(row - 1);

			if (point.column != map->get_row_start(row - 1) || end != map->get_row_end(row - 1))
				continue;

			t_battlefield_cell* cell = &m_map.get(point);
			signed char const*  value = &map->get(point);

			for (; point.column < end; point.column++)
			{
				switch (*value)
				{
				case 0:
					if (location.on_bridge)
					{
						cell->set_forbidden(true);
						cell->set_has_gate(true);
						cell->set_obstacle_allowed(true);
					}
					break;
				case -1:
					cell->set_forbidden(true);
					cell->set_has_gate(true);
					cell->set_obstacle_allowed(false);
					break;
				case 1:
					cell->set_terrain_type(k_terrain_grass, 0);
					cell->set_forbidden(false);
					cell->set_has_gate(false);
					cell->set_obstacle_allowed(!location.on_bridge);
					break;
				case 2:
					cell->set_terrain_type(k_terrain_grass, 0);
					cell->set_forbidden(false);
					cell->set_has_gate(false);
					cell->set_obstacle_allowed(false);
					break;
				}
				cell++;
				value++;
			}
		}
	}
}

// The outermost cells cannot be entered, and the corner at the top is cut off.
VA(0x00562e90, 0x7a)
void t_battlefield::set_forbidden_cells()
{
	int row = m_map.get_size();

	while (row-- != 0)
	{
		t_map_point_2d      point(row, m_map.get_row_start(row));
		int                 end = m_map.get_row_end(row);
		t_battlefield_cell* cell = &m_map.get(point);

		cell->set_forbidden(true);
		for (; point.column < end; point.column++)
		{
			if (point.column + row <= 54)
				cell->set_forbidden(true);
			cell++;
		}
		cell[-1].set_forbidden(true);
	}
}

// The list has the greater depths first.
VA(0x00562f10, 0xf4)
void t_battlefield::add(t_combat_creature* creature)
{
	t_combat_creature_list::iterator position = m_creatures.begin();
	t_combat_creature_list::iterator stop = m_creatures.end();
	int                              depth = creature->get_depth();

	for (; position != stop; ++position)
	{
		if (depth > (*position)->get_depth())
			break;
	}
	m_creatures.insert(position, creature);
}

VA(0x00563010, 0x16c)
void t_battlefield::set_creature_drawing_order(t_combat_creature& creature)
{
	int                              depth = creature.get_depth();
	t_combat_creature_list::iterator position = m_creatures.begin();
	t_combat_creature_list::iterator stop = m_creatures.end();
	t_combat_creature_list::iterator place;

	for (; position != stop; ++position)
	{
		if (position->get() == &creature)
			break;
	}
	if (position == stop)
		return;
	place = position;
	++place;
	m_creatures.erase(position);

	t_combat_creature_list::iterator start = m_creatures.begin();

	while (place != start)
	{
		--place;
		if (depth <= (*place)->get_depth())
		{
			++place;
			break;
		}
	}
	stop = m_creatures.end();
	for (; place != stop; ++place)
	{
		if (depth >= (*place)->get_depth())
			break;
	}
	m_creatures.insert(place, &creature);
}

VA(0x00563180, 0x56)
void t_battlefield::remove(t_combat_creature* creature)
{
	for (t_combat_creature_list::iterator position = m_creatures.begin(); position != m_creatures.end(); ++position)
	{
		if (position->get() == creature)
		{
			m_creatures.erase(position);
			return;
		}
	}
}

VA(0x005631e0, 0xf3)
bool t_battlefield::object_hit_test(t_abstract_combat_object const& object, unsigned long time, t_screen_point const& point) const
{
	t_screen_point position = subcell_to_screen_point(object.get_position());

	return object.hit_test(time, point - position);
}

VA(0x005632e0, 0x149)
int t_battlefield::compute_terrain_height(t_map_point_2d const& position) const
{
	t_map_point_2d cell = position >> 4;
	t_map_point_2d offset = position & 15;

	if (!is_valid(cell))
		return m_base_height;

	t_quad<t_battlefield_cell_vertex const&> vertices = get_cell_vertex_quad(cell);
	int                                      top = vertices.top.get_height();
	int                                      right = vertices.right.get_height();
	int                                      left = vertices.left.get_height();
	int                                      bottom = vertices.bottom.get_height();

	left = (left - top) * offset.row / 16 + top;
	right = (bottom - right) * offset.row / 16 + right;
	return (right - left) * offset.column / 16 + left;
}

VA(0x00563430, 0x39)
int t_battlefield::compute_terrain_height(t_map_point_2d const& position, t_map_point_2d const& size) const
{
	return compute_terrain_height(position + (size >> 1));
}

VA(0x00563470, 0x3e)
int t_battlefield::compute_terrain_height_under_object(t_abstract_combat_object const& object, t_map_point_2d const& position) const
{
	int offset = object.get_half_footprint_size();

	return compute_terrain_height(position + t_map_point_2d(offset, offset));
}

VA(0x005634b0, 0x10)
t_screen_point const& t_battlefield::get_view_size() const
{
	return get_battlefield_view_size(m_view_size).size;
}

VA(0x005634c0, 0xbb)
void t_battlefield::initialize_cell_map(t_battlefield_terrain_map const& map)
{
	int            size = m_map.get_size();
	t_map_point_2d point;

	for (point.row = 0; point.row < size; point.row++)
	{
		int stop = m_map.get_row_end(point.row);

		for (point.column = m_map.get_row_start(point.row); point.column < stop; point.column++)
		{
			t_battlefield_terrain_tile const& tile = map.get_tile(point >> 1);

			m_map.get(point).set_terrain_type(tile.get_terrain(), tile.get_terrain_subtype());
		}
	}
}

// The map of the terrain has a vertex for every other one of the battlefield. Those between get the mean height.
VA(0x00563580, 0x2f0)
void t_battlefield::initialize_cell_vertex_map(t_battlefield_terrain_map const& map)
{
	int            size = m_vertices.get_size();
	t_map_point_2d point;
	int            row;
	int            column;

	for (row = 0; row < size; row += 2, point.row++)
	{
		int start = m_vertices.get_row_start(row);
		int stop = m_vertices.get_row_end(row);

		column = start;
		if (start & 1)
			column++;
		for (point.column = column >> 1; column < stop; column += 2, point.column++)
			m_vertices.get(t_map_point_2d(row, column)).set_height(map.get_tile_vertex(point).get_height());
		column = start;
		if (!(start & 1))
			column++;
		for (point.column = column >> 1; column < stop; column += 2, point.column++)
		{
			m_vertices.get(t_map_point_2d(row, column))
				.set_height((map.get_tile_vertex(point).get_height()
			                 + map.get_tile_vertex(t_map_point_2d(point.row, point.column + 1)).get_height() + 1)
			                / 2);
		}
	}
	point.row = 0;
	for (row = 1; row < size; row += 2, point.row++)
	{
		int start = m_vertices.get_row_start(row);
		int stop = m_vertices.get_row_end(row);

		column = start;
		if (start & 1)
			column++;
		for (point.column = column >> 1; column < stop; column += 2, point.column++)
		{
			m_vertices.get(t_map_point_2d(row, column))
				.set_height((map.get_tile_vertex(point).get_height()
			                 + map.get_tile_vertex(t_map_point_2d(point.row + 1, point.column)).get_height() + 1)
			                / 2);
		}
		column = start;
		if (!(start & 1))
			column++;
		for (point.column = column >> 1; column < stop; column += 2, point.column++)
		{
			t_quad<t_battlefield_terrain_tile_vertex const&> vertices = map.get_tile_vertex_quad(point);

			m_vertices.get(t_map_point_2d(row, column))
				.set_height((vertices.right.get_height() + vertices.bottom.get_height() + vertices.left.get_height()
			                 + vertices.top.get_height() + 2)
			                / 4);
		}
	}
}

// Now and then one of the creatures that have nothing to do moves.
VA(0x00563870, 0x1b2)
void t_battlefield::on_idle()
{
	if (m_state != k_combat_state_player_turn && m_state != k_combat_state_remote_turn)
		return;

	int                              count = 0;
	t_combat_creature_list::iterator creature;

	for (creature = m_creatures.begin(); creature != m_creatures.end(); creature++)
	{
		if ((*creature)->get_number() > 0 && (*creature)->get_current_action() == k_combat_actor_action_wait
		    && !(*creature)->is_active(k_spell_frozen))
			count++;
	}
	if (count == 0)
	{
		set_delay(500);
		return;
	}

	int index = random(count);

	for (creature = m_creatures.begin(); creature != m_creatures.end(); creature++)
	{
		if ((*creature)->get_number() > 0 && (*creature)->get_current_action() == k_combat_actor_action_wait
		    && !(*creature)->is_active(k_spell_frozen))
		{
			if (--index < 0)
				break;
		}
	}

	t_combat_creature* chosen = *creature;

	chosen->set_animation(k_combat_actor_action_fidget, chosen->get_current_direction());
	set_delay(chosen->get_frame_count(k_combat_actor_action_fidget) * 1000 / chosen->get_frames_per_second() + random(1000, 3000));
}

VA(0x00563a30, 0x17)
void t_battlefield::invalidate(t_abstract_combat_object& object) const
{
	if (m_window != 0)
		m_window->invalidate_object(object);
}

VA(0x00563a50, 0x9a)
void t_battlefield::stamp(t_abstract_combat_object* object, t_combat_footprint const& footprint, t_map_point_2d const& position)
{
	int            size = footprint.get_size();
	t_map_point_2d cell;
	t_map_point_2d offset;
	bool const*    stamp = footprint.get();

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*stamp++)
				continue;
			cell = position + offset;
			if (!is_valid(cell))
				continue;
			m_map.get(cell).add(object);
		}
	}
}

VA(0x00563af0, 0x9a)
void t_battlefield::unstamp(t_abstract_combat_object* object, t_combat_footprint const& footprint, t_map_point_2d const& position)
{
	int            size = footprint.get_size();
	t_map_point_2d cell;
	t_map_point_2d offset;
	bool const*    stamp = footprint.get();

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*stamp++)
				continue;
			cell = position + offset;
			if (!is_valid(cell))
				continue;
			m_map.get(cell).remove(object);
		}
	}
}

VA(0x00563b90, 0x149)
void t_battlefield::place_object(t_counted_ptr<t_abstract_combat_object> object, t_map_point_3d const& position)
{
	assert(object->get_list_position() == t_combat_object_list::iterator());
	object->move(*this, position);

	int                            depth = object->get_depth();
	t_combat_object_list::iterator place = m_objects.begin();

	for (; place != m_objects.end(); ++place)
	{
		if (depth >= (*place)->get_depth())
			break;
	}
	place = m_objects.insert(place, object);
	object->set_list_position(place);
	stamp(object, object->get_footprint(), object->get_cell_position());
	object->on_placed();
	invalidate(*object);
	if (object->blocks_movement())
		m_data_cache.clear_paths();
}

VA(0x00563ce0, 0x172)
void t_battlefield::set_drawing_order(t_abstract_combat_object& object)
{
	assert(object.get_list_position() != t_combat_object_list::iterator());

	int                            depth = object.get_depth();
	t_combat_object_list::iterator position = object.get_list_position();
	t_combat_object_list::iterator place = position;
	t_combat_object_list           list;

	++place;
	list.splice(list.begin(), m_objects, position);
	while (place != m_objects.begin())
	{
		t_combat_object_list::iterator previous = place;

		--previous;
		if (depth < (*previous)->get_depth())
			break;
		--place;
	}
	while (place != m_objects.end())
	{
		if (depth > (*place)->get_depth())
			break;
		++place;
	}
	m_objects.splice(place, list, position);
	invalidate(object);
}

VA(0x00563e60, 0x232)
void t_battlefield::change_model(t_combat_creature& creature, t_cached_ptr<t_combat_actor_model> model)
{
	assert(creature.get_list_position() != t_combat_object_list::iterator());
	invalidate(creature);

	int old_size = creature.get_footprint_size();
	int new_size = model->get_footprint_size();

	if (old_size != new_size)
	{
		t_map_point_3d position = creature.get_footprint_center();

		position.column = position.column - (new_size << 3) & ~15;
		position.row = position.row - (new_size << 3) & ~15;
		position.height = compute_terrain_height_under_object(creature, position);
		creature.on_moving();
		unstamp(&creature, creature.get_footprint(), creature.get_cell_position());
		creature.move(*this, position);
		set_drawing_order(creature);
	}
	creature.set_model(model);
	if (old_size != new_size)
	{
		stamp(&creature, creature.get_footprint(), creature.get_cell_position());
		creature.on_moved(true);
	}
	invalidate(creature);
	m_data_cache.clear_paths();
}

VA(0x005640a0, 0x1c0)
void t_battlefield::move_object(t_abstract_combat_object& object, t_map_point_3d const& position)
{
	if (position == object.get_position())
		return;

	t_map_point_2d old_cell = object.get_position() >> 4;
	t_map_point_2d new_cell(position.row >> 4, position.column >> 4);

	invalidate(object);
	if (new_cell != old_cell)
	{
		object.on_moving();
		unstamp(&object, object.get_footprint(), object.get_cell_position());
		if (position.height != object.get_position().height)
			object.set_shadow_displacement(position.height - compute_terrain_height_under_object(object, position), *this);
	}
	object.move(*this, position);
	set_drawing_order(object);
	if (new_cell != old_cell)
		stamp(&object, object.get_footprint(), object.get_cell_position());
	object.on_moved(new_cell != old_cell);
	invalidate(object);
	m_data_cache.clear_paths();
}

VA(0x00564260, 0x168)
void t_battlefield::remove_object(t_counted_ptr<t_abstract_combat_object> object)
{
	if (object->get_list_position() == t_combat_object_list::iterator())
		return;
	m_objects.erase(object->get_list_position());
	object->set_list_position(t_combat_object_list::iterator());
	unstamp(object, object->get_footprint(), object->get_position() >> 4);
	object->on_removed();
	invalidate(*object);
	if (object->blocks_movement())
		m_data_cache.clear_paths();
}

VA(0x005643e0, 0x4c)
void t_battlefield::set_current_action(t_combat_actor& actor, t_combat_actor_action_id action, int frame)
{
	if (action == actor.get_current_action() && frame == actor.get_current_frame_num())
		return;
	invalidate(actor);
	actor.set_current_action(action, frame);
	invalidate(actor);
}

VA(0x00564430, 0x4e)
void t_battlefield::set_current_direction(t_combat_actor& actor, t_direction direction)
{
	if (direction == actor.get_current_direction())
		return;
	invalidate(actor);
	actor.on_turning();
	actor.set_current_direction(direction);
	actor.on_turned();
	invalidate(actor);
}

VA(0x00564480, 0x71)
void t_battlefield::set_current_direction_and_action(t_combat_actor& actor, t_direction direction, t_combat_actor_action_id action,
                                                     int frame)
{
	if (direction == actor.get_current_direction() && action == actor.get_current_action()
	    && frame == actor.get_current_frame_num())
		return;
	invalidate(actor);
	actor.on_turning();
	actor.set_current_direction(direction);
	actor.set_current_action(action, frame);
	actor.on_turned();
	invalidate(actor);
}

VA(0x00564500, 0x40)
void t_battlefield::set_current_frame_num(t_combat_actor& actor, int frame)
{
	if (frame == actor.get_current_frame_num())
		return;
	invalidate(actor);
	actor.set_current_frame_num(frame);
	invalidate(actor);
}

// Goes from the cell below the point downward, to the right and to the left in turn, until the point lies above the lower edge.
VA(0x00564540, 0x5f4)
bool t_battlefield::raw_cell_hit_test(t_point_2d<t_rational<int> > const& point, t_map_point_2d& result) const
{
	static t_rational<int> const s_cell_width(32);
	static t_rational<int> const s_half_cell_width = s_cell_width / 2;
	static t_rational<int> const s_cell_height(16);
	static t_rational<int> const s_half_cell_height = s_cell_height / 2;

	t_screen_point  offset(-k_battlefield_width / 2, (m_map.get_size() * 16 - k_battlefield_height) / 2 - m_base_height);
	t_rational<int> x = (point.x + offset.x) / s_cell_width;
	t_rational<int> y = (point.y + offset.y) / s_cell_height;
	t_map_point_2d  cell;

	cell.column = round_down(y + x);
	cell.row = round_down(y - x);
	if (!m_map.is_valid(t_level_map_point_2d(cell, 0)))
		return false;

	t_screen_point  corner = convert_map_point_to_screen(cell, 16, k_battlefield_size, m_map.get_size());
	t_map_point_2d  vertex = cell;
	t_rational<int> distance(0);
	bool            is_left;

	if (point.x >= corner.x)
	{
		distance = corner.x + s_half_cell_width - point.x;
		is_left = false;
		vertex.column++;
	}
	else
	{
		distance = point.x - (corner.x - s_half_cell_width);
		is_left = true;
		vertex.row++;
	}

	int height = m_base_height - get_cell_vertex(vertex).get_height() + corner.y + 8;

	while (m_map.is_valid(t_level_map_point_2d(cell, 0)))
	{
		int bottom = m_base_height - get_cell_vertex(t_map_point_2d(cell.row + 1, cell.column + 1)).get_height() + corner.y + 16;

		if (point.y < height + (bottom - height) * distance / s_half_cell_width)
		{
			result = cell;
			return true;
		}
		if (is_left)
			cell.row++;
		else
			cell.column++;
		height = bottom;
		is_left = !is_left;
		distance = s_half_cell_width - distance;
		corner.y += 8;
	}
	return false;
}

VA(0x00564b80, 0x180)
t_screen_point t_battlefield::cell_to_screen_point(t_map_point_3d const& position) const
{
	t_screen_point                      result = convert_map_point_to_screen(position, 16, k_battlefield_size, m_map.get_size());
	t_point_2d<t_rational<int> > const& ratio = get_view_ratio();

	t_rational<int> x(result.x);

	result.x = round_to_nearest(x * ratio.x);

	t_rational<int> y(m_base_height - position.height + result.y);

	result.y = round_to_nearest(y * ratio.y);
	return result;
}

VA(0x00564d00, 0x18)
double t_battlefield::get_model_scale() const
{
	return get_view_size().x / double(k_battlefield_width);
}

VA(0x00564d20, 0x150)
t_screen_point t_battlefield::subcell_to_screen_point(t_map_point_3d const& position) const
{
	t_screen_point                      result = convert_map_point_to_screen(position, 1, k_battlefield_size, m_map.get_size() << 4);
	t_point_2d<t_rational<int> > const& ratio = get_view_ratio();

	t_rational<int> x(result.x);

	result.x = round_toward_zero(x * ratio.x);

	t_rational<int> y(m_base_height - position.height + result.y);

	result.y = round_toward_zero(y * ratio.y);
	return result;
}

VA(0x00564e70, 0x251)
bool t_battlefield::cell_hit_test(t_screen_point const& point, t_map_point_2d& cell) const
{
	unsigned long                        time = get_time();
	t_combat_object_list const&          objects = m_window->get_objects(point);
	t_combat_object_list::const_iterator position = objects.end();
	t_combat_object_list::const_iterator start = objects.begin();

	while (position != start)
	{
		--position;

		t_stationary_combat_object* object = dynamic_cast<t_stationary_combat_object*>(position->get());

		if (object != 0 && object->get_obstacle_type() == k_obstacle_castle_tower && object_hit_test(**position, time, point))
		{
			cell = object->get_footprint_center() >> 4;
			return true;
		}
	}
	return raw_cell_hit_test(point, cell);
}

VA(0x005650d0, 0x1df)
t_abstract_combat_object* t_battlefield::attackable_hit_test(t_screen_point const& point) const
{
	t_map_point_2d cell;

	if (cell_hit_test(point, cell))
	{
		t_abstract_combat_object* object = m_map.get(cell).get_attackable_object();

		if (object != 0 && object->can_be_attacked())
			return object;
	}

	unsigned long                        time = get_time();
	t_combat_object_list::const_iterator position = m_objects.end();
	t_combat_object_list::const_iterator start = m_objects.begin();

	while (position != start)
	{
		--position;
		if ((*position)->can_be_attacked() && object_hit_test(**position, time, point))
			return *position;
	}
	return 0;
}

VA(0x005652b0, 0xe4)
bool t_battlefield::off_map(int size, t_map_point_2d const& position) const
{
	t_map_point_2d            start;
	t_map_point_2d            end;
	t_combat_footprint const& footprint = get_combat_footprint(size);

	for (int row = 0; row < size; row++)
	{
		start = t_map_point_2d(position.row + row, position.column);
		for (bool const* stamp = footprint[row]; !*stamp; stamp++)
			start.column++;
		if (!is_valid(start))
			return true;
		end = t_map_point_2d(position.row + row, position.column + size - 1);
		for (stamp = footprint[row] + size - 1; !*stamp; stamp--)
			end.column--;
		if (!is_valid(end))
			return true;
	}
	return false;
}

VA(0x005653a0, 0x1f)
bool t_battlefield::off_map(t_combat_object_base const& object, t_map_point_2d const& position) const
{
	return off_map(object.get_footprint().get_size(), position);
}

VA(0x005653c0, 0xcd)
bool t_battlefield::can_place(t_combat_object_base const& object, t_map_point_2d const& position) const
{
	t_combat_footprint const& footprint = object.get_footprint();
	int                       size = footprint.get_size();
	t_map_point_2d            cell;
	t_map_point_2d            offset;
	bool const*               stamp = footprint.get();
	bool                      is_creature = object.is_creature(); // never used

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*stamp++)
				continue;
			cell = position + offset;
			if (!is_valid(cell))
				return false;
			if (m_map.get(cell).is_blocked(&object))
				return false;
		}
	}
	return true;
}

VA(0x00565490, 0x149)
bool t_battlefield::can_place(t_map_point_2d const& position, int size) const
{
	t_combat_footprint const& footprint = get_combat_footprint(size);
	t_map_point_2d            cell;
	t_map_point_2d            offset;
	bool const*               stamp = footprint.get();

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		cell = t_map_point_2d(position.row + offset.row, position.column);
		if (!is_valid(cell))
			return false;
		cell = t_map_point_2d(position.row + offset.row, position.column + size);
		if (!is_valid(cell))
			return false;
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*stamp++)
				continue;
			cell = position + offset;
			if (m_map.get(cell).is_blocked(0))
				return false;
		}
	}
	cell = position + offset;
	return is_valid(cell);
}

VA(0x005655e0, 0x1c5)
void t_battlefield::set_buttons()
{
	if (m_combat_window == 0 || !m_combat_window->is_open())
		return;
	if (m_state == k_combat_state_player_turn && !m_is_dialog_delay)
	{
		m_cursor_mode = m_acting_creature->get_preferred_action();
		if (m_cursor_mode == k_combat_cursor_mode_spell && m_acting_creature->get_spell_points() == 0)
			m_cursor_mode = k_combat_cursor_mode_ranged;
		if (m_cursor_mode == k_combat_cursor_mode_ranged && !can_shoot(*m_acting_creature))
			m_cursor_mode = k_combat_cursor_mode_melee_no_return;
		m_combat_window->set_cursor_mode(m_cursor_mode);
		if (m_spell == 0)
		{
			m_combat_window->enable_all_buttons(true);
			m_combat_window->enable_cast_spell(m_acting_creature->can_cast_spells());
			m_combat_window->enable_wait(!m_acting_creature->is_waiting());
			m_combat_window->show_cancel_spell_button(false);
		}
		else
		{
			m_combat_window->enable_all_buttons(false);
			m_combat_window->enable_cancel_spell(true);
			m_combat_window->show_cancel_spell_button(true);
		}
		m_combat_window->enable_options(true);
	}
	else
	{
		m_combat_window->enable_all_buttons(false);
		m_combat_window->show_cancel_spell_button(false);
		if (m_state != k_combat_state_ended
		    && (m_combat_window->is_local(false) && m_auto_combat[0] || m_combat_window->is_local(true) && m_auto_combat[1]))
			m_combat_window->enable_auto_combat(true);
	}
}

VA(0x005657b0, 0x22)
void t_battlefield::set_cursor_mode(t_combat_cursor_mode mode)
{
	m_acting_creature->set_preferred_action(mode);
	m_cursor_mode = mode;
	m_combat_window->set_cursor_mode(mode);
}

DATA(0x00aa10e8)
static t_external_string const k_text_mode_melee("melee.combat");
DATA(0x00aa10d0)
static t_external_string const k_text_mode_ranged("ranged.combat");
DATA(0x00aa10b8)
static t_external_string const k_text_mode_move("move.combat");
DATA(0x00aa10a0)
static t_external_string const k_text_mode_cast_spell("cast_spell.combat");
DATA(0x00aa1088)
static t_external_string const k_text_mode_strike_and_return("strike_and_return.misc");

VA(0x00565d30, 0x4bf)
void t_battlefield::cursor_mode_menu(t_button* button)
{
	t_scroll_menu*                    menu = new t_scroll_menu(m_combat_window);
	t_handler_1<t_combat_cursor_mode> handler;

	handler = bound_handler(*this, &t_battlefield::set_cursor_mode);
	if (m_acting_creature->get_spell_points() > 0)
		menu->add_item(k_text_mode_cast_spell, add_argument(handler, k_combat_cursor_mode_spell), "");
	menu->add_item(k_text_mode_melee, add_argument(handler, k_combat_cursor_mode_melee_no_return), "");
	menu->add_item(k_text_mode_move, add_argument(handler, k_combat_cursor_mode_move), "");
	if (can_shoot(*m_acting_creature))
		menu->add_item(k_text_mode_ranged, add_argument(handler, k_combat_cursor_mode_ranged), "");
	if (m_acting_creature->has_ability(k_ability_strike_and_return))
		menu->add_item(k_text_mode_strike_and_return, add_argument(handler, k_combat_cursor_mode_melee), "");

	t_screen_rect rect = button->get_screen_rect() - m_combat_window->get_screen_rect().top_left();

	menu->open(rect.top_left());
}
