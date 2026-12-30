// The battlefield: its cells, its creatures and what happens to them.
#include "precompiled.h"
#include "battlefield.h"

#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include "debug_message.h"

#include "abstract_combat_ai_action.h"
#include "abstract_grail_data_source.h"
#include "adv_object_strings.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "angle.h"
#include "animated_window.h"
#include "animation.h"
#include "animation_cache.h"
#include "artifact.h"
#include "artifact_properties.h"
#include "artifact_props.h"
#include "attack.h"
#include "attack_angle.h"
#include "attackable_obstacle.h"
#include "battlefield_metrics.h"
#include "battlefield_preset_map_in_game.h"
#include "battlefield_size.h"
#include "battlefield_terrain_map.h"
#include "battlefield_window.h"
#include "bitmap_group_cache.h"
#include "bitmap_group_window.h"
#include "building_traits.h"
#include "button.h"
#include "cached_grail_data_source.h"
#include "can_cast.h"
#include "castle_gate.h"
#include "cloud_animation.h"
#include "combat_actor_model.h"
#include "combat_actor_model_cache.h"
#include "combat_ai.h"
#include "combat_ai_melee_action.h"
#include "combat_area_shader.h"
#include "combat_area_shader_map.h"
#include "combat_castle.h"
#include "combat_context.h"
#include "combat_creature.h"
#include "combat_escape_data.h"
#include "combat_flinch.h"
#include "combat_footprint.h"
#include "combat_label.h"
#include "combat_non_blocking_message_displayer.h"
#include "combat_object_model_cache.h"
#include "combat_obstacle_placer.h"
#include "combat_path_finder.h"
#include "combat_reader.h"
#include "combat_result.h"
#include "combat_side.h"
#include "combat_sounds.h"
#include "combat_spell.h"
#include "combat_spell_registration.h"
#include "combat_target.h"
#include "combat_user_action.h"
#include "combat_window.h"
#include "compound_object.h"
#include "compound_object_model.h"
#include "convert_16_bit.h"
#include "counted_animation.h"
#include "creature.h"
#include "creature_array.h"
#include "creature_traits.h"
#include "dialog_combat_creature.h"
#include "elements_of.h"
#include "enum_operators.h"
#include "external_string.h"
#include "format_string.h"
#include "game_time.h"
#include "get_artifact_damage_modifier.h"
#include "hero.h"
#include "hero_keyword_replacer.h"
#include "main_window.h"
#include "mana_leech.h"
#include "missile_type.h"
#include "move_missile.h"
#include "music.h"
#include "network_combat.h"
#include "open_gate_animation.h"
#include "options.h"
#include "pixel_24.h"
#include "play_combat_animation.h"
#include "play_combat_flight.h"
#include "play_combat_walk.h"
#include "player.h"
#include "pointer_cache.h"
#include "random.h"
#include "replace_keywords.h"
#include "report_combat_results.h"
#include "run_combat.h"
#include "scroll_menu.h"
#include "simple_dialog.h"
#include "skill_properties.h"
#include "sound.h"
#include "sound_configurations.h"
#include "spell_effect_window.h"
#include "spell_properties.h"
#include "spellbook_window.h"
#include "standard_fonts.h"
#include "stationary_combat_object.h"
#include "streambuf_operators.h"
#include "teleport_ability.h"
#include "terrain.h"
#include "terrain_subtype.h"
#include "text_window.h"
#include "threat_footprint.h"
#include "timed_window.h"
#include "town.h"

inline t_combat_path_finder& t_battlefield::get_current_path_finder() const
{
	return m_acting_creature->get_path_finder(false);
}

inline t_point_2d<t_rational<int> > t_battlefield::get_logical_point(t_screen_point const& point) const
{
	t_point_2d<t_rational<int> > const& ratio = get_view_ratio();

	t_rational<int>                     y(point.y);
	t_rational<int>                     x(point.x);

	return t_point_2d<t_rational<int> >(x / ratio.x, y / ratio.y);
}

template <class t_iterator>
inline t_iterator next_iterator(t_iterator iterator)
{
	return ++iterator;
}

template <class t_iterator>
inline t_iterator prior_iterator(t_iterator iterator)
{
	return --iterator;
}

VA(0x0055e0f0, 0x8d)
int get_area_attack_radius(t_combat_creature const& creature)
{
	switch (creature.get_creature_type())
	{
	case k_creature_catapult:
		return 128;
	case k_creature_cyclops:
	case k_creature_gargantuan:
	case k_creature_none:
		return 80;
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
	t_attack_angle const* result = NULL;
	const_iterator        angle;

	for (angle = begin(); angle != end(); ++angle)
	{
		if (result == NULL || angle->path_cost < result->path_cost)
			result = angle;
	}
	return result;
}

VA(0x0055e1e0, 0x28)
t_attack_angle const* t_attack_angle_list::get_farthest() const
{
	t_attack_angle const* result = NULL;
	const_iterator        angle;

	for (angle = begin(); angle != end(); ++angle)
	{
		if (result == NULL || angle->path_cost > result->path_cost)
			result = angle;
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

// The program has no copy of the four functions of this class.
t_battlefield::t_end_damage_spell_data::t_end_damage_spell_data(t_combat_creature* creature, t_spell spell,
                                                                t_combat_action_message const& message)
	: m_creature(creature), m_spell(spell), m_message(message)
{
}

t_combat_creature* t_battlefield::t_end_damage_spell_data::get_creature() const
{
	return m_creature;
}

t_spell t_battlefield::t_end_damage_spell_data::get_spell() const
{
	return m_spell;
}

t_combat_action_message const& t_battlefield::t_end_damage_spell_data::get_message() const
{
	return m_message;
}

DATA_AT(0x00aa12b8)
extern t_animation_cache const k_spell_cursor("cursor.combat.cast_spell");
DATA_AT(0x00aa12b0)
static t_bitmap_group_cache const k_spell_cannot_cast_cursor("cursor.combat.no_cast");
DATA_AT(0x00aa12a8)
static t_bitmap_group_cache const k_blocked_cursor("cursor.blocked");
DATA_AT(0x00aa12a0)
static t_bitmap_group_cache const k_info_cursor("cursor.combat.info");
DATA_AT(0x00aa1298)
static t_bitmap_group_cache const k_normal_cursor("cursor.combat.normal");
DATA_AT(0x00aa1290)
static t_bitmap_group_cache const k_walk_cursor("cursor.combat.walk");
DATA_AT(0x00aa1288)
static t_bitmap_group_cache const k_fly_cursor("cursor.combat.fly");
DATA_AT(0x00aa1280)
static t_bitmap_group_cache const k_shoot_cursor("cursor.combat.shoot");
DATA_AT(0x00aa1278)
static t_bitmap_group_cache const k_tower_move_cursor("cursor.combat.tower");

DATA_AT(0x00aa11f8)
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
		for (t_town_type i = t_town_type(0); i < k_town_type_count; enum_incr(i))
		{
			for (t_town_image_level j = k_town_image_fort; j < k_town_image_level_count; enum_incr(j))
			{
				name = k_town_keyword[i];
				name += ".";
				name += get_town_image_keyword(j);
				s_castles[i][j - 1] = t_pointer_cache<t_combat_castle>(name);
			}
		}
	}

	t_cached_ptr<t_combat_castle> result = s_castles[type][level - 1].get();

	if (result.get() == NULL)
		result = s_castles[k_town_order][level - 1].get();
	return result;
}

DATA_AT(0x00aa1158)
static t_pointer_cache<t_combat_castle> const k_garrison_castle("garrison.garrison"); // for a place that is no town

VA(0x00560790, 0x39)
static t_cached_ptr<t_combat_castle> get_castle(t_town const* town)
{
	return get_castle(town->get_castle_level(), town->get_type());
}

static void get_castle_objects(t_combat_castle& castle, std::vector<t_combat_object_model_cache>& result, double scale)
{
	std::vector<t_combat_castle_item> const& items = castle.get_objects();

	result.clear();
	result.reserve(items.size());
	for (int i = 0; i < items.size(); i++)
		result.push_back(get_combat_object_model_cache(items[i].model_name, scale));
}

VA(0x00561bc0, 0x9e)
static void flatten_area(t_compound_object_model const& model, t_map_point_2d const& position, t_battlefield_terrain_map& map, int height)
{
	t_map_point_2d size = model.get_footprint_size();
	t_map_rect_2d  rect;
	t_map_point_2d point;

	size <<= k_subcell_shift;
	rect.top_left = position;
	rect.bottom_right = position + size;
	rect.top_left >>= 5;
	rect.bottom_right.column += 31;
	rect.bottom_right.row += 31;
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

static void flatten_castle(t_combat_castle const& castle, std::vector<t_cached_ptr<t_compound_object_model> > const& models,
                           t_battlefield_terrain_map& map, int height)
{
	std::vector<t_combat_castle_item> const& items = castle.get_objects();

	for (int i = 0; i < items.size(); i++)
		flatten_area(*models[i], items[i].position, map, height);
}

// The first row before the castle.
//
// Evidence: the debug build has `result` in front, as find_castle_inside_row; the copy
// in initialize_map (0x005619de) clears it behind the constructor of `model`, so
// Complete declares it there.
static int find_castle_row(t_combat_castle const& castle, std::vector<t_cached_ptr<t_compound_object_model> > const& models)
{
	std::vector<t_combat_castle_item> const& items = castle.get_objects();
	t_map_point_2d                           position;
	int                                      row = 0;
	t_cached_ptr<t_compound_object_model>    model;
	int                                      result = 0;

	for (int i = 0; i < items.size(); i++)
	{
		model = models[i];

		position = items[i].position;
		row = model->get_footprint_size().row + (position.row >> k_subcell_shift);
		if (row > result)
			result = row;
	}
	return result;
}

static int find_castle_inside_row(t_combat_castle const& castle, std::vector<t_cached_ptr<t_compound_object_model> > const& models)
{
	int                                      result = 0;
	std::vector<t_combat_castle_item> const& items = castle.get_objects();
	t_map_point_2d                           position;
	int                                      row = 0;

	for (int i = 0; i < items.size(); i++)
	{
		position = items[i].position;
		row = position.row >> k_subcell_shift;
		if (row > result)
			result = row;
	}
	return result;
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

DATA_AT(0x00aa1140)
static t_external_string const k_text_damage_range_1("text_damage_range_1");
DATA_AT(0x00aa1128)
static t_external_string const k_text_damage_range_2("text_damage_range_2");

VA(0x0055f840, 0x4b2)
t_battlefield::t_battlefield(t_creature_array* attacker, t_creature_array* defender, t_combat_escape_data const& escape_data, int seed)
	: t_idle_processor(0, k_minimum_idle_delay), m_escape_data(&escape_data)
{
	// Chosen for the match, not proven: that the window is kept in a local.
	t_window* window = t_window::get_main_window();

	m_view_size = compute_view_size_id(window->get_client_rect().bottom_right());
	m_armies[k_combat_side_attacker] = attacker;
	m_armies[k_combat_side_defender] = defender;
	initialize(seed);
}

VA(0x00560150, 0x633)
t_battlefield::t_battlefield(t_combat_context& context, t_screen_point const& view_size, t_battlefield_terrain_map& map,
                             t_combat_window* window,
                             std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > const& preset_maps, bool is_sea_battle,
                             t_combat_escape_data const* escape_data, int seed)
	: t_idle_processor(0, k_minimum_idle_delay), m_cell_map(map.get_size() * 2, k_combat_tile_height, k_battlefield_size, t_battlefield_cell()),
	  m_cell_vertex_map(map.get_size() * 2, k_combat_tile_height, k_battlefield_size, t_battlefield_cell_vertex()),
	  m_escape_data(escape_data),
	  m_view_size(compute_view_size_id(view_size))
{
	m_armies[k_combat_side_attacker] = context.get_attacker();
	m_armies[k_combat_side_defender] = context.get_defender();
	initialize(seed);
	m_combat_window = window;
	m_is_sea_battle = is_sea_battle;
	m_castle_level = context.get_defender()->get_castle_level();

	t_town* town = context.get_town();

	m_is_town_battle = town != NULL;

	t_cached_ptr<t_combat_castle> castle;
	t_town_type                   town_type;

	if (town != NULL)
	{
		castle = get_castle(town);
		town_type = town->get_type();
	}
	else if (m_castle_level != k_town_image_village)
	{
		castle = k_garrison_castle.get();
		town_type = k_town_none;
	}
	initialize_map(context, map, castle, preset_maps, town_type);
	for (int i = 0; i < k_combat_side_count; i++)
	{
		m_magic_dampener_bonus[i] = m_armies[i]->get_magic_dampener_bonus();
		if (m_magic_dampener_bonus[i] < 0)
			m_magic_dampener_bonus[i] = 0;
		else if (m_magic_dampener_bonus[i] > 100)
			m_magic_dampener_bonus[i] = 100;
	}
}

VA(0x00560b50, 0x5f3)
t_battlefield::t_battlefield(t_combat_context& context, t_screen_point const& view_size, t_battlefield_terrain_map& map,
                             t_combat_window* window,
                             std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > const& preset_maps, bool is_sea_battle,
                             int const* magic_dampener_bonus, t_combat_escape_data const* escape_data,
                             t_town_image_level castle_level, t_town_type town_type, bool is_garrison, int seed)
	: t_idle_processor(0, k_minimum_idle_delay), m_cell_map(map.get_size() * 2, k_combat_tile_height, k_battlefield_size, t_battlefield_cell()),
	  m_cell_vertex_map(map.get_size() * 2, k_combat_tile_height, k_battlefield_size, t_battlefield_cell_vertex()),
	  m_escape_data(escape_data),
	  m_view_size(compute_view_size_id(view_size))
{
	m_armies[k_combat_side_attacker] = context.get_attacker();
	m_armies[k_combat_side_defender] = context.get_defender();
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
	for (int i = 0; i < k_combat_side_count; i++)
	{
		m_magic_dampener_bonus[i] = magic_dampener_bonus[i];
		if (m_magic_dampener_bonus[i] < 0)
			m_magic_dampener_bonus[i] = 0;
		else if (m_magic_dampener_bonus[i] > 100)
			m_magic_dampener_bonus[i] = 100;
	}
}

// Evidence: the debug build constructs an object without arguments before anything else.
// `int i;` at the top is needed too: declared in the first `for`, it gives another code.
// Chosen, not proven: that `point` is a t_screen_point, and that the generator has a variable.
// A map point, and a variable for the player in the first loop instead, fit both editions of 3.0
// and of 2.2 as well. A rectangle, both variables or neither fit none of the four.
VA(0x00561150, 0x64e)
void t_battlefield::initialize(int seed)
{
	t_screen_point point; // Dead in retail (never used): the game constructs it
	int            i;

	m_data_cache.initialize(*this);

	t_combat_random_number_generator* generator = new t_combat_random_number_generator(seed, this);

	m_random.reset(generator);
	m_action_is_announced = false;
	m_waits_for_remote_action = false;
	m_is_dialog_delay = false;
	for (i = 0; i < k_combat_side_count; i++)
	{
		m_players[i] = m_armies[i]->get_owner();
		m_auto_combat[i] = false;
		m_used_town_gate[i] = false;
		m_morale_changes[i] = 0;
		m_retreat_checked[i] = false;
		m_sanctuary_turns[i] = -1;
		m_sanctuary_speeds[i] = 0;
		m_lost_remote_player[i] = false;
	}
	m_castle_row = 0;
	m_castle_level = k_town_image_village;
	m_cursor_mode = k_combat_cursor_mode_ranged;
	m_last_side_is_defender = true;
	m_viewer = NULL;
	m_turn = 0;
	m_combat_window = NULL;
	m_is_sea_battle = false;
	m_next_battlefield_id = 1;
	m_next_stationary_object_id = 1;
	m_acting_creature = NULL;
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
	m_tower_move_cursor.create(k_tower_move_cursor.get());

	t_screen_rect rect;

	m_spell_cursor_animation = k_spell_cursor.get();
	rect = m_spell_cursor_animation->get_rect();
	m_spell_cursor = new t_mouse_window(t_screen_point(0, 0));
	m_spell_cursor->set_visible(false);
	m_spell_cursor->set_hot_spot(rect.size() / 2);

	// the parent keeps it
	t_animated_window* window = new t_animated_window(m_spell_cursor_animation, t_screen_point(0, 0), k_normal_animation_speed, m_spell_cursor);

	m_animation_count = 0;
	for (i = 0; i < k_combat_side_count; i++)
	{
		t_abstract_grail_data_source const& source = m_armies[i]->get_grail_data();

		m_grail_data[i].reset(new t_cached_grail_data_source(source));
	}
	m_sequence_loader.start();
}

// The rows of a siege, with the map turned so that they run across:
//
//     row 0                  +--------------+
//                            |    castle    |  is_in_castle
//     m_castle_inside_row    +--------------+  here the last object of the castle begins
//                            |   its walls  |
//     m_castle_row           +--------------+  the first row below all its objects
//                            |     moat     |  from a citadel on: four rows, from an even one on
//                            +--------------+
//                            |     field    |
VA(0x005617c0, 0x400)
void t_battlefield::initialize_map(t_combat_context& context, t_battlefield_terrain_map& map, t_cached_ptr<t_combat_castle> castle,
                                   std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > const& preset_maps,
                                   t_town_type town_type)
{
	t_map_point_2d corner;

	corner.row = 0;
	corner.column = map.get_tile_vertex_row_start(0);
	m_base_height = map.get_tile_vertex(corner).get_height();
	m_castle_row = 0;
	m_castle_inside_row = 0;

	std::vector<t_combat_object_model_cache>            castle_objects;
	std::vector<t_cached_ptr<t_compound_object_model> > models;

	if (castle.get() != NULL)
	{
		get_castle_objects(*castle, castle_objects, get_model_scale());
		for (int i = 0; i < castle_objects.size(); i++)
			models.push_back(castle_objects[i].get());
		flatten_castle(*castle, models, map, m_base_height);
		m_castle_row = find_castle_row(*castle, models);
		m_castle_inside_row = find_castle_inside_row(*castle, models);
		if (m_castle_level >= k_town_image_citadel)
			draw_moat(map, (m_castle_row + 1) >> 1, ((m_castle_row + 1) >> 1) + 2);
	}
	map.recalculate_vertex_lighting();
	initialize_cell_map(map);
	initialize_cell_vertex_map(map);
	if (castle.get() != NULL)
		place_castle(*castle, castle_objects, town_type);
	set_preset_passability_maps(preset_maps);
	set_forbidden_cells();

	t_combat_obstacle_placer placer(*this, castle.get() != NULL, m_castle_row);

	placer.execute();
}

VA(0x00561de0, 0x645)
t_battlefield::~t_battlefield()
{
	m_combat_window = NULL;
	clear();
}

VA(0x00562430, 0x1e0)
void t_battlefield::clear()
{
	t_combat_object_list::iterator object = objects_begin();
	t_combat_object_list::iterator stop = objects_end();

	for (; object != stop; object++)
		(*object)->on_battlefield_destruction();
	m_attackable_obstacles.clear();
	m_attacks.clear();
	m_creatures.clear();
	m_default_spell = NULL;
	m_drift_windows.clear();
	m_escaped_creatures.clear();
	m_gate = NULL;
	m_last_moused_creature = NULL;
	m_objects.clear();
	m_pending_actions.clear();
	m_selected_creatures.clear();
	m_spell = NULL;
	m_target = NULL;
	m_castle_objects.clear();
	m_message_displayer->erase_action_message();
	m_shading_creature = NULL;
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

	size <<= k_subcell_shift;
	rect.top_left = position;
	rect.bottom_right = position + size;
	rect.top_left >>= k_subcell_shift;
	rect.bottom_right.column += 15;
	rect.bottom_right.row += 15;
	rect.bottom_right >>= k_subcell_shift;

	for (point.row = rect.top(); point.row < rect.bottom(); point.row++)
	{
		for (point.column = rect.left(); point.column < rect.right(); point.column++)
		{
			if (!battlefield.is_valid(point))
				continue;
			battlefield.get_cell(point).set_terrain_type(k_terrain_grass, k_grass_dry);
		}
	}
}

// Evidence: the first version, 1.0, has the same code for a text with an unsigned i, with the local
// that the debug build sets to 0 in front of the test for the gate, and with the column first in
// mark_as_grass. The name and the type of the local are not known.
VA(0x00562620, 0x564)
void t_battlefield::place_castle(t_combat_castle const& castle, std::vector<t_combat_object_model_cache> const& models,
                                 t_town_type town_type)
{
	std::vector<t_combat_castle_item> const& items = castle.get_objects();
	t_combat_object_model_cache              cache;
	t_cached_ptr<t_compound_object_model>    model;
	t_map_point_2d                           position;

	m_castle_row = 0;
	for (unsigned int i = 0; i < items.size(); i++)
	{
		cache = models[i];
		model = cache.get();
		position = items[i].position;

		int row = model->get_footprint_size().row + (position.row >> k_subcell_shift);

		if (row > m_castle_row)
			m_castle_row = row;
		if (model->get_segments().size() == 1)
		{
			t_stationary_combat_object* object = new t_stationary_combat_object(*this, cache, true);

			if (!object->is_underlay())
				m_castle_objects.push_back(object);
			place_object(object, position);
		}
		else
		{
			t_counted_ptr<t_compound_object> object;
			t_castle_gate*                   gate = NULL; // Dead in retail (never read)

			if (model->get_type() == k_obstacle_castle_gate)
			{
				m_gate = new t_castle_gate(*this, cache, town_type);
				object = m_gate.get();
				m_gate->enable_animation(false);
			}
			else
				object = new t_compound_object(cache);
			object->place(*this, position);

			std::vector<t_stationary_combat_object*> const& segments = object->get_objects();

			for (int j = 0; j < segments.size(); j++)
				m_castle_objects.push_back(segments[j]);
		}
		mark_as_grass(*models[i].get(), items[i].position, *this);
	}
}

// Two ships have a map each, in which the cells of the other one lie outside, and are left as they
// are. The map of a bridge has the cells beside it outside: they cannot be entered and may get
// obstacles, while the open ones get none.
VA(0x00562c80, 0x204)
void t_battlefield::set_preset_passability_maps(std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > const& preset_maps)
{
	t_combat_window*  window = get_combat_window();
	t_combat_context* context = window->get_context();
	t_adv_map_point   location = context->get_location();
	bool              on_bridge = location.on_bridge;

	for (int i = 0; i < preset_maps.size(); i++)
	{
		t_counted_ptr<t_battlefield_passablity_map> map = preset_maps[i]->get_passability_map();
		t_map_point_2d                              point;

		if (m_cell_map.get_size() != map->get_size())
			continue;
		for (point.row = m_cell_map.get_size(); point.row-- != 0;)
		{
			point.column = m_cell_map.get_row_start(point.row);

			int end = m_cell_map.get_row_end(point.row);

			if (point.column != map->get_row_start(point.row) || end != map->get_row_end(point.row))
				continue;

			t_battlefield_cell* cell = &m_cell_map.get(point);
			signed char const*  passability = &map->get(point);

			while (point.column < end)
			{
				switch (*passability)
				{
				case k_preset_cell_outside:
					if (on_bridge)
					{
						cell->set_forbidden(true);
						cell->set_no_grid(true);
						cell->set_obstacle_allowed(true);
					}
					break;
				case k_preset_cell_blocked:
					cell->set_forbidden(true);
					cell->set_no_grid(true);
					cell->set_obstacle_allowed(false);
					break;
				case k_preset_cell_open:
					cell->set_terrain_type(k_terrain_grass, k_grass_dry);
					cell->set_forbidden(false);
					cell->set_no_grid(false);
					cell->set_obstacle_allowed(!on_bridge);
					break;
				case k_preset_cell_no_obstacle:
					cell->set_terrain_type(k_terrain_grass, k_grass_dry);
					cell->set_forbidden(false);
					cell->set_no_grid(false);
					cell->set_obstacle_allowed(false);
					break;
				}
				cell++;
				passability++;
				point.column++;
			}
		}
	}
}

// The first and the last cell of each row cannot be entered, and neither can a strip along the
// whole upper edge.
//
// The map has only the cells that the view shows. From one column to the next it goes to the lower
// right, from one row to the next to the lower left, each time by half of a cell of 32 x 16 pixels.
// So cells with the same sum of row and column lie beside each other, and a limit for the sum cuts
// the strip off:
//
//     row 37, column 0            row 0, column 37
//               +------------------------+
//               |       forbidden        |  row + column <= 54
//               +------------------------+  y 144 of 1024
//               |                        |
//               |  row + 1    column + 1 |
//               |      /        \        |
//               |     v          v       |
//               +------------------------+
//     row 101, column 64          row 64, column 101
VA(0x00562e90, 0x7a)
void t_battlefield::set_forbidden_cells()
{
	t_map_point_2d point;

	point.row = m_cell_map.get_size();
	while (point.row-- != 0)
	{
		point.column = m_cell_map.get_row_start(point.row);

		int                 end = m_cell_map.get_row_end(point.row);
		t_battlefield_cell* cell = &m_cell_map.get(point);

		cell->set_forbidden(true);
		while (point.column < end)
		{
			if (point.column + point.row <= 54)
				cell->set_forbidden(true);
			cell++;
			point.column++;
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
		int other_depth = (*position)->get_depth();

		if (depth > other_depth)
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
	t_combat_creature_list::iterator position = m_creatures.begin();

	while (position != m_creatures.end())
	{
		if (position->get() == creature)
		{
			m_creatures.erase(position);
			return;
		}
		position++;
	}
}

VA(0x005631e0, 0xf3)
bool t_battlefield::object_hit_test(t_abstract_combat_object const& object, unsigned long time, t_screen_point const& point) const
{
	t_screen_point position = subcell_to_screen_point(object.get_position());

	return object.hit_test(time, point - position);
}

// Dead in retail (never called).
int t_battlefield::compute_terrain_height_under_object(t_abstract_combat_object const& object) const
{
	return compute_terrain_height_under_object(object, object.get_position());
}

VA(0x005632e0, 0x149)
int t_battlefield::compute_terrain_height(t_map_point_2d const& position) const
{
	t_map_point_2d cell = position >> k_subcell_shift;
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

	int height = (right - left) * offset.column / 16 + left;
	return height;
}

VA(0x00563430, 0x39)
int t_battlefield::compute_terrain_height(t_map_point_2d const& position, t_map_point_2d const& size) const
{
	t_map_point_2d center = position;

	center += size >> 1;
	return compute_terrain_height(center);
}

VA(0x00563470, 0x3e)
int t_battlefield::compute_terrain_height_under_object(t_abstract_combat_object const& object, t_map_point_2d const& position) const
{
	int            offset = object.get_footprint_size() << 3;
	t_map_point_2d center(position.row + offset, position.column + offset);

	return compute_terrain_height(center);
}

// Dead in retail (never called).
t_quad<t_battlefield_cell_vertex&> t_battlefield::get_cell_vertex_quad(t_map_point_2d const& position)
{
	t_level_map_point_2d point(position, 0);

	t_battlefield_cell_vertex& top = m_cell_vertex_map.get(point);
	point.row++;
	t_battlefield_cell_vertex& left = m_cell_vertex_map.get(point);
	point.column++;
	t_battlefield_cell_vertex& bottom = m_cell_vertex_map.get(point);
	point.row--;
	t_battlefield_cell_vertex& right = m_cell_vertex_map.get(point);

	return t_quad<t_battlefield_cell_vertex&>(left, top, right, bottom);
}

t_quad<t_battlefield_cell_vertex const&> t_battlefield::get_cell_vertex_quad(t_map_point_2d const& position) const
{
	t_level_map_point_2d point(position, 0);

	t_battlefield_cell_vertex const& top = m_cell_vertex_map.get(point);
	point.row++;
	t_battlefield_cell_vertex const& left = m_cell_vertex_map.get(point);
	point.column++;
	t_battlefield_cell_vertex const& bottom = m_cell_vertex_map.get(point);
	point.row--;
	t_battlefield_cell_vertex const& right = m_cell_vertex_map.get(point);

	return t_quad<t_battlefield_cell_vertex const&>(left, top, right, bottom);
}

t_point_2d<t_rational<int> > const& t_battlefield::get_view_ratio() const
{
	return get_battlefield_view_size(m_view_size).ratio;
}

VA(0x005634b0, 0x10)
t_screen_point const& t_battlefield::get_view_size() const
{
	return get_battlefield_view_size(m_view_size).size;
}

VA(0x005634c0, 0xbb)
void t_battlefield::initialize_cell_map(t_battlefield_terrain_map const& map)
{
	int            size = m_cell_map.get_size();
	t_map_point_2d point;

	for (point.row = 0; point.row < size; point.row++)
	{
		int stop = m_cell_map.get_row_end(point.row);
		int start = m_cell_map.get_row_start(point.row);

		for (point.column = start; point.column < stop; point.column++)
		{
			t_map_point_2d                    position = point >> 1;
			t_battlefield_terrain_tile const& tile = map.get_tile(position);

			m_cell_map.get(t_level_map_point_2d(point, 0)).set_terrain_type(tile.get_terrain(), tile.get_terrain_subtype());
		}
	}
}

// The map of the terrain has a vertex for every other one of the battlefield. Those
// between get the mean height.
//
//     column   0 1 2 3 4
//     row 0    T m T m T     T  a vertex of the terrain map
//         1    m x m x m     m  the mean of the two beside it or above and below it
//         2    T m T m T     x  the mean of the four around it
VA(0x00563580, 0x2f0)
void t_battlefield::initialize_cell_vertex_map(t_battlefield_terrain_map const& map)
{
	int            size = m_cell_vertex_map.get_size();
	t_map_point_2d point;
	t_map_point_2d position;

	for (position.row = 0, point.row = 0; position.row < size; position.row += 2, point.row++)
	{
		int start = m_cell_vertex_map.get_row_start(position.row);
		int stop = m_cell_vertex_map.get_row_end(position.row);

		position.column = start;
		if (position.column & 1)
			position.column++;
		for (point.column = position.column >> 1; position.column < stop; position.column += 2, point.column++)
		{
			int height = map.get_tile_vertex(point).get_height();
			m_cell_vertex_map.get(t_level_map_point_2d(position, 0)).set_height(height);
		}
		position.column = start;
		if (!(position.column & 1))
			position.column++;
		for (point.column = position.column >> 1; position.column < stop; position.column += 2, point.column++)
		{
			int height = map.get_tile_vertex(point).get_height();

			t_map_point_2d next(point.row, point.column + 1);

			height += map.get_tile_vertex(next).get_height();
			m_cell_vertex_map.get(t_level_map_point_2d(position, 0)).set_height((height + 1) / 2);
		}
	}
	for (position.row = 1, point.row = 0; position.row < size; position.row += 2, point.row++)
	{
		int start = m_cell_vertex_map.get_row_start(position.row);
		int stop = m_cell_vertex_map.get_row_end(position.row);

		position.column = start;
		if (position.column & 1)
			position.column++;
		for (point.column = position.column >> 1; position.column < stop; position.column += 2, point.column++)
		{
			int height = map.get_tile_vertex(point).get_height();

			t_map_point_2d next(point.row + 1, point.column);

			height += map.get_tile_vertex(next).get_height();
			m_cell_vertex_map.get(t_level_map_point_2d(position, 0)).set_height((height + 1) / 2);
		}
		position.column = start;
		if (!(position.column & 1))
			position.column++;
		for (point.column = position.column >> 1; position.column < stop; position.column += 2, point.column++)
		{
			t_quad<t_battlefield_terrain_tile_vertex const&> vertices = map.get_tile_vertex_quad(point);

			int height = vertices.top.get_height() + vertices.left.get_height() + vertices.bottom.get_height()
			             + vertices.right.get_height();
			m_cell_vertex_map.get(t_level_map_point_2d(position, 0)).set_height((height + 2) / 4);
		}
	}
}

static int const k_idle_check_delay = 500; // while no creature stands and waits, in milliseconds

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
		set_delay(k_idle_check_delay);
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

	chosen->set_animation(k_combat_actor_action_fidget);

	int delay = chosen->get_frame_count(k_combat_actor_action_fidget) * 1000 / chosen->get_frames_per_second();

	delay += random(1000, 3000);
	set_delay(delay);
}

VA(0x00563a30, 0x17)
void t_battlefield::invalidate(t_abstract_combat_object& object) const
{
	if (m_viewer != NULL)
		m_viewer->invalidate_object(object);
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
		offset.column = 0;
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*stamp++)
				continue;
			cell = position + offset;
			if (is_valid(cell))
				m_cell_map.get(cell).add(object);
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
		offset.column = 0;
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*stamp++)
				continue;
			cell = position + offset;
			if (m_cell_map.is_valid(cell))
				m_cell_map.get(cell).remove(object);
		}
	}
}

VA(0x00563b90, 0x149)
void t_battlefield::place_object(t_counted_ptr<t_abstract_combat_object> object, t_map_point_3d const& position)
{
	object->move(*this, position);
	assert(object->get_position() == position);
	assert(object->get_list_position() == NULL);

	int                            depth = object->get_depth();
	t_combat_object_list::iterator place = m_objects.begin();

	for (; place != m_objects.end(); ++place)
	{
		int place_depth = (*place)->get_depth();

		if (depth >= place_depth)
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
	assert(object.get_list_position() != NULL);

	int                                                 depth = object.get_depth();
	t_combat_object_list::iterator                      position = object.get_list_position();
	t_combat_object_list::iterator                      place = next_iterator(position);
	std::list<t_counted_ptr<t_abstract_combat_object> > list;

	list.splice(list.end(), m_objects, position);
	while (place != m_objects.begin())
	{
		int other_depth = (*prior_iterator(place))->get_depth();

		if (depth < other_depth)
			break;
		--place;
	}
	while (place != m_objects.end())
	{
		int other_depth = (*place)->get_depth();

		if (depth > other_depth)
			break;
		++place;
	}
	m_objects.splice(place, list, position);
	invalidate(object);
}

VA(0x00563e60, 0x232)
void t_battlefield::change_model(t_combat_creature& creature, t_cached_ptr<t_combat_actor_model> model)
{
	assert(creature.get_list_position() != NULL);
	invalidate(creature);

	int old_size = creature.get_footprint_size();
	int new_size = model->get_footprint_size();

	if (old_size != new_size)
	{
		t_map_point_3d position = creature.get_footprint_center();
		int            offset = new_size << 3;

		position.row -= offset;
		position.column -= offset;
		position.row &= ~15;
		position.column &= ~15;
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
	assert(object.get_list_position() != NULL);
	if (position == object.get_position())
		return;

	t_map_point_2d old_cell = object.get_cell_position();
	t_map_point_2d new_cell = position;

	new_cell >>= k_subcell_shift;

	invalidate(object);
	if (new_cell != old_cell)
	{
		object.on_moving();
		unstamp(&object, object.get_footprint(), object.get_cell_position());
		if (position.height != object.get_position().height)
		{
			int height = compute_terrain_height_under_object(object, position);

			object.set_shadow_displacement(position.height - height, *this);
		}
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
	if (object->get_list_position() == NULL)
		return;
	m_objects.erase(object->get_list_position());
	object->set_list_position(NULL);
	unstamp(object, object->get_footprint(), object->get_cell_position());
	object->on_removed();
	invalidate(*object);
	if (object->blocks_movement())
		m_data_cache.clear_paths();
}

// Evidence: the places of the asserts from here on and the lengths of their conditions are those of
// the debug build, the words are ours where nothing else is noted. The members stand in the order
// of their original names, and read and write keep it: the one between the original hits and the
// selected creatures is the count of the animations, the one before the turn is the state.
VA(0x005643e0, 0x4c)
void t_battlefield::set_current_action(t_combat_actor& actor, t_combat_actor_action_id action, int frame)
{
	assert(action >= 0 && action < k_combat_actor_action_count);
	if (action == actor.get_current_action() && frame == actor.get_current_frame_num())
		return;
	invalidate(actor);
	actor.set_current_action(action, frame);
	invalidate(actor);
}

VA(0x00564430, 0x4e)
void t_battlefield::set_current_direction(t_combat_actor& actor, t_direction direction)
{
	assert(direction >= 0 && direction < k_direction_count);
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
	assert(direction >= 0 && direction < k_direction_count);
	assert(action >= 0 && action < k_combat_actor_action_count);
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

// Goes from the cell below the point downward, to the right and to the left in turn, until the
// point lies above the lower edge.
//
// The way down stays in the half of the first cell that has the point, 16 pixels wide. In it each
// cell shows one of its halves, by turns the left and the right one:
//
//     |     / |
//     |   / 1 |     1  the first cell, here its left half
//     | /     |
//     | \     |
//     |   \   |     2  one row on, its right half
//     | 2   \ |
//     |     / |
//     |   / 3 |     3  one column on, its left half
//     | /     |
//     | \     |
//
// `distance` counts from the upper end of the lower edge, so it turns round with each cell.
VA(0x00564540, 0x5f4)
bool t_battlefield::raw_cell_hit_test(t_point_2d<t_rational<int> > const& point, t_map_point_2d& result) const
{
	static t_rational<int> const s_cell_width(32);
	static t_rational<int> const s_half_cell_width = s_cell_width / 2;
	static t_rational<int> const s_cell_height(16);
	static t_rational<int> const s_half_cell_height = s_cell_height / 2; // Dead in retail (never read)

	int             offset_y = (m_cell_map.get_size() * 16 - k_battlefield_height) / 2 - m_base_height;
	int             offset_x = -k_battlefield_width / 2;
	t_screen_point  offset(offset_x, offset_y);
	t_rational<int> x = (point.x + offset.x) / s_cell_width;
	t_rational<int> y = (point.y + offset.y) / s_cell_height;
	t_map_point_2d  cell(round_down(y - x), round_down(y + x));

	if (!m_cell_map.is_valid(t_level_map_point_2d(cell, 0)))
		return false;

	t_screen_point  corner = convert_map_point_to_screen(cell, k_combat_tile_height, k_battlefield_size, m_cell_map.get_size());
	t_rational<int> distance(0);
	t_map_point_2d  vertex = cell;
	bool            is_left;

	if (point.x >= corner.x)
	{
		distance = corner.x + s_half_cell_width - point.x;
		vertex.column++;
		is_left = false;
	}
	else
	{
		distance = point.x - (corner.x - s_half_cell_width);
		vertex.row++;
		is_left = true;
	}

	t_battlefield_cell_vertex const& top = get_cell_vertex(vertex);
	int                              height = corner.y + 8 - top.get_height() + m_base_height;

	for (;;)
	{
		if (!m_cell_map.is_valid(t_level_map_point_2d(cell, 0)))
			return false;

		t_battlefield_cell_vertex const& next = get_cell_vertex(cell + t_map_point_2d(1, 1));
		int                              bottom = corner.y + 16 - next.get_height() + m_base_height;
		t_rational<int>                  edge = height + (bottom - height) * distance / s_half_cell_width;

		if (point.y < edge)
			break;
		if (is_left)
			cell.row++;
		else
			cell.column++;
		is_left = !is_left;
		height = bottom;
		distance = s_half_cell_width - distance;
		corner.y += 8;
	}
	result = cell;
	return true;
}

VA(0x00564b80, 0x180)
t_screen_point t_battlefield::cell_to_screen_point(t_map_point_3d const& position) const
{
	t_screen_point                      result =
		convert_map_point_to_screen(position, k_combat_tile_height, k_battlefield_size, m_cell_map.get_size());
	t_point_2d<t_rational<int> > const& ratio = get_view_ratio();

	result.x = round_to_nearest(result.x * ratio.x);

	result.y = round_to_nearest((m_base_height - position.height + result.y) * ratio.y);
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
	t_screen_point                      result = convert_map_point_to_screen(position, 1, k_battlefield_size, m_cell_map.get_size() * 16);
	t_point_2d<t_rational<int> > const& ratio = get_view_ratio();

	result.x = round_toward_zero(result.x * ratio.x);

	result.y = round_toward_zero((m_base_height - position.height + result.y) * ratio.y);
	return result;
}

// Dead in retail (never called).
std::list<t_counted_ptr<t_abstract_combat_object> >::iterator
t_battlefield::object_hit_test(unsigned long time, t_screen_point const& point)
{
	std::list<t_counted_ptr<t_abstract_combat_object> >::iterator position = m_objects.begin();
	std::list<t_counted_ptr<t_abstract_combat_object> >::iterator stop = m_objects.end();

	for (; position != stop; ++position)
	{
		if (object_hit_test(**position, time, point))
			break;
	}
	return position;
}

VA(0x00564e70, 0x251)
bool t_battlefield::cell_hit_test(t_screen_point const& point, t_map_point_2d& cell) const
{
	unsigned long                                time = get_time();
	t_combat_object_list const&                  objects = m_viewer->get_objects(point);
	t_combat_object_list::const_reverse_iterator position;
	t_combat_object_list::const_reverse_iterator stop;

	position = objects.rbegin();
	stop = objects.rend();
	for (; position != stop; ++position)
	{
		t_stationary_combat_object* object = dynamic_cast<t_stationary_combat_object*>(position->get());

		if (object == NULL)
			continue;
		if (object->get_obstacle_type() != k_obstacle_castle_tower)
			continue;
		if (!object_hit_test(**position, time, point))
			continue;
		cell = object->get_footprint_center() >> k_subcell_shift;
		return true;
	}
	return raw_cell_hit_test(point, cell);
}

VA(0x005650d0, 0x1df)
t_abstract_combat_object* t_battlefield::attackable_hit_test(t_screen_point const& point) const
{
	t_combat_object_list::const_reverse_iterator position;
	t_combat_object_list::const_reverse_iterator stop;
	t_map_point_2d                               cell;

	if (cell_hit_test(point, cell))
	{
		t_abstract_combat_object* object = m_cell_map.get(cell).get_attackable_object();

		if (object != NULL && object->can_be_attacked())
			return object;
	}

	unsigned long time = get_time();

	position = m_objects.rbegin();
	stop = m_objects.rend();
	for (; position != stop; ++position)
	{
		if (!(*position)->can_be_attacked())
			continue;
		if (object_hit_test(**position, time, point))
			return *position;
	}
	return NULL;
}

// Dead in retail (never called).
std::list<t_counted_ptr<t_abstract_combat_object> >::const_iterator
t_battlefield::object_hit_test(unsigned long time, t_screen_point const& point) const
{
	std::list<t_counted_ptr<t_abstract_combat_object> >::const_iterator position = m_objects.begin();
	std::list<t_counted_ptr<t_abstract_combat_object> >::const_iterator stop = m_objects.end();

	for (; position != stop; ++position)
	{
		if (object_hit_test(**position, time, point))
			break;
	}
	return position;
}

VA(0x005652b0, 0xe4)
bool t_battlefield::off_map(int size, t_map_point_2d const& position) const
{
	t_map_point_2d            cell;
	t_map_point_2d            offset;
	t_combat_footprint const& footprint = get_combat_footprint(size);

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		offset.column = 0;
		cell = position + offset;

		bool const* stamp = footprint[offset.row];

		while (!*stamp)
		{
			stamp++;
			cell.column++;
		}
		if (!m_cell_map.is_valid(cell))
			return true;
		offset.column = size - 1;
		cell = position + offset;
		stamp = footprint[offset.row] + size - 1;
		while (!*stamp)
		{
			stamp--;
			cell.column--;
		}
		if (!m_cell_map.is_valid(cell))
			return true;
	}
	return false;
}

VA(0x005653a0, 0x1f)
bool t_battlefield::off_map(t_combat_object_base const& object, t_map_point_2d const& position) const
{
	t_combat_footprint const& footprint = object.get_footprint();
	int                       size = footprint.get_size();

	return off_map(size, position);
}

// Dead in retail (never called): the same test, as if the object `ignored` were not there.
bool t_battlefield::can_place(t_combat_object_base const& object, t_map_point_2d const& position,
                              t_abstract_combat_object const* ignored) const
{
	t_combat_footprint const& footprint = object.get_footprint();
	int                       size = footprint.get_size();
	t_map_point_2d            cell;
	t_map_point_2d            offset;
	bool const*               stamp = footprint.get();
	bool                      is_creature = object.is_creature(); // Dead in retail (never used)

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*stamp++)
				continue;
			cell = position + offset;
			if (!is_valid(cell))
				return false;
			if (m_cell_map.get(cell).is_blocked(&object, ignored))
				return false;
		}
	}
	return true;
}

VA(0x005653c0, 0xcd)
bool t_battlefield::can_place(t_combat_object_base const& object, t_map_point_2d const& position) const
{
	t_combat_footprint const& footprint = object.get_footprint();
	int                       size = footprint.get_size();
	t_map_point_2d            cell;
	t_map_point_2d            offset;
	bool const*               stamp = footprint.get();
	bool                      is_creature = object.is_creature(); // Dead in retail (never used)

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*stamp++)
				continue;
			cell = position + offset;
			if (!is_valid(cell))
				return false;
			if (m_cell_map.get(cell).is_blocked(&object))
				return false;
		}
	}
	return true;
}

// It also wants the cells one past the lower and the right edge to be on the map.
VA(0x00565490, 0x149)
bool t_battlefield::can_place(t_map_point_2d const& position, int size) const
{
	t_combat_footprint const& footprint = get_combat_footprint(size);
	t_map_point_2d            cell;
	t_map_point_2d            offset;
	bool const*               stamp = footprint.get();

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		offset.column = 0;
		cell = position + offset;
		if (!m_cell_map.is_valid(cell))
			return false;
		offset.column = size;
		cell = position + offset;
		if (!m_cell_map.is_valid(cell))
			return false;
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*stamp++)
				continue;
			cell = position + offset;
			if (m_cell_map.get(cell).is_blocked(NULL))
				return false;
		}
	}
	cell = position + offset;
	if (!m_cell_map.is_valid(cell))
		return false;
	return true;
}

VA(0x005655e0, 0x1c5)
void t_battlefield::set_buttons()
{
	if (m_combat_window == NULL || !m_combat_window->is_open())
		return;
	if (m_state != k_combat_state_player_turn || m_is_dialog_delay)
	{
		m_combat_window->enable_all_buttons(false);
		m_combat_window->show_cancel_spell_button(false);
		if (m_state != k_combat_state_ended
		    && ((m_combat_window->is_local(false) && m_auto_combat[k_combat_side_attacker])
		        || (m_combat_window->is_local(true) && m_auto_combat[k_combat_side_defender])))
			m_combat_window->enable_auto_combat(true);
		return;
	}
	m_cursor_mode = m_acting_creature->get_preferred_action();
	if (m_cursor_mode == k_combat_cursor_mode_spell && m_acting_creature->get_spell_points() == 0)
		m_cursor_mode = k_combat_cursor_mode_ranged;
	if (m_cursor_mode == k_combat_cursor_mode_ranged && !can_shoot(*m_acting_creature))
		m_cursor_mode = k_combat_cursor_mode_melee;
	m_combat_window->set_cursor_mode(m_cursor_mode);
	if (m_spell == NULL)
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

VA(0x005657b0, 0x22)
void t_battlefield::set_cursor_mode(t_combat_cursor_mode mode)
{
	m_acting_creature->set_preferred_action(mode);
	m_cursor_mode = mode;
	m_combat_window->set_cursor_mode(mode);
}

DATA_AT(0x00aa10e8)
static t_external_string const k_text_melee("melee.combat");
DATA_AT(0x00aa10d0)
static t_external_string const k_text_ranged("ranged.combat");
DATA_AT(0x00aa10b8)
static t_external_string const k_text_move("move.combat");
DATA_AT(0x00aa10a0)
static t_external_string const k_text_cast_spell("cast_spell.combat");
DATA_AT(0x00aa1088)
static t_external_string const k_text_strike_and_return("strike_and_return.misc");

VA(0x00565d30, 0x4bf)
void t_battlefield::cursor_mode_menu(t_button* button)
{
	t_scroll_menu*                    menu = new t_scroll_menu(m_combat_window);
	t_handler_1<t_combat_cursor_mode> handler;

	handler = bound_handler(*this, &t_battlefield::set_cursor_mode);
	if (m_acting_creature->get_spell_points() > 0)
		menu->add_item(k_text_cast_spell, add_argument(handler, k_combat_cursor_mode_spell));
	menu->add_item(k_text_melee, add_argument(handler, k_combat_cursor_mode_melee));
	menu->add_item(k_text_move, add_argument(handler, k_combat_cursor_mode_move));
	if (can_shoot(*m_acting_creature))
		menu->add_item(k_text_ranged, add_argument(handler, k_combat_cursor_mode_ranged));
	if (m_acting_creature->has_ability(k_ability_strike_and_return))
		menu->add_item(k_text_strike_and_return, add_argument(handler, k_combat_cursor_mode_strike_and_return));
	menu->open(m_combat_window->to_client(button->get_screen_rect()).top_left());
}

DATA_AT(0x00a58c44)
static char const* k_message_icon_names[k_message_icon_count]
	= { "damage", "death", "heal", "stoned", "angel", "spell_points", "good_luck", "bad_luck", "shield" };

VA(0x005668f0, 0x1e8)
static t_cached_ptr<t_bitmap_group> get_message_icon(double scale)
{
	static std::vector<t_bitmap_group_cache> s_caches;
	static std::vector<double>               s_scales;

	int i;

	for (i = 0; i < s_scales.size(); i++)
	{
		if (s_scales[i] == scale)
			break;
	}
	if (i == s_scales.size())
	{
		s_caches.push_back(t_bitmap_group_cache("icons.combat_messages", scale));
		s_scales.push_back(scale);
	}
	return s_caches[i].get();
}

VA(0x005666b0, 0x23c)
static void add_message_icon(t_battlefield& battlefield, t_message_icon icon, t_window* text_window, t_window* window)
{
	t_screen_point               point;
	t_cached_ptr<t_bitmap_group> bitmaps;

	bitmaps = get_message_icon(battlefield.get_model_scale());
	point = text_window->get_screen_rect().top_right();
	point = window->to_client(point);
	// the parent keeps it
	t_window* icon_window = new t_bitmap_group_window(bitmaps, point, k_message_icon_names[icon], window);
}

VA(0x005661f0, 0x4b4)
void t_battlefield::add_damage_text(t_combat_creature const& creature, int damage, int losses)
{
	if (!get_show_combat_damage() && (!get_show_combat_deaths() || losses == 0))
		return;

	t_screen_point       point;
	t_map_point_3d       position = creature.get_position();
	t_pixel_24           color = creature.get_message_color();
	std::string          text;
	t_cached_ptr<t_font> font = get_font(int(get_model_scale() * 40.0));
	t_message_icon       icon = k_message_icon_damage;

	if (creature.got_good_luck())
		icon = k_message_icon_good_luck;
	if (creature.got_bad_luck())
		icon = k_message_icon_bad_luck;
	position.height += creature.get_height();
	point = subcell_to_screen_point(position);

	t_screen_point  drift(-1, -1);
	t_screen_point  size(0, 0);
	int             duration = 300000 / get_combat_animation_speed();
	t_timed_window* window = new t_timed_window(point, m_viewer, duration, drift, k_text_drift_delay);
	t_text_window*  text_window;

	if (get_show_combat_damage())
	{
		text = format_string("-%i", damage);
		text_window = new t_text_window(font, t_screen_point(0, 0), window, text, color);
		size = text_window->get_client_rect().size();
		text_window->set_drop_shadow(true, t_pixel_24(0, 0, 0));
		add_message_icon(*this, icon, text_window, window);
	}
	if (losses > 0 && get_show_combat_deaths())
	{
		text = format_string("-%i", losses);
		text_window = new t_text_window(font, size, window, text, color);
		text_window->set_drop_shadow(true, t_pixel_24(0, 0, 0));
		size.x -= text_window->get_width();
		if (size.x < 0)
			size.x = 0;
		text_window->move(size);
		add_message_icon(*this, k_message_icon_killed, text_window, window);
	}
	add_drift_window(window);
}

VA(0x00566b60, 0x34c)
void t_battlefield::add_text(t_abstract_combat_object& object, std::string const& text, t_pixel_24 const& color, t_message_icon icon)
{
	t_screen_point               point;
	t_map_point_3d               position = object.get_position();
	t_cached_ptr<t_bitmap_group> bitmaps;

	switch (icon)
	{
	case k_message_icon_damage:
	case k_message_icon_absorbed:
		if (!get_show_combat_damage())
			return;
		break;
	case k_message_icon_killed:
		if (!get_show_combat_deaths())
			return;
		break;
	default:
		if (!get_show_other_combat_text())
			return;
		break;
	}
	position.height += object.get_height();
	point = subcell_to_screen_point(position);
	t_screen_point  drift(-1, -1);
	int             duration = 300000 / get_combat_animation_speed();
	t_timed_window* window = new t_timed_window(point, m_viewer, duration, drift, k_text_drift_delay);
	t_text_window*  text_window
		= new t_text_window(get_font(int(get_model_scale() * 40.0)),
	                        t_screen_point(0, 0), window, text, color);

	text_window->set_drop_shadow(true, t_pixel_24(0, 0, 0));
	if (icon != k_message_icon_none)
		add_message_icon(*this, icon, text_window, window);
	add_drift_window(window);
}

VA(0x00566eb0, 0x2dd)
void t_battlefield::add_drift_window(t_timed_window* window)
{
	t_screen_rect                                       rect = window->get_screen_rect();
	t_screen_rect                                       other_rect;
	std::list<t_counted_ptr<t_timed_window> >::iterator stop = m_drift_windows.end();
	std::list<t_counted_ptr<t_timed_window> >::iterator other = m_drift_windows.begin();
	t_screen_point                                      offset(0, 0);
	t_screen_point                                      drift = window->get_drift();
	t_screen_rect                                       local;

	local = m_viewer->to_client(rect);
	if (local.top < 0)
		rect += t_screen_point(0, -local.top);
	if (local.left < 0)
		rect += t_screen_point(-local.left, 0);
	while (other != stop)
	{
		other_rect = other->get()->get_screen_rect();
		if (other->get()->get_drift() == drift && intersect(rect, other_rect))
		{
			offset.y = other_rect.bottom - rect.top;
			rect += offset;
			other = m_drift_windows.begin();
		}
		else
			++other;
	}
	window->move_screen_rect(rect, true);
	local = m_viewer->to_client(rect);

	t_screen_point total = window->get_total_drift();

	if (local.top + total.y < 0)
		drift.y = 0;
	if (local.left + total.x < 0)
		drift.x = 0;
	window->set_drift(drift);

	t_handler_1<t_window*> handler;

	handler = bound_handler(*this, &t_battlefield::remove_drift_window);
	window->set_end_handler(handler);
	m_drift_windows.push_back(window);
}

VA(0x00567240, 0xba)
void t_battlefield::add_creature_label(t_abstract_combat_object* label)
{
	m_creature_labels.push_back(label);
}

VA(0x00567300, 0xb4)
void t_battlefield::remove_creature_label(t_abstract_combat_object* label)
{
	m_creature_labels.remove(label);
}

VA(0x005673c0, 0x263)
t_map_point_3d t_battlefield::compute_label_position(t_abstract_combat_object const* label, t_map_point_3d const& position) const
{
	t_screen_rect                                                       rect = label->get_rect();
	t_screen_rect                                                       other_rect;
	std::list<t_counted_ptr<t_abstract_combat_object> >::const_iterator other = m_creature_labels.begin();
	std::list<t_counted_ptr<t_abstract_combat_object> >::const_iterator stop = m_creature_labels.end();
	t_screen_point                                                      offset(0, 0);

	rect += subcell_to_screen_point(position);

	int top = rect.top;

	if (rect.top < 0)
		rect -= t_screen_point(0, rect.top);
	while (other != stop)
	{
		t_abstract_combat_object const* object = other->get();

		if (object == label)
		{
			++other;
			continue;
		}
		other_rect = object->get_rect() + object->get_screen_position();
		if (intersect(rect, other_rect))
		{
			offset.y = other_rect.bottom - rect.top + 1;
			rect += offset;
			other = m_creature_labels.begin();
		}
		else
			++other;
	}

	int moved = top - rect.top;

	moved = as(moved / get_view_ratio().y);

	t_map_point_3d result = position;

	result.height += moved;
	return result;
}

VA(0x00567630, 0x56)
void t_battlefield::remove_drift_window(t_window* window)
{
	std::list<t_counted_ptr<t_timed_window> >::iterator position = m_drift_windows.begin();
	std::list<t_counted_ptr<t_timed_window> >::iterator stop = m_drift_windows.end();

	while (position != stop)
	{
		if (position->get() == window)
		{
			m_drift_windows.erase(position);
			break;
		}
		++position;
	}
}

VA(0x00567690, 0x246)
void t_battlefield::add_prompt(t_combat_creature& creature, std::string const& text)
{
	t_screen_point point;
	t_map_point_3d position = creature.get_position();

	position.height += creature.get_height();
	point = subcell_to_screen_point(position);

	t_timed_window* window = new t_timed_window(point, m_viewer, k_text_duration, t_screen_point(0, 0), k_text_drift_delay);
	t_text_window*  text_window
		= new t_text_window(get_font(int(get_model_scale() * 30.0)),
	                        t_screen_point(0, 0), window, text, t_pixel_24(0, 255, 0));

	text_window->set_drop_shadow(true, t_pixel_24(0, 0, 0));
	window->fit_to_parent_rect();
}

DATA_AT(0x00aa1048)
static t_external_string const k_combat_action_regenerate_ability("combat_action.regenerate_ability");

// Retail bug: the text of the ability says that all hit points come back. For the Troll with its 45
// the 50 do that, for the Dark Champion with its 200 they do not. And with the ability the spell
// Regeneration does nothing, even if it is the stronger one.
VA(0x005679f0, 0x23d)
bool t_battlefield::check_regeneration(t_combat_creature& creature)
{
	if (creature.has_regenerated())
		return false;
	if (!creature.has_ability(k_ability_regeneration) && !creature.is_active(k_spell_regeneration))
		return false;
	if (creature.get_wounds() == 0)
		return false;

	int                     amount;
	t_combat_action_message message;

	message.set_creature(creature);
	if (creature.has_ability(k_ability_regeneration))
	{
		t_hero const* hero = creature.get_hero();

		if (hero == NULL)
			amount = 50;
		else
			amount = hero->get_level() * 2 + 20;
		message.set_text(k_combat_action_regenerate_ability);
	}
	else
	{
		amount = creature.get_effect_power(k_spell_regeneration);
		message.set_text(get_short_spell_name(k_spell_regeneration));
	}
	start_pre_action_animation(creature, k_spell_regeneration, message);
	if (amount > creature.get_wounds())
		amount = creature.get_wounds();
	creature.set_regenerated(true);
	creature.heal(amount);
	add_text(creature, format_string("+%i", amount), creature.get_message_color(), k_message_icon_heal);
	return true;
}

VA(0x00567c30, 0x62)
void t_battlefield::animation_started(t_counted_animation* animation)
{
	m_animation_count++;
	m_animations.push_back(animation);
}

VA(0x00567ca0, 0x60)
void t_battlefield::animation_ended(t_counted_animation* animation)
{
	m_animation_count--;
	m_animations.remove(animation);
}

VA(0x00567d00, 0x1ed)
void t_battlefield::remote_action_started(unsigned long action_id)
{
	t_counted_ptr<t_battlefield> reference = this;

	if (action_id > m_remote_action_id)
		m_remote_action_id = action_id;
	if (m_state == k_combat_state_turn_start && m_remote_action_id >= m_action_id && m_waits_for_remote_action)
	{
		m_waits_for_remote_action = false;
		if (m_creature_dialog != NULL && m_acting_creature != NULL && is_computer_controlled(*m_acting_creature))
			close_creature_dialog();
		choose_action();
		set_buttons();
	}
}

DATA_AT(0x00a58c68)
static t_spell k_incapacitating_spells[]
	= { k_spell_blind, k_spell_stun, k_spell_terror, k_spell_confusion, k_spell_summon_stinkbug };

// Gives the turn to the creature and plays what comes before it, one thing at each call: the
// animations of good and of bad morale, regeneration, the damage of poison and then of plague,
// each once, and the animation of one of the five spells above that keep it from acting.
// False if the creature does not act after all and the caller has to take the next one: the
// morale that was shown leaves it out, or it is incapacitated by something else. Otherwise it
// is selected and its side chooses the action.
VA(0x00567ef0, 0x706)
bool t_battlefield::set_acting(t_combat_creature* creature)
{
	assert(creature != NULL);
	m_data_cache.new_action();
	assert(m_animation_count == 0);
	if (m_acting_creature != NULL)
	{
		t_combat_label* label = m_acting_creature->get_label();

		select(*m_acting_creature, false);
		m_acting_creature->set_active_shadow(false);
		invalidate(*label);
		label->set_selected(false);
		invalidate(*label);
	}
	m_acting_creature = creature;
	m_spell = NULL;
	m_distance = 0;
	hide_movement_shading();

	t_spell spell = creature->get_default_spell();

	if (spell == k_spell_none)
		m_default_spell = NULL;
	else
		m_default_spell = create_combat_spell(*this, spell);
	m_sequence_loader.clear();
	m_acting_creature->set_defending(false);
	if (m_animation_count > 0)
		return true;

	if (show_good_morale())
		return m_acting_creature->got_good_morale();
	if (show_bad_morale())
		return !m_acting_creature->got_bad_morale();
	if (check_regeneration(*creature))
		return true;
	if (creature->is_active(k_spell_poison) && !creature->get_poison_checked())
	{
		t_combat_action_message message(*creature, get_short_spell_name(k_spell_poison), k_combat_action_message_priority_normal);

		creature->set_poison_checked(true);
		start_pre_action_animation(*creature, k_spell_poison, message);
		creature->add_damage(creature->get_effect_power(k_spell_poison), NULL, false, false, message);
		if (creature->get_new_damage() < creature->get_total_hits())
			creature->pre_action_flinch(message);
		creature->apply_damage(*this, true);
		if (creature->get_number() == 0)
			m_state = k_combat_state_action;
		return true;
	}
	if (creature->is_active(k_spell_plague) && !creature->get_plague_checked())
	{
		t_combat_action_message message(*creature, get_short_spell_name(k_spell_plague), k_combat_action_message_priority_normal);

		creature->set_plague_checked(true);
		start_pre_action_animation(*creature, k_spell_plague, message);
		creature->add_damage(creature->get_effect_power(k_spell_plague), NULL, false, false, message);
		if (creature->get_new_damage() < creature->get_total_hits())
			creature->pre_action_flinch(message);
		creature->apply_damage(*this, true);
		if (creature->get_number() == 0)
			m_state = k_combat_state_action;
		return true;
	}
	for (int i = 0; i < ELEMENTS_OF(k_incapacitating_spells); i++)
	{
		if (creature->is_active(k_incapacitating_spells[i]))
		{
			begin_action(false);

			t_combat_action_message message(*creature, get_short_spell_name(k_incapacitating_spells[i]),
			                                k_combat_action_message_priority_normal);

			start_animation(*creature, k_incapacitating_spells[i], message);
			return true;
		}
	}
	if (creature->is_incapacitated())
	{
		creature->set_moved(true);
		creature->decrement_durations();
		return false;
	}
	if (creature->has_ability(k_ability_mana_leech) && begin_mana_leech(*this))
		return true;
	m_state = k_combat_state_turn_start;
	m_cursor_mode = creature->get_preferred_action();
	creature->set_melee_action(t_counted_ptr<t_combat_ai_melee_action>());
	m_last_side_is_defender = creature->get_controller();

	t_combat_label* label = creature->get_label();

	invalidate(*label);
	label->set_selected(true);
	invalidate(*label);
	select(*creature, true);
	creature->set_active_shadow(true);
	m_combat_window->display_creature_ready(creature);
	m_user_action = NULL;

	update_retaliation();

	t_counted_ptr<t_battlefield> reference = this;

	choose_action();

	t_combat_creature_list::reverse_iterator label_position;

	for (label_position = m_creatures.rbegin(); label_position != m_creatures.rend(); ++label_position)
		(*label_position)->refresh_label_position(false);
	for (label_position = m_creatures.rbegin(); label_position != m_creatures.rend(); ++label_position)
		(*label_position)->refresh_label_position(true);
	return true;
}

VA(0x00568680, 0x5f)
t_direction get_direction(t_combat_object_base const& object, t_map_point_2d position, t_combat_object_base const& target,
                          t_map_point_2d target_position)
{
	int size = object.get_footprint_size();
	int offset = size << 15;

	position <<= 16;
	position.row += offset;
	position.column += offset;

	size = target.get_footprint_size();
	offset = size << 15;
	target_position <<= 16;
	target_position.row += offset;
	target_position.column += offset;
	return get_direction(position, target_position);
}

// Every call is expanded, so the program has no copy of its own.
int t_battlefield::get_ranged_damage(t_combat_creature const& creature, t_combat_creature const& target) const
{
	int damage = creature.get_damage(target, true, 0, k_wall_bonus_none);
	int factor = get_range_factor(creature, target);

	if (factor > 1)
		damage /= factor;
	if (damage < 1)
		damage = 1;
	return damage;
}

DATA_AT(0x00aa1030)
static t_external_string const k_combat_action_ranged_attack("combat_action.ranged_attack");
DATA_AT(0x00aa1018)
static t_external_string const k_combat_action_ranged_retaliation("combat_action.ranged_retaliation");

VA(0x00568900, 0x2b8)
void t_battlefield::begin_ranged_attack(t_combat_creature& creature, t_map_point_3d const& target, bool is_retaliation)
{
	t_counted_ptr<t_play_combat_animation> animation;
	t_combat_action_message                message(creature,
	                                               is_retaliation ? k_combat_action_ranged_retaliation : k_combat_action_ranged_attack,
	                                               k_combat_action_message_priority_low);
	t_direction                            direction = get_direction(creature.get_footprint_center(), target);

	m_sequence_loader.add(creature.get_cache(k_combat_actor_action_ranged, direction));
	animation = new t_play_combat_animation(creature, direction, k_combat_actor_action_ranged, true);
	animation->display_action_message(message);

	t_handler_1<t_combat_creature&> handler;

	handler = add_2nd_argument(add_3rd_argument(bound_handler(*this, &t_battlefield::create_missile), is_retaliation), target);
	animation->set_key_frame_handler(handler);
	animation->set_end_handler(m_end_animation_handler);
	creature.set_animation(animation);
	creature.expend_shot();
	m_data_cache.clear_paths();
}

VA(0x00568cc0, 0x142)
void t_battlefield::begin_ranged_attack(t_combat_creature& creature, t_combat_creature& target, bool is_retaliation)
{
	t_map_point_3d          position = target.get_footprint_center();
	t_combat_action_message message(creature, is_retaliation ? k_combat_action_ranged_retaliation : k_combat_action_ranged_attack,
	                                k_combat_action_message_priority_low);

	position.height += target.get_height() / 2;
	begin_ranged_attack(creature, position, is_retaliation);
	target.check_blocking();
	add_attack(&creature, &target, true, message);
}

VA(0x00568e10, 0xac)
void t_battlefield::preload_flinch(t_combat_creature& creature, t_direction direction)
{
	t_combat_actor_action_id action;

	// Retail bug: the direction that the creature turns to is lost here.
	direction = creature.get_current_direction();
	if (creature.get_new_damage() >= creature.get_total_hits())
		action = k_combat_actor_action_die;
	else
		action = k_combat_actor_action_flinch;
	m_sequence_loader.add(creature.get_cache(action, direction));
}

VA(0x00568ec0, 0x11)
void t_battlefield::preload_flinch(t_combat_creature& creature)
{
	preload_flinch(creature, creature.get_current_direction());
}

VA(0x00568ee0, 0x2fb)
void t_battlefield::check_ranged_retaliation(t_combat_creature* creature, t_combat_creature* target)
{
	t_combat_creature* victim = NULL;

	if (creature->has_retaliated() || !can_shoot(*creature) || !creature->is_awake())
		return;
	victim = get_ranged_target(*creature, *target);
	assert(victim != NULL);
	if (victim == NULL)
		return;
	creature->set_retaliated(!creature->has_ability(k_ability_unlimited_retaliation));
	if (creature->has_area_effect_attack())
		begin_area_effect_attack(*creature, victim->get_body_center(), true);
	else
		begin_ranged_attack(*creature, *victim, true);
	if (target != victim)
		preload_flinch(*victim);
	else
	{
		t_direction direction = get_direction(*target, *creature);

		preload_flinch(*target, direction);
	}

	t_direction direction = get_direction(*creature, *victim);

	preload_flinch(*creature, direction);
}

VA(0x005691e0, 0x127)
void t_battlefield::begin_action(bool ends_sanctuary)
{
	t_combat_creature_list::iterator position = m_selected_creatures.begin();

	m_state = k_combat_state_action;
	m_action_is_announced = false;
	if (ends_sanctuary)
		m_acting_creature->clear_spell(k_spell_sanctuary, t_combat_action_message());
	set_buttons();
	for (; position != m_selected_creatures.end(); position++)
	{
		(*position)->set_selection_shadow(false);
		(*position)->set_active_shadow(false);
		(*position)->set_selected(false);
	}
	m_selected_creatures.clear();
	set_transparency();
}

VA(0x00569310, 0x19e)
void t_battlefield::begin_area_effect_attack(t_combat_creature& creature, t_map_point_3d const& target, bool is_retaliation)
{
	t_combat_creature_list           targets;
	t_combat_creature_list::iterator position;
	t_combat_action_message          message(creature,
	                                         is_retaliation ? k_combat_action_ranged_retaliation : k_combat_action_ranged_attack,
	                                         k_combat_action_message_priority_low);

	targets = get_area_targets(target, creature);
	for (position = targets.begin(); position != targets.end(); position++)
	{
		preload_flinch(**position);
		(*position)->check_blocking();
		add_attack(&creature, *position, true, message);
	}
	begin_ranged_attack(creature, target, is_retaliation);
}

VA(0x005694b0, 0x100)
void t_battlefield::begin_ranged_attack(t_map_point_2d const& target)
{
	t_combat_creature* creature = m_acting_creature;
	int                attacks = creature->get_attacks(true);
	t_map_point_3d     position(target, 0);

	m_target = NULL;
	begin_action(true);
	add_action(add_argument(bound_handler(*this, &t_battlefield::end_ranged_attack), attacks - 1), false);
	position <<= k_subcell_shift;
	position += k_half_battlefield_cell;
	position.height = compute_terrain_height(position);
	m_target_position = position;
	begin_area_effect_attack(*creature, position, false);
}

VA(0x005695b0, 0x474)
void t_battlefield::begin_ranged_attack(t_combat_creature* target)
{
	t_combat_creature* creature = m_acting_creature;
	int                attacks = creature->get_attacks(true);

	begin_action(true);
	m_target = target;
	if (target->has_retaliated() || !can_shoot(*target))
	{
		add_action(add_argument(bound_handler(*this, &t_battlefield::end_ranged_attack), attacks - 1), false);
		begin_ranged_attack(*creature, *target, false);
		preload_flinch(*target);
		return;
	}

	bool is_first = creature->has_ability(k_ability_ranged_first_strike);
	bool target_is_first = target->has_ability(k_ability_ranged_first_strike);

	if (!target->is_awake())
	{
		is_first = true;
		target_is_first = false;
	}
	t_combat_creature* victim = get_ranged_target(*target, *creature);

	assert(victim != NULL);
	if (!is_first || target_is_first)
	{
		add_action(add_argument(bound_handler(*this, &t_battlefield::end_ranged_attack), attacks - 1), false);
		begin_ranged_attack(*creature, *target, false);
		check_ranged_retaliation(target, m_acting_creature);
		return;
	}
	add_action(bound_handler(*this, &t_battlefield::begin_ranged_retaliation), false);
	begin_ranged_attack(*creature, *target, false);
	preload_flinch(*target);
}

VA(0x00569a30, 0xb3)
bool t_battlefield::begin_ranged_attack(t_combat_target const& target)
{
	if (target.get_type() == k_combat_target_position)
	{
		begin_ranged_attack(*target.get_position());
		return true;
	}
	if (target.get_type() == k_combat_target_creature)
	{
		begin_ranged_attack(target.get_creature().get());
		return true;
	}
	return false;
}

// Retail bug: nobody asks here whether the creature is awake, as end_melee_attack does. A shooter
// who is stunned by the answer to its first shot still shoots a second time.
VA(0x00569b10, 0x36c)
void t_battlefield::end_ranged_attack(int attacks)
{
	if (attacks <= 0 || m_acting_creature->get_number() <= 0)
	{
		m_acting_creature->clear_spell(k_spell_berserk, t_combat_action_message());
		return;
	}

	t_handler handler;

	handler = add_argument(bound_handler(*this, &t_battlefield::end_ranged_attack), attacks - 1);
	if (m_target == NULL)
	{
		t_combat_creature_list targets = get_area_targets(m_target_position, *m_acting_creature);

		if (targets.empty())
		{
			m_acting_creature->clear_spell(k_spell_berserk, t_combat_action_message());
			return;
		}
		assert(m_acting_creature->has_area_effect_attack());
		add_action(handler, false);
		begin_area_effect_attack(*m_acting_creature, m_target_position, false);
		return;
	}

	t_combat_creature* target = dynamic_cast<t_combat_creature*>(m_target.get());

	if (target->get_number() <= 0)
	{
		m_acting_creature->clear_spell(k_spell_berserk, t_combat_action_message());
		return;
	}
	add_action(handler, false);
	begin_ranged_attack(*m_acting_creature, *target, false);
}

// What follows when only the attacker shoots first.
//
// Retail bug: if the first shot has killed the target, the spell Berserk stays on the attacker,
// although it has attacked.
VA(0x00569e80, 0xb6)
void t_battlefield::begin_ranged_retaliation()
{
	t_combat_creature* creature = m_acting_creature;
	t_combat_creature& target = dynamic_cast<t_combat_creature&>(*m_target);
	int                attacks = creature->get_attacks(true) - 1;

	if (creature->get_number() > 0 && target.get_number() > 0)
	{
		if (!target.is_awake())
		{
			end_ranged_attack(attacks);
			return;
		}
		check_ranged_retaliation(&target, creature);
		add_action(add_argument(bound_handler(*this, &t_battlefield::end_ranged_attack), attacks), false);
	}
}

VA(0x00569f40, 0x246)
void t_battlefield::create_missile(t_combat_creature& creature, t_map_point_3d target, bool is_retaliation)
{
	t_handler_2<t_counted_ptr<t_combat_creature>, t_map_point_2d> handler;
	t_map_point_3d                                                offset;
	t_combat_action_message message(creature, is_retaliation ? k_combat_action_ranged_retaliation : k_combat_action_ranged_attack,
	                                k_combat_action_message_priority_low);
	t_missile_strike_data   data(true, message);

	handler = add_3rd_argument(bound_handler(*this, &t_battlefield::missile_strike), data);
	offset = creature.get_missile_offset();
	launch_missile(creature.get_missile_type(), creature, offset, target, handler, message);
}

VA(0x0056a190, 0x2fa)
void t_battlefield::launch_missile(t_missile_type type, t_combat_creature& creature, t_map_point_3d const& start,
                                   t_map_point_3d const& end, t_handler_2<t_counted_ptr<t_combat_creature>, t_map_point_2d> handler,
                                   t_combat_action_message const& message)
{
	t_cached_ptr<t_combat_actor_model> model;
	t_combat_actor*                    missile = NULL;

	if (type != k_missile_none)
		model = get_combat_actor_model(type, get_model_scale());
	if (model != NULL)
		missile = new t_unsaved_combat_actor(this, model, k_combat_actor_action_walk, k_direction_northeast);
	if (missile == NULL)
	{
		handler(&creature, end);
		return;
	}

	t_counted_ptr<t_move_missile> animation;
	t_map_point_3d                position = start;
	int                           half_size = missile->get_half_footprint_size();

	position.row -= half_size;
	position.column -= half_size;
	place_object(missile, position);
	animation = new t_move_missile(*missile, creature, end, is_parabolic(type), handler);
	animation->display_action_message(message);
	missile->set_animation(animation);
}

namespace
{
	// Waits until the creature has ended what it does.
	class t_delayed_missile_impact : public t_handler_base_1<t_combat_creature&>
	{
	public:
		t_delayed_missile_impact(t_battlefield& battlefield, t_direction direction, t_counted_ptr<t_combat_creature> attacker,
		                         bool is_physical_attack, t_combat_action_message const& message)
			: m_battlefield(battlefield), m_direction(direction), m_attacker(attacker), m_is_physical_attack(is_physical_attack),
			  m_message(message)
		{
		}

		virtual void operator()(t_combat_creature& creature);

	private:
		t_battlefield&                   m_battlefield;
		t_direction                      m_direction;
		t_counted_ptr<t_combat_creature> m_attacker;
		bool                             m_is_physical_attack;
		t_combat_action_message          m_message;
	}; // SIZE(t_delayed_missile_impact, 0x34)

	VA(0x0056a550, 0xad)
	void t_delayed_missile_impact::operator()(t_combat_creature& creature)
	{
		m_battlefield.missile_impact(creature, m_direction, m_attacker, m_is_physical_attack, m_message);
	}
} // namespace

DATA_AT(0x00aa1000)
static t_external_string const k_combat_action_block("combat_action.block");

VA(0x0056a710, 0x395)
void t_battlefield::missile_impact(t_combat_creature& creature, t_direction direction, t_counted_ptr<t_combat_creature> attacker,
                                   bool is_physical_attack, t_combat_action_message message)
{
	if (creature.is_busy())
	{
		t_handler_1<t_combat_creature&> handler;

		handler = new t_delayed_missile_impact(*this, direction, attacker, is_physical_attack, message);
		creature.append_handler(handler);
		return;
	}
	if (creature.get_new_damage() >= creature.get_total_hits())
		set_current_direction(creature, direction);
	else
	{
		t_direction              new_direction = creature.get_current_direction();
		t_combat_actor_action_id action = k_combat_actor_action_flinch;
		bool                     is_animated = true;

		if (creature.check_guardian_robe())
			is_animated = false;
		if (creature.is_blocking_attack())
		{
			message.clear();
			message.set_creature(creature);
			message.set_text(k_combat_action_block);
			message.set_priority(k_combat_action_message_priority_normal);
			new_direction = direction;
			if (creature.has_action(k_combat_actor_action_block, new_direction))
			{
				start_animation(creature, k_spell_block, message);
				is_animated = true;
				action = k_combat_actor_action_block;
			}
		}
		if (is_animated)
			creature.set_animation(action, new_direction, m_end_animation_handler, message);
	}
	if (is_physical_attack)
	{
		t_attack attack(*this, attacker, &creature, true, creature.get_new_damage());

		attack.resolve();
	}
	else
		creature.apply_damage(*this, true);
	update_state();
}

VA(0x0056ad10, 0x489)
void t_battlefield::missile_strike(t_counted_ptr<t_combat_creature> attacker, t_map_point_2d position, t_missile_strike_data data)
{
	switch (attacker->get_creature_type())
	{
	case k_creature_none:
	case k_creature_catapult:
	{
		DATA_AT(0x00aa0fc8)
		static t_combat_actor_model_cache_set s_fireball_models("spells.fireball");

		if (attacker->get_creature_type() != k_creature_none || attacker->has_ability(k_ability_area_effect))
			start_cloud_animation(attacker, *this, s_fireball_models.get(get_model_scale()), position);
		break;
	}
	case k_creature_cyclops:
	case k_creature_gargantuan:
		start_boulder_animation(attacker, *this, position);
		break;
	}

	t_map_point_2d cell = position >> k_subcell_shift;

	if (data.get_is_physical_attack() && attacker->has_area_effect_attack())
	{
		t_combat_creature_list           targets = get_area_targets(position, *attacker);
		t_combat_creature_list::iterator target;

		for (target = targets.begin(); target != targets.end(); ++target)
		{
			t_direction direction = get_direction((*target)->get_footprint_center(), position);

			missile_impact(**target, direction, attacker, data.get_is_physical_attack(), data.get_message());
		}
	}
	else
	{
		t_combat_creature* target = get_creature(cell);

		if (target != NULL)
			missile_impact(*target, get_direction(*target, *attacker), attacker, data.get_is_physical_attack(), data.get_message());
	}
	update_state();
}

VA(0x0056b310, 0x220)
void t_battlefield::update_state()
{
	t_counted_ptr<t_battlefield> reference = this;

	switch (m_state)
	{
	case k_combat_state_player_turn:
	case k_combat_state_remote_turn:
	case k_combat_state_computer_turn:
		return;
	case k_combat_state_ended:
		return;
	case k_combat_state_none:
		while (m_animation_count == 0 && !m_pending_actions.empty())
		{
			t_handler handler = m_pending_actions.front();

			m_pending_actions.pop_front();
			handler();
		}
		if (m_animation_count <= 0)
		{
			if (m_acting_creature == NULL || m_acting_creature->get_number() <= 0 || !set_acting(m_acting_creature))
				select_next_creature();
		}
		break;
	case k_combat_state_action:
		while (m_animation_count == 0 && !m_pending_actions.empty())
		{
			t_handler handler = m_pending_actions.front();

			m_pending_actions.pop_front();
			handler();
		}
		if (m_animation_count <= 0)
		{
			m_acting_creature->set_moved(true);
			m_acting_creature->decrement_durations();
			m_spell = NULL;
			m_state = k_combat_state_none;
			select_next_creature();
		}
		break;
	}
}

VA(0x0056b530, 0x8)
void t_battlefield::end_pre_action_animation(t_window* window, t_combat_creature& creature)
{
	update_state();
}

// Folded with the one above.
void t_battlefield::end_spell(t_window* window, t_combat_creature& creature)
{
	update_state();
}

VA(0x0056b540, 0xba)
void t_battlefield::end_damage_spell(t_window* window, t_end_damage_spell_data data)
{
	if (data.get_spell() != k_spell_lightning)
	{
		data.get_creature()->check_flinch(data.get_message());
		data.get_creature()->apply_damage(*this, true);
	}
	update_state();
}

VA(0x0056b660, 0x2b4)
void t_battlefield::start_damage_spell(t_counted_ptr<t_combat_creature> caster, t_combat_creature& target, int damage, t_spell spell,
                                       t_combat_action_message const& message)
{
	t_handler_1<t_window*>  handler;
	t_end_damage_spell_data data(&target, spell, message);

	target.add_damage(damage, caster, true, spell == k_spell_disintegrate, message);
	handler = add_2nd_argument(bound_handler(*this, &t_battlefield::end_damage_spell), data);
	get_combat_sound(spell)->play(get_sound_volume());
	start_animation(target, spell, handler, message);
	if (spell == k_spell_lightning)
	{
		target.apply_damage(*this, true);
		if (target.get_number() > 0)
			target.set_animation(k_combat_actor_action_flinch, m_end_animation_handler, message);
	}
	m_spell = NULL;
}

VA(0x0056b9a0, 0x8)
void t_battlefield::end_animation(t_combat_creature& creature)
{
	update_state();
}

VA(0x0056b9b0, 0x274)
void t_battlefield::move_to_attack(t_abstract_combat_object* target, t_map_point_2d const& position, bool returns)
{
	t_handler_1<t_combat_creature&> handler;

	begin_action(true);
	m_target = target;
	m_start_position = m_acting_creature->get_cell_position();

	int cost = get_current_path_finder().get_data(position).cost;

	if (cost > 0)
	{
		if (cost > m_acting_creature->get_combat_movement())
		{
			begin_move(position);
			return;
		}
		handler = add_2nd_argument(bound_handler(*this, &t_battlefield::begin_attack), returns);
		begin_move(position, handler);

		t_direction direction = get_direction(*m_acting_creature, position, *m_target);

		m_sequence_loader.add(m_acting_creature->get_cache(k_combat_actor_action_melee, direction));
		return;
	}
	begin_attack(*m_acting_creature, returns);
}

VA(0x0056c3d0, 0x8a)
static bool touches_gate(t_battlefield& battlefield, t_map_point_2d const& position, t_combat_footprint const& footprint)
{
	int            size = footprint.get_size();
	t_map_point_2d offset;
	t_map_point_2d point;
	bool const*    covered = footprint.get();

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*covered++)
				continue;
			point = position + offset;

			t_battlefield_cell&         cell = battlefield.get_cell(point);
			t_stationary_combat_object* obstacle = cell.get_obstacle();

			if (obstacle != NULL && obstacle->get_obstacle_type() == k_obstacle_castle_gate)
				return true;
		}
	}
	return false;
}

static bool crosses_gate(t_battlefield& battlefield, t_combat_path& path, t_combat_footprint const& footprint)
{
	for (int i = 0; i < path.size(); i++)
	{
		if (touches_gate(battlefield, path[i], footprint))
			return true;
	}
	return false;
}

VA(0x0056bc30, 0x799)
bool t_battlefield::begin_move(t_combat_creature& creature, t_combat_path& path, t_map_point_2d destination,
                               t_handler_1<t_combat_creature&> handler, t_combat_action_message const& message)
{
	if (creature.has_ability(k_ability_binding))
		creature.clear_bindings();
	if (!gate_is_open() && touches_gate(*this, destination, creature.get_footprint_size()))
	{
		t_counted_ptr<t_open_gate_animation> animation;

		animation = new t_open_gate_animation(creature, path, destination, handler);
		animation->display_action_message(message);
		open_gate(animation.get());
		return true;
	}
	m_data_cache.clear_paths();
	if (creature.has_ability(k_ability_teleport) || creature.is_flying())
	{
		t_map_point_3d end(destination, 0);

		end <<= k_subcell_shift;
		end.height = compute_terrain_height_under_object(creature, end);

		// Retail bug: `end` counts sixteenths of a cell here, but get_tower takes a cell. So it
		// finds no tower: a creature that flies or teleports onto a tower goes to the ground under
		// it and stands on top only after it has arrived.
		t_stationary_combat_object* tower = get_tower(end, creature.get_footprint());

		if (tower != NULL)
			end = creature.get_position_in_tower(tower);
		if (creature.is_in_tower())
			creature.remove_from_tower();
		if (creature.has_ability(k_ability_teleport))
		{
			t_counted_ptr<t_teleport_ability> animation;

			animation = new t_teleport_ability(creature, end, handler);
			animation->display_action_message(message);
			creature.set_animation(animation);
			return true;
		}

		t_counted_ptr<t_play_combat_flight> animation;

		animation = new t_play_combat_flight(creature, end, handler);
		animation->display_action_message(message);
		creature.set_animation(animation);
		return true;
	}
	m_sequence_loader.add(creature.get_cache(k_combat_actor_action_prewalk, path.back().direction));
	for (unsigned int i = path.size() - 1; i-- != 0;)
		m_sequence_loader.add(creature.get_cache(k_combat_actor_action_walk, path[i].direction));
	m_sequence_loader.add(creature.get_cache(k_combat_actor_action_postwalk, path.front().direction));
	if (!gate_is_open() && crosses_gate(*this, path, creature.get_footprint_size()))
	{
		t_counted_ptr<t_open_gate_animation> animation;

		animation = new t_open_gate_animation(creature, path, destination, handler);
		animation->display_action_message(message);
		open_gate(animation.get());
		return true;
	}

	t_counted_ptr<t_play_combat_walk> animation;

	animation = new t_play_combat_walk(creature, path, handler);
	animation->display_action_message(message);
	creature.set_animation(animation);
	return true;
}

VA(0x0056c460, 0x195)
bool t_battlefield::begin_move(t_map_point_2d const& position, t_handler_1<t_combat_creature&> handler)
{
	t_combat_path path;

	if (!get_current_path_finder().get_path(position, path))
		return false;
	m_distance = path.front().cost;
	begin_move(*m_acting_creature, path, position, handler, t_combat_action_message());
	return true;
}

// The first point of the path that the creature reaches with the movement. The
// path begins at its end.
static int get_next_waypoint_index(t_combat_path const& path, int movement)
{
	for (int i = 0; i < path.size(); i++)
	{
		t_combat_path_point const& point = path[i];

		if (point.cost <= movement && !point.is_obstacle)
			return i;
	}
	assert(false);
	return 0;
}

VA(0x0056c600, 0xed)
t_map_point_2d t_battlefield::get_waypoint(t_map_point_2d const& position) const
{
	t_combat_path path;
	int           movement = m_acting_creature->get_combat_movement();

	get_current_path_finder().get_path(position, path);

	int index = get_next_waypoint_index(path, movement);

	return path[index];
}

VA(0x0056c6f0, 0x110)
bool t_battlefield::begin_move(t_map_point_2d const& position)
{
	t_handler_1<t_combat_creature&> handler;
	t_map_point_2d                  waypoint = get_waypoint(position);

	handler = bound_handler(*this, &t_battlefield::end_walk);
	if (!begin_move(waypoint, handler))
		return false;
	begin_action(false);
	return true;
}

VA(0x0056c800, 0x1ce)
t_combat_creature* t_battlefield::creature_hit_test(t_screen_point const& point) const
{
	t_map_point_2d cell;

	if (cell_hit_test(point, cell))
	{
		t_combat_creature* creature = NULL;

		creature = m_cell_map.get(cell).get_creature();
		if (creature != NULL)
			return creature;
	}

	t_combat_creature_list::const_reverse_iterator stop = m_creatures.rend();
	t_combat_creature_list::const_reverse_iterator position = m_creatures.rbegin();
	unsigned long                                  time = get_time();

	for (; position != stop; ++position)
	{
		if ((*position)->get_number() == 0)
			continue;
		if (object_hit_test(**position, time, point))
			return *position;
	}
	return NULL;
}

VA(0x0056c9d0, 0x1d4)
void t_battlefield::right_click(t_screen_point const& point)
{
	if (m_state != k_combat_state_player_turn && m_state != k_combat_state_remote_turn
	    && (!m_combat_window->is_networked_combat() || m_state != k_combat_state_turn_start || !m_waits_for_remote_action))
		return;
	if (m_is_dialog_delay)
		return;

	t_combat_creature* creature = creature_hit_test(point);

	if (creature == NULL)
		return;
	if (get_show_combat_movement_shading())
		show_movement_shading(creature);

	t_screen_point position;

	position = m_combat_window->to_client(m_viewer->to_screen(point));
	m_creature_dialog = new t_dialog_combat_creature(creature, this, position, m_combat_window, m_combat_window->get_client_rect());
}

VA(0x0056cbb0, 0x82)
void t_battlefield::creature_dialog_closed()
{
	if (get_show_combat_movement_shading())
		m_movement_shading_callback.start(3000, bound_handler(*this, &t_battlefield::update_movement_shading));
	m_creature_dialog = NULL;
	if (m_state == k_combat_state_remote_turn)
		m_combat_window->process_action_messages();
	else if (m_state == k_combat_state_turn_start)
		choose_action();
}

VA(0x0056cc40, 0xb1)
void t_battlefield::close_creature_dialog()
{
	if (m_creature_dialog != NULL)
	{
		m_is_dialog_delay = true;
		m_dialog_delay_callback.start(1000, bound_handler(*this, &t_battlefield::end_dialog_delay));
		m_creature_dialog->close();
		update_movement_shading();
	}
}

VA(0x0056cd00, 0x1e)
void t_battlefield::end_dialog_delay()
{
	m_is_dialog_delay = false;
	m_combat_window->process_action_messages();
	set_buttons();
}

VA(0x0056cd20, 0x80)
void t_battlefield::preload(t_combat_actor& actor, t_combat_actor_action_id action, t_direction direction)
{
	m_sequence_loader.add(actor.get_cache(action, direction));
}

VA(0x0056cda0, 0x30e)
std::list<t_attackable_object*> t_battlefield::get_multi_attack_targets(t_combat_creature const& attacker,
                                                                        t_attackable_object const& target, t_attack_angle const& angle,
                                                                        int range, bool hits_friends, bool ignores_fire_resistance) const
{
	int                             size = attacker.get_footprint_size() + range * 2;
	t_map_point_2d                  position = angle.position;
	t_map_point_2d                  offset;
	t_map_point_2d                  cell;
	t_attackable_object*            other;
	int                             arc = attacker.get_arc_attack();
	std::list<t_attackable_object*> result;

	result.push_back(const_cast<t_attackable_object*>(&target));

	t_direction               direction = get_direction(angle.angle);
	t_threat_footprint const& footprint = get_threat_footprint(size, direction, arc);

	position -= t_map_point_2d(range, range);
	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!footprint[offset.row][offset.column])
				continue;
			cell = position + offset;
			if (!is_valid(cell))
				continue;

			t_abstract_combat_object* object = get_cell(cell).get_attackable_object();

			if (object == NULL)
				continue;

			other = object->get_attackable_object();

			if (!other->is_alive())
				continue;
			if (other == static_cast<t_attackable_object const*>(&attacker))
				continue;
			if (!hits_friends)
				if (attacker.is_friendly(*other))
					continue;
			if (!ignores_fire_resistance)
				if (other->has_ability(k_ability_fire_resistance))
					continue;
			if (other->is_active(k_spell_sanctuary))
				continue;
			if (std::find(result.begin(), result.end(), other) != result.end())
				continue;
			result.push_back(other);
		}
	}
	return result;

}

VA(0x0056d0b0, 0x45)
std::list<t_attackable_object*> t_battlefield::get_multi_attack_targets(t_combat_creature const& attacker,
                                                                        t_attackable_object const& target, t_attack_angle const& angle,
                                                                        bool hits_friends, bool ignores_fire_resistance) const
{
	return get_multi_attack_targets(attacker, target, angle, attacker.get_attack_range() + 2, hits_friends, ignores_fire_resistance);
}

VA(0x0056d100, 0x3fb)
t_handler_1<t_combat_creature&> t_battlefield::multi_attack(t_combat_creature& creature, t_attackable_object& target, bool can_flinch,
                                                            t_combat_action_message const& message, bool is_breath)
{
	std::list<t_attackable_object*>           targets;
	std::list<t_attackable_object*>::iterator position;
	t_attack_angle                            angle;
	t_combat_flinch*                          flinch = new t_combat_flinch(creature, target, message, !can_flinch);

	angle.position = creature.get_cell_position();
	angle.angle = get_angle(creature.get_footprint_center(), target.get_object()->get_footprint_center());
	if (is_breath)
		targets = get_multi_attack_targets(creature, target, angle, creature.get_attack_range() + k_breath_range, true, false);
	else
		targets = get_multi_attack_targets(creature, target, angle, false, true);
	for (position = targets.begin(); position != targets.end(); ++position)
	{
		t_attackable_object* object = *position;

		if (object != &target)
			object->check_blocking();
		add_attack(&creature, object, false, message);
		if (object != &target)
			flinch->add(*object, false);
	}
	return flinch;
}

VA(0x0056d620, 0x49b)
t_combat_creature_list t_battlefield::get_breath_targets(t_combat_creature const& attacker, t_attackable_object const& target,
                                                         t_map_point_2d const& position, t_map_point_2d const& target_position,
                                                         bool skips_fire_resistant) const
{
	t_combat_creature_list          result;
	t_map_point_2d                  start;
	t_map_point_2d                  point;
	t_map_point_2d                  distance;
	t_map_point_2d                  sign;
	t_map_point_2d                  remainder(0, 0);
	t_map_point_2d                  offset;
	t_map_point_2d                  cell;
	t_map_point_2d                  target_center; // Dead in retail (never used)
	std::list<t_attackable_object*> checked;
	int                             limit;
	int                             length;

	point = attacker.get_footprint_center(position);
	start = point;
	distance = target.get_object()->get_footprint_center(target_position) - point;
	limit = attacker.get_attack_range() * 2 + attacker.get_footprint_size() + k_breath_range * 2;
	limit *= 8;
	sign = sign_of(distance);
	distance = abs(distance);
	length = distance.column;
	if (length < distance.row)
		length = distance.row;
	distance <<= k_subcell_shift;
	checked.push_back(const_cast<t_combat_creature*>(&attacker));
	checked.push_back(const_cast<t_attackable_object*>(&target));
	assert(length != 0);
	if (length == 0)
		return result;
	while (true)
	{
		remainder += distance;
		point.column += sign.column * remainder.column / length;
		point.row += sign.row * remainder.row / length;
		remainder.column %= length;
		remainder.row %= length;

		offset = point - start;

		int travelled = int(sqrt(double(offset.row * offset.row + offset.column * offset.column)));

		if (travelled > limit)
			break;
		cell = point >> k_subcell_shift;
		if (!is_valid(cell))
			break;

		t_combat_creature* creature = get_creature(cell);

		if (creature == NULL)
			continue;
		if (std::find(checked.begin(), checked.end(), creature) != checked.end())
			continue;
		checked.push_back(creature);
		if (skips_fire_resistant)
			if (creature->has_ability(k_ability_fire_resistance))
				continue;
		if (creature->is_active(k_spell_sanctuary))
			continue;
		result.push_back(creature);
	}
	return result;
}

DATA_AT(0x00aa0fb0)
static t_external_string const k_combat_action_fire_resistance("combat_action.fire_resistance");

VA(0x0056dbf0, 0x318)
t_combat_flinch* t_battlefield::check_breath(t_combat_creature& creature, t_attackable_object& target, t_combat_flinch* flinch,
                                             t_combat_action_message const& message)
{
	t_combat_creature_list           targets;
	t_combat_creature_list::iterator position;

	targets = get_breath_targets(creature, target, creature.get_cell_position(), target.get_object()->get_cell_position(), false);
	for (position = targets.begin(); position != targets.end(); ++position)
	{
		t_combat_creature* other = *position;

		if (other->has_ability(k_ability_fire_resistance))
		{
			t_combat_action_message resistance(*other, k_combat_action_fire_resistance, k_combat_action_message_priority_normal);

			start_animation(*other, k_spell_fire_resistance, resistance);
		}
		else
		{
			other->check_blocking();
			add_attack(&creature, other, false, message);
			if (flinch == NULL)
				flinch = new t_combat_flinch(creature, *other, message, false);
			else
				flinch->add(*other, false);
		}
	}
	return flinch;
}

VA(0x0056df10, 0x1f6)
void t_battlefield::show_breath_targets(t_combat_creature& creature, t_attackable_object& target, t_screen_point const& point)
{
	t_combat_creature_list targets;
	t_attack_angle         angle;

	if (!get_attack_angle(point, &target, angle))
	{
		select_target(NULL);
		return;
	}
	targets = get_breath_targets(creature, target, angle.position, target.get_object()->get_cell_position(), true);

	t_combat_creature* target_creature = dynamic_cast<t_combat_creature*>(&target);

	if (target_creature != NULL)
		targets.push_back(target_creature);
	select_targets(targets);
}

VA(0x0056e110, 0x347)
void t_battlefield::show_multi_attack_targets(t_combat_creature& creature, t_attackable_object& target, t_screen_point const& point,
                                              bool is_breath)
{
	std::list<t_attackable_object*>           objects;
	std::list<t_attackable_object*>::iterator position;
	t_combat_creature_list                    targets;
	t_attack_angle                            angle;

	if (!get_attack_angle(point, &target, angle))
	{
		select_target(NULL);
		return;
	}
	if (is_breath)
		objects = get_multi_attack_targets(creature, target, angle, creature.get_attack_range() + k_breath_range, true, false);
	else
		objects = get_multi_attack_targets(creature, target, angle, false, true);
	for (position = objects.begin(); position != objects.end(); ++position)
	{
		t_combat_creature* target_creature = dynamic_cast<t_combat_creature*>(*position);

		if (target_creature != NULL)
			targets.push_back(target_creature);
	}
	select_targets(targets);
}

DATA_AT(0x00aa0f98)
static t_external_string const k_combat_action_melee_attack("combat_action.melee_attack");
DATA_AT(0x00aa0f80)
static t_external_string const k_combat_action_melee_retaliation("combat_action.melee_retaliation");

// Evidence: the debug build has an assert between the message and the direction: the 24 bytes
// in front of the call are those of a bool, a line, a file and a text. What it tests is not
// known: the condition is ours.
VA(0x0056e680, 0x498)
void t_battlefield::begin_melee_attack(t_combat_creature& creature, t_attackable_object& target, bool can_flinch, bool is_retaliation)
{
	t_counted_ptr<t_play_combat_animation> animation;
	t_handler_1<t_combat_creature&>        handler;
	t_combat_action_message                message(creature,
	                                               is_retaliation ? k_combat_action_melee_retaliation : k_combat_action_melee_attack,
	                                               k_combat_action_message_priority_low);

	assert(creature.is_alive());

	t_direction              direction = get_direction(creature, *target.get_object());
	t_combat_actor_action_id action;

	if (crosses_wall(creature, target) != k_wall_bonus_none
	    || target.is_in_tower())
		action = k_combat_actor_action_melee_up;
	else
		action = k_combat_actor_action_melee;
	m_sequence_loader.add(creature.get_cache(action, direction));
	m_data_cache.clear_paths();
	animation = new t_play_combat_animation(creature, direction, action, true);
	animation->display_action_message(message);
	creature.set_animation(animation);
	animation->set_end_handler(m_end_animation_handler);
	if (creature.has_ability(k_ability_arc_breath_attack))
		handler = multi_attack(creature, target, can_flinch, message, true);
	else if (creature.has_ability(k_ability_hydra_strike) || creature.has_ability(k_ability_3_headed_attack))
		handler = multi_attack(creature, target, can_flinch, message, false);
	else
	{
		t_combat_flinch* flinch = new t_combat_flinch(creature, target, message, !can_flinch);

		add_attack(&creature, &target, false, message);
		if (creature.has_ability(k_ability_breath_attack))
			flinch = check_breath(creature, target, flinch, message);
		handler = flinch;
	}
	animation->set_key_frame_handler(handler);
	target.preload_flinch(creature);
}

VA(0x0056eb20, 0x5c)
void t_battlefield::end_strike_and_return(t_combat_creature& creature, t_direction direction)
{
	set_current_direction(creature, direction);
	creature.set_wait_animation();
	update_state();
}

VA(0x0056eb80, 0x33)
void t_battlefield::set_combat_window(t_combat_window* window)
{
	m_combat_window = window;
}

VA(0x0056ebc0, 0x380)
void t_battlefield::end_melee_attack(int attacks, bool returns)
{
	t_combat_creature*   creature = m_acting_creature;
	t_attackable_object* target = m_target->get_attackable_object();

	if (target->has_ability(k_ability_panic) && m_target_has_struck)
	{
		t_combat_creature* target_creature = dynamic_cast<t_combat_creature*>(target);

		if (target_creature != NULL && creature->begin_panic(*target_creature))
		{
			creature->clear_spell(k_spell_berserk, t_combat_action_message());
			return;
		}
	}
	if (attacks > 0 && creature->is_awake() && target->is_alive())
	{
		t_handler_1<t_combat_creature&> handler; // Dead in retail (never used)

		add_action(m_resolve_attacks_handler, false);
		add_action(add_argument(add_2nd_argument(bound_handler(*this, &t_battlefield::end_melee_attack), returns), attacks - 1), false);
		target->check_blocking();
		begin_melee_attack(*creature, *target, true, false);
		return;
	}
	creature->clear_spell(k_spell_berserk, t_combat_action_message());
	if (creature->has_ability(k_ability_panic))
		target->begin_panic(*creature);
	if (creature->is_awake() && returns && !creature->is_active(k_spell_binding)
	    && m_start_position != creature->get_cell_position())
	{
		t_handler_1<t_combat_creature&> handler;
		t_direction                     direction = get_direction(*creature, m_start_position, *m_target);

		handler = add_2nd_argument(bound_handler(*this, &t_battlefield::end_strike_and_return), direction);
		m_data_cache.new_action();
		begin_move(m_start_position, handler);
	}
}

VA(0x0056ef40, 0x34e)
void t_battlefield::begin_attack(t_combat_creature& creature, bool returns)
{
	assert(m_target->get_attackable_object() != NULL);
	assert(&creature == m_acting_creature);

	t_attackable_object*            target = m_target->get_attackable_object();
	t_handler_1<t_combat_creature&> handler; // Dead in retail (never used)
	int                             attacks = creature.get_attacks(false);

	m_target_has_struck = false;
	add_action(m_resolve_attacks_handler, false);
	target->check_blocking();
	if (!target->can_retaliate(creature, false, 1))
	{
		add_action(add_argument(add_2nd_argument(bound_handler(*this, &t_battlefield::end_melee_attack), returns), attacks - 1), false);
		begin_melee_attack(creature, *target, true, false);
		return;
	}
	creature.check_blocking();

	bool strikes_first = creature.has_ability(k_ability_first_strike) && !target->has_ability(k_ability_first_strike_immunity);
	bool target_strikes_first = target->has_ability(k_ability_first_strike) && !creature.has_ability(k_ability_first_strike_immunity);

	if (!target->is_awake() || creature.is_blocking_attack() || target->is_blocking_attack())
	{
		strikes_first = true;
		target_strikes_first = false;
	}
	// The first strike of the target counts only if the attacker has walked.
	if (!strikes_first && m_distance < k_first_strike_distance)
		target_strikes_first = false;

	t_combat_creature& target_creature = dynamic_cast<t_combat_creature&>(*m_target);

	if (strikes_first == target_strikes_first)
	{
		target_creature.set_retaliated(!target_creature.has_ability(k_ability_unlimited_retaliation));
		add_action(add_argument(add_2nd_argument(bound_handler(*this, &t_battlefield::end_melee_attack), returns), attacks - 1), false);
		m_target_has_struck = true;
		begin_melee_attack(creature, target_creature, false, false);
		begin_melee_attack(target_creature, creature, false, true);
		return;
	}
	if (strikes_first)
	{
		add_action(add_argument(bound_handler(*this, &t_battlefield::begin_melee_retaliation), returns), false);
		begin_melee_attack(creature, target_creature, true, false);
		return;
	}
	m_target_has_struck = true;
	target_creature.set_retaliated(!target_creature.has_ability(k_ability_unlimited_retaliation));
	add_action(add_argument(add_2nd_argument(bound_handler(*this, &t_battlefield::end_melee_attack), returns), attacks), false);
	begin_melee_attack(target_creature, creature, true, true);
}

// What follows when only the attacker strikes first.
//
// Retail bug: the attack ends here if the target cannot strike back, because the first strike has
// killed or stunned it or because it was stunned or frozen before. So a crusader, a wolf or a
// berserker strikes a stunned or frozen enemy once and not twice, and the spell Berserk, which
// lasts until its target attacks, stays on the attacker. begin_ranged_retaliation goes on.
VA(0x0056f290, 0xfb)
void t_battlefield::begin_melee_retaliation(bool returns)
{
	t_combat_creature* creature = m_acting_creature;
	t_combat_creature& target = dynamic_cast<t_combat_creature&>(*m_target);
	int                attacks = creature->get_attacks(false) - 1;

	if (!target.is_awake())
		return;
	m_target_has_struck = true;
	target.set_retaliated(!target.has_ability(k_ability_unlimited_retaliation));
	add_action(m_resolve_attacks_handler, false);
	add_action(add_argument(add_2nd_argument(bound_handler(*this, &t_battlefield::end_melee_attack), returns), attacks), false);
	begin_melee_attack(target, *creature, true, true);
}

VA(0x0056f390, 0x17)
void t_battlefield::end_walk(t_combat_creature& creature)
{
	creature.set_wait_animation();
	update_state();
}

VA(0x0056f3b0, 0x68)
t_combat_creature* t_battlefield::select_next_creature(bool defender)
{
	t_combat_creature*               result = NULL;
	t_combat_creature_list::iterator position;

	for (position = m_creatures.begin(); position != m_creatures.end(); position++)
	{
		t_combat_creature* creature = *position;

		if (creature->get_number() == 0)
			continue;
		if (creature->has_moved())
			continue;
		if (result == NULL || creature->moves_before(*result, defender))
			result = creature;
	}
	return result;
}

// Starts the animation of every creature whose good morale lets it act earlier in this round.
bool t_battlefield::show_good_morale()
{
	bool                             shown = false;
	t_combat_creature_list::iterator position;

	for (position = m_creatures.begin(); position != m_creatures.end(); ++position)
	{
		t_combat_creature* other = *position;

		if (other->get_number() == 0 || other->is_incapacitated() || other->has_moved())
			continue;
		if (other->got_good_morale() && other->show_morale_animation())
			shown = true;
	}
	return shown;
}

bool t_battlefield::show_bad_morale()
{
	bool                             shown = false;
	t_combat_creature_list::iterator position;

	for (position = m_creatures.begin(); position != m_creatures.end(); ++position)
	{
		t_combat_creature* other = *position;

		if (other->get_number() == 0 || other->is_incapacitated() || other->has_moved())
			continue;
		if (other->show_morale_animation())
			shown = true;
	}
	return shown;
}

// Lets the game go on for some time, in milliseconds.
static void pause(unsigned long time)
{
	unsigned long start = get_time();

	while (elapsed_time(start) < time)
		process_message();
}

VA(0x0056f420, 0x1da)
void t_battlefield::select_next_creature()
{
	t_combat_creature*               creature = NULL;
	t_combat_creature_list::iterator position;
	// Evidence: the debug build sets two bools here and four in the loop, so two of them are
	// declared out here. Which two is our reading.
	bool                             attacker_lives = false;
	bool                             defender_lives = false;

	assert(m_pending_actions.empty());
	assert(m_attacks.empty());
	if (m_acting_creature == NULL)
		initialize_morale();
	else
		update_morale();
	do
	{
		attacker_lives = false;
		defender_lives = false;

		bool attacker_has_summoned = false;
		bool defender_has_summoned = false;

		for (position = m_creatures.begin(); position != m_creatures.end(); position++)
		{
			if ((*position)->get_number() <= 0)
				continue;
			if ((*position)->is_summoned())
			{
				if ((*position)->belongs_to_defender())
					defender_has_summoned = true;
				else
					attacker_has_summoned = true;
			}
			else
			{
				if ((*position)->belongs_to_defender())
					defender_lives = true;
				else
					attacker_lives = true;
			}
		}
		if (!((attacker_lives && (defender_lives || defender_has_summoned))
		      || (defender_lives && (attacker_lives || attacker_has_summoned))))
		{
			// Who has used Town Gate counts as beaten, even if the creatures it summoned win.
			if (m_used_town_gate[k_combat_side_attacker])
				m_combat_window->set_result(k_combat_result_attacker_used_town_gate);
			else if (m_used_town_gate[k_combat_side_defender])
				m_combat_window->set_result(k_combat_result_defender_used_town_gate);
			else if (!attacker_lives && !defender_lives)
				m_combat_window->set_result(k_combat_result_both_lost);
			else if (!attacker_lives)
				m_combat_window->set_result(k_combat_result_attacker_defeated);
			else
				m_combat_window->set_result(k_combat_result_defender_defeated);
			m_state = k_combat_state_ended;
			m_combat_window->display_creature_ready(NULL);
			set_buttons();

			pause(3000);
			end_combat();
			return;
		}
		creature = select_next_creature(m_last_side_is_defender);
		if (creature == NULL)
		{
			m_turn++;
			for (position = m_creatures.begin(); position != m_creatures.end(); position++)
				(*position)->process_new_turn();
			creature = select_next_creature(m_last_side_is_defender);
		}
	} while (!set_acting(creature));
}

// Which of the target's attack angles lies nearest to the mouse.
//
// Retail bug: the height is halved here as in get_map_angle, where it has to be doubled, so the
// angle of the mouse round the target is not its angle on the map. On the screen the mouse counts
// as if it had a quarter of its height over the middle of the target: at 45 degrees above the right
// it chooses a place at 14 degrees. Only straight above, below, left and right are right.
VA(0x0056f600, 0x1e3)
bool t_battlefield::get_attack_angle(t_screen_point point, t_attackable_object* target, t_attack_angle& angle) const
{
	t_attack_angle_list const& angles = target->get_attack_angles(*this);

	if (angles.empty())
		return false;

	t_abstract_combat_object const* object = target->get_object();
	t_map_point_3d                  position = object->get_footprint_center();
	t_screen_point                  screen_position = object->get_screen_position(); // Dead in retail (never used)
	t_screen_point                  center = subcell_to_screen_point(position);
	int                             y = (center.y - point.y) / 2;
	int                             x = center.x - point.x;
	int                             mouse_angle = int(atan2(double(y), double(x)) * 180.0 / k_pi);

	mouse_angle += 45;

	t_attack_angle candidate;
	int            best = 500;

	for (int i = 0; i < angles.size(); i++)
	{
		candidate = angles[i];

		int difference = get_difference(mouse_angle, candidate.angle);

		if (difference < best)
		{
			best = difference;
			angle = candidate;
		}
	}
	return true;
}

DATA_AT(0x00aa0f68)
static t_external_string const k_text_attack("attack.combat");

VA(0x0056fc20, 0x33e)
static std::string damage_range_text(int low, int high)
{
	std::string result;

	if (low != high)
		result = replace_keywords(k_text_damage_range_2, "%damage_low", format_string("%i", low), "%damage_high", format_string("%i", high));
	else
		result = replace_keywords(k_text_damage_range_1, "%damage", format_string("%i", low));
	return result;
}

VA(0x0056f900, 0x31c)
t_mouse_window* t_battlefield::get_melee_cursor(t_screen_point point, t_attackable_object* target, std::string& text)
{
	t_attack_angle angle;

	if (!get_attack_angle(point, target, angle))
		return m_normal_cursor.window;

	assert(angle.angle >= 0);

	int index = (angle.angle * 4 + 45) / 90;

	index &= k_melee_cursor_count - 1;

	t_map_point_2d offset = target->get_object()->get_cell_position() - angle.position; // Dead in retail (never read)
	t_wall_bonus   wall_bonus = crosses_wall(*m_acting_creature, *target);
	int            distance;

	if (angle.path_cost > m_acting_creature->get_combat_movement())
		distance = 0;
	else
		distance = angle.path_cost;

	int low = m_acting_creature->get_total_damage_low(*target, false, distance, wall_bonus);
	int high = m_acting_creature->get_total_damage_high(*target, false, distance, wall_bonus);

	text = replace_keywords(k_text_attack, "%creature_name", target->get_object_name(), "%damage", damage_range_text(low, high));

	assert(m_melee_cursors[index].window != NULL);
	set_cursor_frame(angle.position, m_melee_cursors[index]);
	return m_melee_cursors[index].window;
}

// Follows the line of a shot from the shooter to the position and finds whom it hits: the first
// creature that is not under Sanctuary and not of the shooter's side, unless one of the two is
// berserk or it is `wanted`; a creature in a tower farther on replaces it. `result` tells how
// free the line is. Any obstacle obscures it. A castle wall or a closed gate, for a shooter
// outside a tower, blocks a shot towards lower rows if the target is more than four steps
// behind the wall, and one towards higher rows if the wall is more than four steps away.
//
//     towards lower rows     S . . . # # . . T .     the farthest place that is not blocked
//                                    0 1 2 3 4
//     towards higher rows    S . . # # . . . T .     the farthest wall that does not block
//                            0 1 2 3 4
//
//     S the shooter, # the wall, T the target
//
// own_step is the last step that still touches the shooter. In a footprint of 1 or 2 cells the
// first step can lie outside already, and it would stay 0, so that no wall blocked a shot towards
// higher rows. But no creature and no hero has a footprint of less than 3.
VA(0x0056ff60, 0x3e2)
t_combat_creature* t_battlefield::get_ranged_target(t_combat_creature const& creature, t_map_point_2d const& position,
                                                    t_ranged_result& result, bool only_at_position,
                                                    t_combat_creature const* wanted) const
{
	t_map_point_2d start = creature.get_footprint_center();
	t_map_point_2d cell;
	t_map_point_2d distance = position - start;

	t_combat_creature* previous = NULL;
	int                own_step = 0;
	int                previous_step = 0;
	int                first_wall_step = 0;
	bool               has_wall = false;
	int                last_wall_step = 0;
	t_combat_creature* target = NULL;
	t_combat_creature* found = NULL;

	int length = abs(distance.row);
	if (length < abs(distance.column))
		length = abs(distance.column);
	length >>= k_subcell_shift;
	result = k_ranged_result_clear;
	for (int i = length; i-- != 0;)
	{
		cell = position - distance * i / length;
		cell = cell >> k_subcell_shift;
		if (!is_valid(cell))
			continue;

		t_battlefield_cell const& battlefield_cell = m_cell_map.get(cell);

		if (battlefield_cell.is_obscured())
		{
			t_stationary_combat_object* obstacle = battlefield_cell.get_obstacle();

			if (obstacle != NULL
			    && (obstacle->get_obstacle_type() == k_obstacle_castle_wall
			        || (obstacle->get_obstacle_type() == k_obstacle_castle_gate && !gate_is_open())))
			{
				if (!has_wall)
					first_wall_step = i;
				has_wall = true;
				last_wall_step = i;
			}
			else if (result == k_ranged_result_clear)
				result = k_ranged_result_obscured;
		}

		target = battlefield_cell.get_creature();
		if (target == &creature)
		{
			own_step = i;
			continue;
		}
		if (only_at_position && target != NULL && target->get_footprint_center() != position)
			target = NULL;
		if (target == NULL || target != previous)
		{
			previous = target;
			previous_step = i;
		}
		if (target != NULL)
		{
			if (target->get_controller() == creature.get_controller() && !creature.is_active(k_spell_berserk)
			    && !target->is_active(k_spell_berserk) && target != wanted)
				continue;
			if (target->is_active(k_spell_sanctuary))
				continue;
		}
		if (has_wall && !creature.is_in_tower())
		{
			if (distance.row < 0)
			{
				if (first_wall_step - previous_step > 4)
					result = k_ranged_result_blocked;
				else if (result == k_ranged_result_clear)
					result = k_ranged_result_obscured;
			}
			else if (own_step - last_wall_step > 4)
			{
				result = k_ranged_result_blocked;
				continue;
			}
		}
		if (target != NULL && (found == NULL || target->is_in_tower()))
		{
			found = target;
			if (target->is_in_tower())
				result = k_ranged_result_obscured;
		}
	}
	if (has_wall && found == NULL && distance.row < 0)
		result = k_ranged_result_blocked;
	return found;
}

VA(0x00570350, 0x1f5)
t_wall_bonus t_battlefield::crosses_wall(t_map_point_2d const& start, t_map_point_2d const& end) const
{
	t_map_point_2d position = start >> k_subcell_shift;
	t_map_point_2d distance = end - start;
	t_map_point_2d sign;
	t_map_point_2d remainder;
	int            length;
	int            steps;

	if (distance.row < 0)
		sign.row = -1;
	else
		sign.row = 1;
	if (distance.column < 0)
		sign.column = -1;
	else
		sign.column = 1;
	distance.row = abs(distance.row);
	distance.column = abs(distance.column);
	length = distance.row;
	if (length < distance.column)
		length = distance.column;
	steps = length >> k_subcell_shift;
	remainder = start - (position << k_subcell_shift);
	remainder = remainder * length >> k_subcell_shift;
	while (steps-- != 0)
	{
		remainder += distance;
		if (remainder.row >= length)
		{
			position.row += sign.row;
			remainder.row -= length;
		}
		if (remainder.column >= length)
		{
			position.column += sign.column;
			remainder.column -= length;
		}
		if (!is_valid(position))
			continue;

		t_battlefield_cell const&   cell = m_cell_map.get(position);
		t_stationary_combat_object* obstacle = cell.get_obstacle();

		if (obstacle == NULL)
			continue;
		if (obstacle->get_obstacle_type() == k_obstacle_castle_wall)
			break;
		if (obstacle->get_obstacle_type() == k_obstacle_castle_gate && !gate_is_open())
			break;
	}
	if (steps < 0)
		return k_wall_bonus_none;
	if (sign.row < 0)
		return k_wall_bonus_defender;
	return k_wall_bonus_attacker;
}
// Every call is expanded, so the program has no copy of its own.
t_wall_bonus t_battlefield::crosses_wall(t_combat_creature const& attacker, t_attackable_object const& target) const
{
	return crosses_wall(attacker.get_footprint_center(), target.get_object()->get_footprint_center());
}

// Dead in retail (never called).
bool t_battlefield::can_see_subcell(t_combat_creature const& creature, t_map_point_2d const& position) const
{
	t_ranged_result result;

	return can_see_subcell(creature, position, result);
}

VA(0x00570550, 0xc0)
bool t_battlefield::can_see_subcell(t_combat_creature const& creature, t_map_point_2d const& position, t_ranged_result& result) const
{
	assert(is_valid(position >> k_subcell_shift));

	t_combat_creature* target = get_ranged_target(creature, position, result, false, NULL);

	if (result == k_ranged_result_blocked)
		return false;
	else if (target == NULL)
		return true;

	t_map_point_2d start = creature.get_footprint_center();
	t_map_point_2d end = target->get_footprint_center();
	t_map_point_2d distance = end - start;
	t_map_point_2d offset = position - end;
	int            product = distance.column * offset.column + distance.row * offset.row;

	return product <= 0;
}

VA(0x00570610, 0xe2)
bool t_battlefield::can_see_cell(t_combat_creature const& creature, t_map_point_2d const& position) const
{
	t_ranged_result result;

	return can_see_subcell(creature, (position << k_subcell_shift) + k_half_battlefield_cell, result);
}

VA(0x00570700, 0xe2)
bool t_battlefield::can_see_cell(t_combat_creature const& creature, t_map_point_2d const& position, t_ranged_result& result) const
{
	return can_see_subcell(creature, (position << k_subcell_shift) + k_half_battlefield_cell, result);
}

VA(0x005707f0, 0x85)
bool t_battlefield::can_see(t_combat_creature const& creature, t_combat_creature const& target) const
{
	if (&creature == &target)
		return true;

	t_ranged_result    result;
	t_combat_creature* found = get_ranged_target(creature, target.get_footprint_center(), result, false, &target);

	return result != k_ranged_result_blocked && found == &target;
}

VA(0x00570880, 0x5e)
t_combat_creature* t_battlefield::get_ranged_target(t_combat_creature const& creature, t_combat_creature const& target) const
{
	t_ranged_result    result;
	t_combat_creature* found = get_ranged_target(creature, target.get_footprint_center(), result, false, NULL);

	if (found == NULL)
		found = const_cast<t_combat_creature*>(&target);
	return found;
}

VA(0x005708e0, 0x7b)
bool t_battlefield::can_shoot(t_combat_creature const& creature) const
{
	if (!creature.has_ability(k_ability_ranged))
		return false;
	if (creature.is_active(k_spell_forgetfulness))
		return false;
	if (creature.get_shots() <= 0)
		return false;
	if (enemy_adjacent(creature))
		return false;
	return true;
}

// What the damage of a shot is divided by, or 0 if it cannot hit the target. It depends on the free
// cells between the two:
//
//     cells           0         20         40
//                     +----------+----------+--------->
//     long range           1          1          1
//     ordinary             1          1          2
//     short range          1          2          4
//
// All are doubled if the view is obscured, but not for a siege machine.
VA(0x00570960, 0x157)
int t_battlefield::get_range_factor(t_combat_creature const& creature, t_combat_creature const& target) const
{
	if (!can_shoot(creature))
		return 0;
	if (target.is_active(k_spell_sanctuary))
		return 0;

	t_map_point_2d     target_position = target.get_footprint_center(); // Dead in retail (never used)
	t_ranged_result    result;
	t_combat_creature* found = get_ranged_target(creature, target.get_footprint_center(), result, false, NULL);

	if (result == k_ranged_result_blocked || found != &target)
		return 0;

	int factor = creature.get_range_effect(creature.get_edge_distance(target), result == k_ranged_result_obscured);

	return factor;
}

DATA_AT(0x00aa0f50)
static t_external_string const k_text_throw_boulder("throw_boulder.combat");

VA(0x00570bd0, 0x31c)
t_mouse_window* t_battlefield::get_ranged_cursor(t_combat_creature const* target, int range_factor, std::string& text)
{
	if (target == NULL)
		text = k_text_throw_boulder;
	else
	{
		int low = m_acting_creature->get_total_damage_low(*target, true, 0, k_wall_bonus_none);
		int high = m_acting_creature->get_total_damage_high(*target, true, 0, k_wall_bonus_none);
		int factor = get_range_factor(*m_acting_creature, *target);

		if (factor > 1)
		{
			low /= factor;
			high /= factor;
		}
		if (low < 1)
			low = 1;
		if (high < 1)
			high = 1;
		text = replace_keywords(k_text_attack, "%creature_name", target->get_name(false), "%damage", damage_range_text(low, high));
	}
	m_shoot_cursor.bitmap_window->set_frame(format_string("%i", range_factor));
	return m_shoot_cursor.window;
}

VA(0x00570ef0, 0x33)
t_combat_creature* t_battlefield::get_creature(t_map_point_2d const& position) const
{
	return m_cell_map.get(position).get_creature();
}

VA(0x00570f30, 0x32)
t_combat_creature* t_battlefield::get_creature(int id) const
{
	t_combat_creature_list::const_iterator place;

	for (place = m_creatures.begin(); place != m_creatures.end(); ++place)
	{
		if ((*place)->get_battlefield_id() == id)
			break;
	}
	if (place != m_creatures.end())
		return *place;
	return NULL;
}

VA(0x00570f70, 0x77)
t_counted_ptr<t_stationary_combat_object> t_battlefield::get_stationary_object(int id) const
{
	t_combat_object_list::const_iterator place;

	for (place = m_objects.begin(); place != m_objects.end(); ++place)
	{
		t_stationary_combat_object* object = dynamic_cast<t_stationary_combat_object*>(place->get());

		if (object != NULL && object->get_id() == id)
			return object;
	}
	return NULL;
}

VA(0x00570ff0, 0x206)
bool t_battlefield::get_area_range_target(t_combat_creature* creature, t_map_point_2d& target, int size) const
{
	t_combat_creature const* attacker = get_acting_creature();

	if (!can_see_cell(*attacker, target))
	{
		if (creature == NULL)
			return false;

		t_map_point_2d center = attacker->get_footprint_center();
		t_map_point_2d start = center >> k_subcell_shift;

		target = creature->get_footprint_center();
		target >>= k_subcell_shift;
		target = creature->get_impact_point(start, target);
		if (!can_see_cell(*attacker, target))
			return false;
	}
	return true;
}

VA(0x00571230, 0x24b)
int t_battlefield::get_area_range_factor(t_combat_creature* creature, t_map_point_2d& target, int size) const
{
	if (!get_area_range_target(creature, target, size))
		return 0;

	t_combat_creature_list           targets;
	t_combat_creature_list::iterator position;
	t_combat_creature const*         attacker = get_acting_creature();

	targets = get_area_targets(get_cell_center(target), *attacker);
	for (position = targets.begin(); position != targets.end(); position++)
	{
		if (!attacker->is_friendly(**position))
			break;
	}
	if (position == targets.end())
		return 0;
	return attacker->get_range_factor(target);
}

VA(0x005714a0, 0x13a)
int t_battlefield::get_turns_to_reach(t_combat_creature const* creature, t_map_point_2d const& position) const
{
	int           movement = creature->get_combat_movement();
	int           cost = 0;
	t_combat_path path;
	int           turns = 0;
	int           step;

	if (creature->get_cell_position() == position)
		return 1;
	if (!creature->get_path_finder(false).get_path(position, path))
		return -1;
	do
	{
		turns++;
		cost += movement;
		step = get_next_waypoint_index(path, cost);
		cost = path[step].cost;
	} while (step > 0 && turns < 4);
	return turns;
}

VA(0x005715e0, 0x95)
void t_battlefield::set_cursor_frame(t_map_point_2d const& position, t_bitmap_cursor& cursor) const
{
	int turns = get_turns_to_reach(m_acting_creature, position);

	if (turns != -1)
		cursor.set_frame(format_string("%i", turns));
}

DATA_AT(0x00aa0f38)
static t_external_string const k_text_move_here("move_here.misc");
DATA_AT(0x00aa0f20)
static t_external_string const k_text_fly_here("fly_here.misc");

VA(0x005718a0, 0x197)
t_mouse_window* t_battlefield::get_move_cursor(t_map_point_2d const& position, std::string& text)
{
	t_bitmap_cursor* cursor;

	select_target(NULL);
	if (m_acting_creature->is_flying())
	{
		text = k_text_fly_here;
		cursor = &m_fly_cursor;
	}
	else
	{
		text = k_text_move_here;
		cursor = &m_walk_cursor;
	}
	set_cursor_frame(position, *cursor);
	return cursor->window;
}

VA(0x00571a40, 0x7)
t_combat_spell* t_battlefield::get_default_spell() const
{
	return m_default_spell;
}

VA(0x00571a50, 0x360)
t_mouse_window* t_battlefield::get_new_cursor(t_screen_point point)
{
	t_mouse_window* result = m_normal_cursor.window;

	m_help_text = "";
	if (m_acting_creature == NULL)
		return result;
	if (m_state != k_combat_state_player_turn && m_state != k_combat_state_remote_turn
	    && !(m_combat_window->is_networked_combat() && m_state == k_combat_state_turn_start && m_waits_for_remote_action))
		return result;
	if (m_is_dialog_delay)
		return result;

	t_combat_creature* creature = creature_hit_test(point);

	if (creature != NULL)
	{
		if (creature != m_last_moused_creature && creature->get_current_action() == k_combat_actor_action_wait
		    && !creature->is_active(k_spell_frozen))
			creature->set_animation(k_combat_actor_action_fidget);
		m_help_text = creature->get_name(false);
	}
	m_last_moused_creature = creature;
	if (m_state != k_combat_state_player_turn)
	{
		select_target(creature);
		if (creature != NULL)
			return m_info_cursor.window;
		return m_normal_cursor.window;
	}
	if (m_spell != NULL)
		return m_spell->mouse_move(point, m_help_text);

	t_counted_ptr<t_combat_user_action> action;

	action = get_combat_user_action(*this, point, creature);
	m_user_action = compare_user_actions(m_user_action, action);
	return m_user_action->get_cursor(*this, m_help_text);
}

VA(0x00571db0, 0x2a)
void t_battlefield::left_button_down(t_screen_point const& point)
{
	if (m_state != k_combat_state_player_turn || m_is_dialog_delay)
		return;
	if (m_spell == NULL)
		return;
	m_spell->left_button_down(point);
}

VA(0x00571de0, 0x8e)
void t_battlefield::left_click(t_screen_point const& point)
{
	if (m_state != k_combat_state_player_turn || m_is_dialog_delay)
		return;
	if (m_acting_creature == NULL)
		return;
	if (m_spell != NULL)
		m_spell->left_click(point);
	else if (m_user_action != NULL)
		m_user_action->execute(*this);
	if (m_state != k_combat_state_player_turn)
		hide_movement_shading();
}

VA(0x00571e70, 0xa6)
void t_battlefield::cast_default_spell(t_screen_point const& point)
{
	t_spell spell = m_acting_creature->get_default_spell();

	if (spell == k_spell_none)
		return;
	m_spell = create_combat_spell(*this, spell);
	if (m_spell == NULL)
		return;
	set_buttons();
	if (!m_spell->begin_casting() || !m_spell->left_click(point))
		m_spell = NULL;
	set_buttons();
}

// Dead in retail (never called).
void t_battlefield::get_attack_angles(t_attackable_object const& target, t_attack_angle_list& result) const
{
	get_attack_angles(*m_acting_creature, target, result);
}

VA(0x00571f20, 0x233)
void t_battlefield::get_attack_angles(t_combat_creature const& creature, t_attackable_object const& target,
                                      t_attack_angle_list& result) const
{
	result = m_data_cache.get_attack_angles(creature, target, false);
}

VA(0x00572160, 0x10f)
void t_battlefield::add_threat(t_combat_creature* creature)
{
	t_threat_footprint const& footprint = creature->get_threat_footprint();
	int                       size = footprint.get_size();
	t_map_point_2d            offset;
	t_map_point_2d            position = creature->get_cell_position();
	t_map_point_2d            point;
	bool const*               cell = footprint.get();
	t_direction const*        angle = footprint.get_angles(); // Dead in retail (never read)
	int                       creature_size = creature->get_footprint_size();
	int                       border = (size - creature_size) / 2;

	position.row -= border;
	position.column -= border;
	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (*cell++)
			{
				point = position + offset;
				if (m_cell_map.is_valid(point))
					m_cell_map.get(point).add_threat(creature);
			}
			angle++;
		}
	}
}

VA(0x00572270, 0xf4)
void t_battlefield::remove_threat(t_combat_creature* creature)
{
	t_threat_footprint const& footprint = creature->get_threat_footprint();
	int                       size = footprint.get_size();
	t_map_point_2d            offset;
	t_map_point_2d            position = creature->get_cell_position();
	t_map_point_2d            point;
	bool const*               cell = footprint.get();
	int                       border = (size - creature->get_footprint_size()) / 2;

	position.row -= border;
	position.column -= border;
	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*cell++)
				continue;
			point = position + offset;
			if (m_cell_map.is_valid(point))
				m_cell_map.get(point).remove_threat(creature);
		}
	}
}

// Dead in retail (never called): whether an enemy would interfere with the creature if it stood in
// the cell `position`. The test is that of t_combat_ai::would_interfere, for every enemy on the
// field. The game asks only about the cell where the creature stands, with the form below.
//
// Evidence: the debug build has the function here, in front of the form with one parameter; the
// size (0x1e9) and all 22 calls agree with it. The angle is a product there, not get_angle.
bool t_battlefield::enemy_adjacent(t_combat_creature const& creature, t_map_point_2d const& position) const
{
	t_map_point_2d                         center;
	t_combat_creature_list::const_iterator end = m_creatures.end();
	t_combat_creature_list::const_iterator it;

	if (creature.is_in_tower())
		return false;

	int half_size = creature.get_half_footprint_size();

	center = position;
	center <<= k_subcell_shift;
	center.row += half_size;
	center.column += creature.get_half_footprint_size();
	for (it = m_creatures.begin(); it != end; it++)
	{
		t_combat_creature const& other = **it;

		if (creature.is_friendly(other) || !other.is_awake())
			continue;

		int distance = other.get_edge_subcell_distance(center);
		int maximum_distance = ((other.get_attack_range() + 1) << k_subcell_shift) + half_size;

		if (distance > maximum_distance)
			continue;

		int angle = get_angle(other.get_footprint_center(), center);
		int other_angle = other.get_current_direction() * 45;

		if (get_difference(angle, other_angle) * 2 <= other.get_arc_threat())
			return true;
	}
	return false;
}

bool t_battlefield::enemy_adjacent(t_combat_creature const& creature) const
{
	t_combat_creature_list const& creatures = m_data_cache.get_interferes_with_creature_list(creature);

	return !creatures.empty();
}

// In the reach of an enemy T a creature C goes freely only straight towards it or away from it.
// Each of the other six steps (x) costs at least a quarter of a turn more. With several enemies a
// step is free if one of them leaves it free.
//
//     x o x       o x x
//     x C x       x C x
//     x o x       x x o
//       T               T
//
// Only an enemy that flies hinders a creature that flies.
VA(0x00572370, 0x2be)
void t_battlefield::get_impeded_angles(t_combat_creature const& creature, t_map_point_2d const& position, bool* result) const
{
	t_map_point_2d                         offset;
	bool                                   is_impeded = false;
	t_combat_footprint const&              footprint = creature.get_footprint();
	int                                    size = footprint.get_size();
	int                                    footprint_size = creature.get_footprint_size();
	t_map_point_2d                         point;
	t_combat_creature_list::const_iterator threat;
	bool const*                            cell = footprint.get();
	t_map_point_2d                         center;
	t_map_point_2d                         other_center; // Dead in retail (never used)
	bool                                   is_flying = creature.is_flying();

	center = position << k_subcell_shift;
	footprint_size <<= 3;
	center.row += footprint_size;
	center.column += footprint_size;
	if (!creature.has_ability(k_ability_ignore_zones_of_control))
	{
		for (offset.row = 0; offset.row < size; offset.row++)
		{
			for (offset.column = 0; offset.column < size; offset.column++)
			{
				if (!*cell++)
					continue;

				point = position + offset;

				t_battlefield_cell const&     battlefield_cell = m_cell_map.get(point);
				t_combat_creature_list const& threats = battlefield_cell.get_threat_list();

				for (threat = threats.begin(); threat != threats.end(); threat++)
				{
					t_combat_creature const* other = *threat;

					if (other->get_controller() == creature.get_controller())
						continue;
					if (other->get_number() == 0)
						continue;
					if (is_flying && !other->is_flying())
						continue;
					if (!is_impeded)
					{
						is_impeded = true;
						memset(result, true, k_direction_count);
					}

					int direction = get_direction(other->get_footprint_center(), center);

					direction &= 3;
					result[direction] = false;
					result[direction + 4] = false;
				}
			}
		}
	}
	if (!is_impeded)
		memset(result, false, k_direction_count);
}

VA(0x00572630, 0x6d)
void t_battlefield::set_auto_combat(bool is_local, bool enabled)
{
	// Evidence: the debug build has an assertion here; the words are ours.
	assert(m_combat_window);

	bool attacker;
	bool defender;

	if (!m_combat_window->is_remote(false))
		attacker = is_local;
	else
		attacker = !is_local;
	if (!m_combat_window->is_remote(true))
		defender = is_local;
	else
		defender = !is_local;
	if (attacker)
		m_auto_combat[k_combat_side_attacker] = enabled;
	if (defender)
		m_auto_combat[k_combat_side_defender] = enabled;
	set_buttons();
	if (enabled)
	{
		// Evidence: the debug build compares a member of 4 bytes with two numbers here. That it is
		// the state, and which two, is our reading.
		assert(m_state == k_combat_state_player_turn || m_state == k_combat_state_remote_turn);
		m_state = k_combat_state_turn_start;
		choose_action();
	}
}

VA(0x005726a0, 0x4c)
void t_battlefield::cancel_spell()
{
	if (m_spell == NULL || m_state != k_combat_state_player_turn || m_is_dialog_delay)
		return;
	m_spell = NULL;
	set_buttons();
}

DATA_AT(0x00aa0f08)
static t_external_string const k_text_adventure_only("adventure_only.spells");

VA(0x00572800, 0x38e)
void t_battlefield::open_spellbook(t_window* window)
{
	t_counted_ptr<t_spellbook_window> spellbook;
	t_spellbook_window_data           data;
	t_adventure_frame*                frame = m_combat_window->get_context()->get_adventure_frame();

	spellbook = new t_spellbook_window(m_acting_creature, window, frame, *m_grail_data[m_acting_creature->belongs_to_defender()],
	                                   t_spellbook_window::k_open_combat_spells);
	if (!spellbook->run_modal())
		return;
	data = spellbook->get_selected_spell();
	m_spell = create_combat_spell(*this, data.spell);
	if (m_spell == NULL)
	{
		std::string text = replace_keywords(k_text_adventure_only, "%spell_name", get_spell_name(data.spell));

		ok_dialog(text);
		return;
	}
	if (data.is_artifact)
		m_spell->set_artifact(data.slot, data.backpack_index);
	set_buttons();
	if (!m_spell->begin_casting())
	{
		m_spell = NULL;
		set_buttons();
	}
	if (m_state != k_combat_state_player_turn)
		hide_movement_shading();
}

DATA_AT(0x00aa0ef0)
static t_external_string const k_combat_action_defend("combat_action.defend");

VA(0x00572ca0, 0xe7)
void t_battlefield::defend()
{
	t_combat_action_message message(*m_acting_creature, k_combat_action_defend, k_combat_action_message_priority_lowest);

	m_message_displayer->display_action_message(message, 1500);
	m_action_is_announced = false;
	m_acting_creature->set_defending(true);
	m_state = k_combat_state_action;
	update_state();
}

DATA_AT(0x00aa0ed8)
static t_external_string const k_combat_action_wait("combat_action.wait");

VA(0x00572ea0, 0xe3)
void t_battlefield::wait_action()
{
	t_combat_action_message message(*m_acting_creature, k_combat_action_wait, k_combat_action_message_priority_lowest);

	m_message_displayer->display_action_message(message, 1500);
	m_action_is_announced = false;
	m_acting_creature->set_waiting(true);
	m_state = k_combat_state_none;
	select_next_creature();
}

typedef t_artifact_prop::t_effect<t_artifact_prop::t_spell_charges_base, k_artifact_effect_spell_charges> t_spell_charges;

// Fills the wands of the creature, so that they begin the next combat full.
VA(0x00573580, 0x6f)
static void reset_wands(t_combat_creature& creature)
{
	for (t_artifact_slot slot = t_artifact_slot(0); slot < k_artifact_slot_hero_count; enum_incr(slot))
	{
		t_artifact const&                      artifact = creature.get_artifact(slot);
		t_artifact_effect_list const&          effects = artifact.get_effects();
		t_artifact_effect_list::const_iterator stop = effects.end();
		t_artifact_effect_list::const_iterator effect;

		for (effect = effects.begin(); effect != stop; ++effect)
		{
			t_spell_charges* charges = dynamic_cast<t_spell_charges*>(effect->get());

			if (charges != NULL)
				charges->reset_spell_points();
		}
	}
}

static void reset_wands(t_combat_creature_list& creatures)
{
	t_combat_creature_list::iterator stop = creatures.end();
	t_combat_creature_list::iterator position = creatures.begin();

	for (; position != stop; position++)
	{
		if (!(*position)->is_summoned())
			reset_wands(**position);
	}
}

VA(0x00572f90, 0x5d6)
void t_battlefield::end_combat()
{
	t_combat_creature_list::iterator position;
	t_combat_creature*               creature;
	t_combat_context*                context = m_combat_window->get_context();
	t_creature_array*                losses = context->get_losses();
	t_player**                       players = get_players();
	t_counted_ptr<t_creature_stack>  leaders[k_combat_side_count];
	bool                             keeps_artifacts = context->keeps_artifacts();
	t_creature_array**               armies = get_armies();

	leaders[k_combat_side_attacker] = &m_armies[k_combat_side_attacker]->get_leader();
	leaders[k_combat_side_defender] = &m_armies[k_combat_side_defender]->get_leader();
	stop_music();
	// Retail bug: the wands of those who have left by Town Gate, in m_escaped_creatures, are not
	// filled. A wand that was used before begins the next combat with what was left. The artifacts
	// and the losses below are done for both lists.
	reset_wands(m_creatures);

	t_artifact_list artifacts;

	for (position = m_creatures.begin(); position != m_creatures.end(); position++)
	{
		creature = *position;
		if (!keeps_artifacts)
			creature->redistribute_artifacts(armies, artifacts);
		creature->record_losses(losses);
		creature->update_original_army(armies);
	}
	for (position = m_escaped_creatures.begin(); position != m_escaped_creatures.end(); position++)
	{
		creature = *position;
		if (!keeps_artifacts)
			creature->redistribute_artifacts(armies, artifacts);
		creature->record_losses(losses);
		creature->update_original_army(armies);
	}
	for (int i = 0; i < k_combat_side_count; i++)
	{
		if (players[i] == NULL || players[i]->is_computer())
			m_armies[i]->consolidate();
	}

	t_combat_result result = m_combat_window->get_result();

	post_process_combat_results(armies, players, losses, result, m_combat_window, context->get_town(), *m_escape_data);
	report_combat_results(armies, players, losses, m_combat_window->get_result(), m_combat_window, m_is_town_battle, leaders,
	                      *m_escape_data);

	t_counted_ptr<t_battlefield> self(this);

	clear();
	m_combat_window->close();
	if (m_combat_window->is_remote(false))
	{
		if (!m_combat_window->is_networked_combat())
		{
			try
			{
				send_combat_results(m_combat_window->get_remote_opponent_player_id(), armies, losses, result, artifacts);
			}
			catch (std::exception& error)
			{
				std::string text("send_remote_combat_completed threw exception ");

				text += error.what();
				DEBUG_MESSAGE(text.c_str());
			}
		}
	}
	else
	{
		t_adventure_map* map = context->get_adventure_map();
		t_adv_map_point  location(context->get_location());

		post_process_apply_combat_results(armies, players, losses, result, context->get_location(), context->get_adventure_frame(),
		                                  context->get_town());
		run_result_scripts(*context, losses, result);
		if (!map->is_game_over())
		{
			for (int i = 0; i < k_combat_side_count; i++)
			{
				for (int place = 0; place < t_creature_array::k_size; place++)
					(*armies[i])[place].clear_temporary_bonuses();
			}

			t_counted_ptr<t_army> new_army;

			post_process_apply_combat_surrender(armies, players, losses, result, location, context->get_adventure_frame(),
			                                    context->get_town(), artifacts, keeps_artifacts, context->get_are_real_armies(),
			                                    new_army, *m_escape_data);
			m_combat_window->set_new_army_ptr(new_army);
		}
	}
}

VA(0x00573790, 0x41)
bool t_battlefield::is_computer_controlled(bool defender) const
{
	return m_lost_remote_player[defender] || m_players[defender] == NULL || m_players[defender]->is_computer()
	       || m_players[defender]->is_eliminated();
}

VA(0x005737e0, 0xb2)
bool t_battlefield::is_computer_controlled(t_combat_creature const& creature) const
{
	if (creature.has_ability(k_ability_berserk))
		return true;
	if (creature.is_active(k_spell_berserk))
		return true;

	bool defender = creature.get_controller();

	if (m_auto_combat[defender])
		return true;
	return is_computer_controlled(defender);
}

bool t_battlefield::is_remote_controlled(t_combat_creature const& creature) const
{
	if (is_computer_controlled(creature))
		return false;

	bool defender = creature.get_controller();

	if (m_lost_remote_player[defender])
		return false;
	return !get_player(defender)->is_local();
}

VA(0x005738a0, 0x1d7)
void t_battlefield::get_berserk_targets(t_combat_creature const& creature, t_combat_creature_list& result) const
{
	t_attack_angle                         angle;
	t_combat_creature_list::const_iterator position;
	int                                    best_cost;

	for (position = m_creatures.begin(); position != m_creatures.end(); position++)
	{
		t_combat_creature* target = *position;

		if (target->get_number() == 0)
			continue;
		if (target == &creature)
			continue;
		if (creature.check_cowardice(*target))
			continue;

		t_attack_angle_list const& angles = m_data_cache.get_attack_angles(creature, *target, false);

		if (!angles.empty())
		{
			angle = *angles.get_closest();

			int cost = angle.path_cost;

			if (!result.empty())
			{
				if (best_cost < cost)
					continue;
				if (best_cost > cost)
					result.clear();
			}
			result.push_back(target);
			best_cost = cost;
		}
	}
}

VA(0x00573a80, 0x21f)
void t_battlefield::choose_berserk_melee_action()
{
	t_combat_creature_list targets;
	t_attack_angle         angle;
	int                    count;

	get_berserk_targets(*m_acting_creature, targets);
	count = targets.size();
	if (count == 0)
	{
		if (!m_acting_creature->is_waiting())
			wait_action();
		else
			defend();
		return;
	}

	count = targets.size();

	t_combat_creature_list::iterator position;
	int                              index = (*m_random)(count, k_no_battlefield_id, m_acting_creature->get_battlefield_id(),
	                                                     k_combat_random_berserk_melee);

	for (position = targets.begin(); position != targets.end(); position++)
	{
		if (index-- == 0)
			break;
	}

	t_combat_creature* target = *position;

	t_attack_angle_list const& angles = target->get_attack_angles(*this);

	angle = *angles.get_closest();

	bool returns = m_acting_creature->has_ability(k_ability_strike_and_return);

	move_to_attack(target, angle.position, returns);
}

VA(0x00573ca0, 0x245)
void t_battlefield::choose_berserk_ranged_action()
{
	t_combat_creature_list::iterator position;
	t_combat_creature_list           targets;
	int                              best_distance;

	for (position = m_creatures.begin(); position != m_creatures.end(); position++)
	{
		t_combat_creature* target = *position;

		if (target->get_number() == 0)
			continue;
		if (target == m_acting_creature)
			continue;
		if (m_acting_creature->check_cowardice(*target))
			continue;
		if (target->is_active(k_spell_sanctuary))
			continue;
		if (!can_see(*m_acting_creature, *target))
			continue;

		int distance = m_acting_creature->get_edge_distance(*target);

		if (!targets.empty())
		{
			if (best_distance < distance)
				continue;
			if (best_distance > distance)
				targets.clear();
		}
		targets.push_back(target);
		best_distance = distance;
	}
	if (targets.size() == 0)
	{
		choose_berserk_melee_action();
		return;
	}

	int index = (*m_random)(targets.size(), k_no_battlefield_id, m_acting_creature->get_battlefield_id(),
	                        k_combat_random_berserk_ranged);

	for (position = targets.begin(); position != targets.end(); position++)
	{
		if (index-- == 0)
			break;
	}

	t_combat_creature* target = (*position).get();

	begin_ranged_attack(target);
}

VA(0x00573ef0, 0x451)
void t_battlefield::choose_action()
{
	if (m_state != k_combat_state_turn_start || m_animation_count > 0)
		return;
	// Evidence: the debug build has both assertions. The words fit their lengths, has_moved() could
	// be another question of the same class.
	assert(m_acting_creature);
	assert(!m_acting_creature->has_moved());
	hide_movement_shading();

	t_combat_window* combat_window = m_combat_window;

	if (!combat_window->is_networked_combat()
	    || (!combat_window->is_remote(m_acting_creature->get_controller()) && !m_action_is_announced && m_action_id != 0))
		set_random_seed(random());
	if (combat_window->is_networked_combat())
	{
		if (!m_action_is_announced)
		{
			m_action_id++;
			combat_window->net_send_action_started(m_action_id);
			m_action_is_announced = true;
		}
		if (m_remote_action_id < m_action_id)
			combat_window->process_start_messages();
		if (m_remote_action_id < m_action_id)
		{
			m_waits_for_remote_action = true;
			set_buttons();
			if (m_viewer != NULL)
				m_viewer->update_cursor();
			return;
		}
	}
	if (is_remote_controlled(*m_acting_creature))
		m_state = k_combat_state_remote_turn;
	else if (is_computer_controlled(*m_acting_creature))
		m_state = k_combat_state_computer_turn;
	else
	{
		m_state = k_combat_state_player_turn;
		if (get_show_combat_movement_shading())
			show_movement_shading(m_acting_creature);
	}
	set_buttons();
	if (m_viewer != NULL)
		m_viewer->update_cursor();
	if (m_state == k_combat_state_computer_turn)
	{
		paint_windows();
		if (m_acting_creature->is_active(k_spell_berserk))
		{
			if (can_shoot(*m_acting_creature))
				choose_berserk_ranged_action();
			else
				choose_berserk_melee_action();
		}
		else
		{
			t_combat_ai ai(*m_acting_creature);

			if (ai_check_retreat(*this))
				return;

			t_counted_ptr<t_abstract_combat_ai_action> action = ai.get_best_action();

			action->perform_action();
		}
	}
	else if (m_state == k_combat_state_remote_turn)
		m_combat_window->process_action_messages();
}

VA(0x00574350, 0x32)
void t_battlefield::lost_remote_player(bool defender)
{
	m_lost_remote_player[defender] = true;
	if (m_state == k_combat_state_remote_turn || m_state == k_combat_state_turn_start)
	{
		m_state = k_combat_state_turn_start;
		choose_action();
	}
}

VA(0x00574390, 0x4)
t_combat_creature* t_battlefield::get_acting_creature() const
{
	return m_acting_creature;
}

VA(0x005743a0, 0x4)
t_mouse_window* t_battlefield::get_blocked_cursor() const
{
	return m_blocked_cursor.window;
}

VA(0x005743b0, 0x7)
t_mouse_window* t_battlefield::get_info_cursor() const
{
	return m_info_cursor.window;
}

VA(0x005743c0, 0x7)
t_mouse_window* t_battlefield::get_normal_cursor() const
{
	return m_normal_cursor.window;
}

VA(0x005743d0, 0x7)
t_mouse_window* t_battlefield::get_spell_cursor() const
{
	return m_spell_cursor;
}

VA(0x005743e0, 0x7)
t_mouse_window* t_battlefield::get_spell_cannot_cast_cursor() const
{
	return m_spell_cannot_cast_cursor.window;
}

// Dead in retail (never called). So the cursor for a tower is loaded, but nobody sees it.
t_mouse_window* t_battlefield::get_tower_move_cursor() const
{
	return m_tower_move_cursor.window;
}

VA(0x005743f0, 0x250)
void t_battlefield::begin_throw_potion(t_direction direction)
{
	t_handler_1<t_combat_creature&>        handler;
	t_counted_ptr<t_play_combat_animation> animation;
	t_combat_action_message message(*m_acting_creature, m_spell->get_action_text(false), k_combat_action_message_priority_normal);
	t_spell                 spell = get_potion_effect(m_spell->get_artifact_type());

	start_animation(*m_acting_creature, spell, message);
	m_sequence_loader.add(m_acting_creature->get_cache(k_combat_actor_action_melee, direction));
	handler = bound_handler(*m_spell, &t_combat_spell::execute);
	animation = new t_play_combat_animation(*m_acting_creature, direction, k_combat_actor_action_melee, true);
	animation->set_key_frame_handler(handler);
	animation->set_end_handler(m_end_animation_handler);
	animation->display_action_message(message);
	m_acting_creature->set_animation(animation);
	begin_action(true);
}

VA(0x00574640, 0x1ad)
void t_battlefield::begin_spell(t_direction direction, t_handler_1<t_combat_creature&> handler,
                                t_handler_1<t_combat_creature&> end_handler, t_combat_action_message const& message)
{
	m_sequence_loader.add(m_acting_creature->get_cache(k_combat_actor_action_cast_spell, direction));

	t_counted_ptr<t_play_combat_animation> animation;

	animation = new t_play_combat_animation(*m_acting_creature, direction, k_combat_actor_action_cast_spell, true);
	animation->set_key_frame_handler(handler);
	animation->set_end_handler(end_handler);
	animation->display_action_message(message);
	m_acting_creature->set_animation(animation);
}

VA(0x00574bf0, 0x67)
static t_direction get_spell_direction(t_combat_creature const& caster, t_map_point_2d const& target)
{
	int angle = get_angle(caster.get_footprint_center(), target);

	angle = (angle + 45) / 90 << 1;
	return t_direction(angle & 7);
}

VA(0x005748c0, 0xad)
static t_direction get_spell_direction(t_combat_creature const* caster, t_combat_creature const* target)
{
	if (target == NULL || target == caster)
		return caster->get_current_direction();
	return get_spell_direction(*caster, target->get_footprint_center());
}

VA(0x005747f0, 0xc8)
void t_battlefield::begin_spell(t_combat_creature const* target, t_handler_1<t_combat_creature&> handler,
                                t_handler_1<t_combat_creature&> end_handler, t_combat_action_message const& message)
{
	assert(m_animation_count == 0);
	begin_spell(get_spell_direction(m_acting_creature, target), handler, end_handler, message);
}

VA(0x00574970, 0x277)
void t_battlefield::begin_spell(t_map_point_2d const& target)
{
	assert(m_spell);
	if (m_state == k_combat_state_player_turn && m_combat_window->is_networked_combat())
		m_spell->initiate_remote_casting();

	t_handler_1<t_combat_creature&> handler;
	t_map_point_2d                  position;

	position = get_cell_center(target);
	if (m_spell->is_potion())
	{
		begin_throw_potion(get_spell_direction(*m_acting_creature, position));
		return;
	}

	t_combat_action_message message(*m_acting_creature, m_spell->get_action_text(false), k_combat_action_message_priority_normal);

	handler = bound_handler(*m_spell, &t_combat_spell::execute);
	begin_spell(get_spell_direction(*m_acting_creature, position), handler, m_end_animation_handler, message);
	begin_action(true);
}

VA(0x00574c60, 0x3a7)
void t_battlefield::begin_spell(t_combat_creature const* target)
{
	assert(m_spell);
	if (m_state == k_combat_state_player_turn && m_combat_window->is_networked_combat())
		m_spell->initiate_remote_casting();

	t_handler_1<t_combat_creature&> handler;
	// Chosen for the match, not proven: the debug build has 4 bytes in its frame here that nothing
	// reads; the name is ours.
	t_direction                     direction;

	if (m_spell->is_potion())
	{
		if (target != NULL && target != m_acting_creature)
		{
			begin_throw_potion(get_spell_direction(m_acting_creature, target));
			return;
		}

		t_handler_1<t_window*>  end_handler;
		t_combat_action_message message(*m_acting_creature, m_spell->get_action_text(false), k_combat_action_message_priority_normal);

		m_acting_creature->set_animation(k_combat_actor_action_fidget);

		t_spell spell = get_potion_effect(m_spell->get_artifact_type());

		end_handler
			= discard_argument<t_window*>(add_argument<t_combat_creature&>(bound_handler(*m_spell, &t_combat_spell::execute), *m_acting_creature));
		start_animation(*m_acting_creature, spell, end_handler, message);
	}
	else
	{
		t_combat_action_message message(*m_acting_creature, m_spell->get_action_text(false), k_combat_action_message_priority_normal);

		handler = bound_handler(*m_spell, &t_combat_spell::execute);
		begin_spell(get_spell_direction(m_acting_creature, target), handler, m_end_animation_handler, message);
	}
	begin_action(true);
}

namespace
{
	// Waits at the end of a creature's spell animation to show the next one.
	class t_delayed_spell_animation : public t_handler_base_1<t_window*>, public t_counted_animation
	{
	public:
		t_delayed_spell_animation(t_battlefield& battlefield, t_combat_creature& creature, t_spell spell,
		                          t_handler_1<t_window*> previous_handler, t_handler_1<t_window*> handler);

		virtual void operator()(t_window* window);
		virtual void display_action_message(t_combat_action_message const& message);
		virtual void erase_action_message();

	private:
		t_combat_creature&      m_creature;
		t_combat_action_message m_message;
		t_spell                 m_spell;
		t_handler_1<t_window*>  m_previous_handler; // of the animation that is shown now
		t_handler_1<t_window*>  m_handler;
	}; // SIZE(t_delayed_spell_animation, 0x5c)

	VA(0x00575010, 0xec)
	t_delayed_spell_animation::t_delayed_spell_animation(t_battlefield& battlefield, t_combat_creature& creature, t_spell spell,
	                                                     t_handler_1<t_window*> previous_handler, t_handler_1<t_window*> handler)
		: t_counted_animation(battlefield), m_creature(creature), m_spell(spell), m_previous_handler(previous_handler),
		  m_handler(handler)
	{
	}

	VA(0x00575210, 0xfc)
	void t_delayed_spell_animation::operator()(t_window* window)
	{
		t_counted_ptr<t_delayed_spell_animation> self = this;

		m_previous_handler(window);
		animation_ended();
		m_battlefield.start_animation(m_creature, m_spell, m_handler, m_message);
		m_previous_handler = NULL;
		m_handler = NULL;
		m_message.clear();
	}

	VA(0x00575310, 0x18a)
	void t_delayed_spell_animation::display_action_message(t_combat_action_message const& message)
	{
		m_message = message;
	}

	VA(0x005754a0, 0x8)
	void t_delayed_spell_animation::erase_action_message()
	{
		m_message.clear();
	}
} // namespace

VA(0x005754b0, 0x3fd)
void t_battlefield::start_animation(t_combat_creature& creature, t_spell spell, t_handler_1<t_window*> handler,
                                    t_combat_action_message const& message)
{
	t_cached_ptr<t_animation> animation = get_spell_animation(spell, get_model_scale());

	if (animation == NULL)
	{
		m_spell = NULL;
		handler(NULL);
		return;
	}

	t_counted_ptr<t_spell_effect_window> window;

	window = creature.get_spell_animation();
	if (window != NULL)
	{
		t_handler_1<t_window*>     previous_handler = window->get_end_handler();
		t_delayed_spell_animation* delayed
			= new t_delayed_spell_animation(*this, creature, spell, previous_handler, handler);

		window->display_action_message(message);
		window->set_end_handler(delayed);
		return;
	}

	t_screen_point point;

	point = creature.get_animation_position(animation);

	window = new t_spell_effect_window(&creature, animation, point, get_combat_animation_speed(), m_viewer);
	window->set_end_handler(handler);
	window->display_action_message(message);
	window->set_range(0, animation->get_frame_count(), false);
	get_combat_sound(spell)->play(get_sound_volume());
	creature.set_spell_animation(window);
}

VA(0x00575960, 0x108)
void t_battlefield::start_animation(t_combat_creature& creature, t_spell spell, t_combat_action_message const& message)
{
	t_handler_1<t_window*> handler;

	handler = add_2nd_argument<t_window*, t_combat_creature&>(bound_handler(*this, &t_battlefield::end_pre_action_animation), creature);
	start_animation(creature, spell, handler, message);
}

VA(0x00575a70, 0x11c)
void t_battlefield::start_pre_action_animation(t_combat_creature& creature, t_spell spell, t_combat_action_message const& message)
{
	t_handler_1<t_window*> handler;

	// Chosen for the match, not proven: the debug build has an assertion here, as long as the test
	// of one number. m_animation_count is not that number: a creature with bad morale flinches
	// first, and two creatures can show their morale at the same time.
	assert(m_state == k_combat_state_none);
	handler = add_2nd_argument<t_window*, t_combat_creature&>(bound_handler(*this, &t_battlefield::end_pre_action_animation), creature);
	m_combat_window->enable_all_buttons(false);
	set_buttons();
	start_animation(creature, spell, handler, message);
}

VA(0x00575b90, 0x1f)
void t_battlefield::set_influences()
{
	t_combat_creature_list::iterator stop = creatures_end();
	t_combat_creature_list::iterator position = creatures_begin();

	for (; position != stop; position++)
		(*position)->set_influence();
}

// Dead in retail (never called). It is empty in the debug build too.
void t_battlefield::set_passability(t_battlefield_preset_map_in_game const* map)
{
}

VA(0x00575bb0, 0xf6)
void t_battlefield::add_action(t_handler action, bool is_first)
{
	if (is_first)
		m_pending_actions.push_front(action);
	else
		m_pending_actions.push_back(action);
}

DATA_AT(0x00aa0ec0)
static t_external_string const k_combat_action_magic_resistance("combat_action.magic_resistance");

VA(0x00575dc0, 0x1a6)
bool t_battlefield::check_resistance(t_combat_creature const& caster, t_combat_creature& target, t_spell spell)
{
	if (!can_affect(caster, spell, target))
		return false;

	bool may_resist;

	if (can_resist(spell))
		may_resist = true;
	else if (can_resist_if_enemy(spell) && caster.controlled_by(false) != target.controlled_by(false))
		may_resist = true;
	else
		may_resist = false;

	int roll = (*m_random)(100, target.get_battlefield_id(), caster.get_battlefield_id(),
	                       k_combat_random_magic_resistance);

	if (may_resist && roll >= caster.get_spell_chance(target, spell))
	{
		t_combat_action_message message(target, k_combat_action_magic_resistance, k_combat_action_message_priority_high);

		start_animation(target, k_spell_magic_resistance, message);
		return false;
	}
	return true;
}

VA(0x00575f70, 0x61)
bool t_battlefield::cast_spell(t_combat_creature const& caster, t_combat_creature& target, t_spell spell,
                               t_combat_action_message const& message, int power)
{
	if (!check_resistance(caster, target, spell))
		return false;
	spell = translate_spell(spell);
	target.set_spell(spell, message, power, k_spell_source_cast);
	start_animation(target, spell, message);
	return true;
}

VA(0x00575fe0, 0x2c0)
void t_battlefield::add_attack(t_combat_creature* attacker, t_attackable_object* target, bool is_ranged,
                               t_combat_action_message const& message)
{
	int damage;

	if (is_ranged)
		damage = get_ranged_damage(*attacker, dynamic_cast<t_combat_creature&>(*target));
	else
	{
		int distance = 0;

		if (attacker == m_acting_creature)
			distance = m_distance;

		t_wall_bonus wall_bonus = crosses_wall(*attacker, *target);

		damage = attacker->get_damage(*target, is_ranged, distance, wall_bonus);
	}
	if (target->is_blocking_attack())
		damage = 0;
	else
		damage = target->add_damage(damage, attacker, true, false, message);
	if (!is_ranged)
		m_attacks.push_back(t_attack(*this, attacker, target->get_object(), false, damage));
	if (attacker->has_ability(k_ability_poison))
	{
		t_combat_creature* creature = dynamic_cast<t_combat_creature*>(target);

		if (creature != NULL && can_affect(*attacker, k_spell_poison, *creature))
		{
			if (target->has_ability(k_ability_death_protection))
				damage >>= 1;
			target->add_poison(damage >> 2, *attacker);
		}
	}
}

VA(0x005762a0, 0x78)
void t_battlefield::resolve_attacks()
{
	std::list<t_attack>::iterator attack;

	for (attack = m_attacks.begin(); attack != m_attacks.end(); attack++)
		attack->resolve();
	for (attack = m_attacks.begin(); attack != m_attacks.end(); attack++)
		attack->check_vampirism();
	m_attacks.clear();
}

VA(0x00576320, 0x6f)
void t_battlefield::initialize_morale()
{
	t_combat_creature_list::iterator position = m_creatures.begin();
	t_combat_creature_list::iterator stop = m_creatures.end();

	for (int i = 0; i < k_combat_side_count; i++)
	{
		m_original_hits[i] = 0;
		m_morale_changes[i] = 0;
	}
	for (; position != stop; position++)
	{
		(*position)->check_morale();
		m_original_hits[(*position)->belongs_to_defender()] += (*position)->get_total_hits();
	}
}

// Who has lost a greater part of its army than the other side loses morale.
VA(0x00576390, 0x11e)
void t_battlefield::update_morale()
{
	t_combat_creature_list::iterator position = m_creatures.begin();
	t_combat_creature_list::iterator stop = m_creatures.end();
	int                              hits[k_combat_side_count];
	int                              losses[k_combat_side_count];
	int                              i;

	for (i = 0; i < k_combat_side_count; i++)
		hits[i] = 0;
	for (; position != stop; position++)
		hits[(*position)->belongs_to_defender()] += (*position)->get_total_hits();
	for (i = 0; i < k_combat_side_count; i++)
	{
		losses[i] = 0;
		if (hits[i] >= m_original_hits[i])
			continue;
		losses[i] = (hits[i] - m_original_hits[i]) * 10 / m_original_hits[i];
	}
	for (i = 0; i < k_combat_side_count; i++)
	{
		int change = losses[i] - losses[1 - i];

		if (change > 0)
			change = 0;

		int difference = change - m_morale_changes[i];

		m_morale_changes[i] = change;
		if (difference == 0)
			continue;
		for (position = m_creatures.begin(); position != stop; position++)
		{
			if ((*position)->belongs_to_defender() == (i == 1))
				(*position)->change_morale(difference);
		}
	}
}

static int const k_covering_alpha = 8; // about half of k_opaque_alpha, for what stands in front of others

// What stands in front of a selected creature is half transparent.
VA(0x00576660, 0xfb)
static void check_transparency(t_abstract_combat_object& object, t_battlefield& battlefield, std::vector<t_screen_rect> const& rects,
                               std::vector<int> const& depths)
{
	int alpha = object.get_normal_alpha();

	if (!object.is_underlay())
	{
		t_screen_rect rect;
		int           depth;
		int           i;

		rect = object.get_rect() + object.get_screen_position();
		rect.left -= 15;
		rect.top -= 15;
		rect.bottom += 15;
		rect.right += 15;
		depth = object.get_depth();
		for (i = rects.size() - 1; i >= 0; i--)
		{
			if (rect.contains(rects[i]) && depth < depths[i])
				break;
		}
		if (i >= 0)
			alpha = k_covering_alpha;
		else
			alpha = object.get_normal_alpha();
	}
	if (object.is_fading())
		object.set_maximum_alpha(alpha);
	else
		object.set_alpha(battlefield, alpha);
}

VA(0x005764b0, 0x1ac)
void t_battlefield::set_transparency()
{
	t_combat_creature_list::const_iterator    selected;
	t_combat_creature_list::const_iterator    selected_stop = m_selected_creatures.end();
	t_combat_creature_list::iterator          position = m_creatures.begin();
	t_combat_creature_list::iterator          stop = m_creatures.end();
	t_screen_rect                             rect;
	std::vector<t_screen_rect>                rects;
	std::vector<int>                          depths;

	for (selected = m_selected_creatures.begin(); selected != selected_stop; selected++)
	{
		rect = (*selected)->get_rect() + (*selected)->get_screen_position();
		rects.push_back(rect);
		depths.push_back((*selected)->get_depth());
	}
	for (; position != stop; position++)
		check_transparency(**position, *this, rects, depths);

	t_stationary_combat_object_list::iterator object = m_castle_objects.begin();
	t_stationary_combat_object_list::iterator object_stop = m_castle_objects.end();

	for (; object != object_stop; object++)
		check_transparency(**object, *this, rects, depths);
}

VA(0x00576760, 0x112)
void t_battlefield::select(t_combat_creature& creature, bool selected)
{
	if (selected == creature.is_selected())
		return;
	creature.set_selected(selected);
	if (selected)
	{
		m_selected_creatures.push_back(&creature);
		set_transparency();
	}
	else
	{
		t_combat_creature_list::iterator position;
		t_combat_creature_list::iterator stop = m_selected_creatures.end();

		creature.set_selection_shadow(false);
		for (position = m_selected_creatures.begin(); position != stop; position++)
		{
			if ((*position).get() == &creature)
			{
				m_selected_creatures.erase(position);
				set_transparency();
				return;
			}
		}
	}
}

VA(0x00576880, 0x13)
t_player* t_battlefield::get_player(bool defender) const
{
	return m_players[defender];
}

VA(0x005768a0, 0x25)
t_player_color t_battlefield::get_player_color(bool defender) const
{
	t_player* player = m_players[defender];

	if (player == NULL)
		return k_player_gray;
	return player->get_color();
}

VA(0x005768d0, 0xd9)
t_combat_creature_list t_battlefield::get_area_targets(t_map_point_2d const& point, t_combat_creature const& attacker) const
{
	int  radius = get_area_attack_radius(attacker);
	bool is_fire = is_hero_or_catapult(attacker);

	return get_area_targets(point, radius, is_fire);
}

VA(0x005769b0, 0x214)
t_combat_creature_list t_battlefield::get_area_targets(t_map_point_2d const& point, int radius, bool is_fire) const
{
	t_combat_creature_list                 result;
	t_combat_creature_list::const_iterator position = m_creatures.begin();
	t_combat_creature_list::const_iterator stop = m_creatures.end();

	for (; position != stop; position++)
	{
		t_combat_creature* creature = *position;
		int                distance = creature->get_edge_subcell_distance(point);

		if (creature->get_number() <= 0)
			continue;
		if (creature->is_active(k_spell_sanctuary))
			continue;
		if (is_fire && creature->has_ability(k_ability_fire_resistance) && distance > 0)
			continue;
		if (is_in_castle(creature->get_cell_position()) && !is_in_castle(point >> k_subcell_shift))
			continue;
		if (distance < radius)
			result.push_back(*position);
	}
	return result;
}

VA(0x00576bd0, 0xc7)
void t_battlefield::select_targets(t_combat_creature_list const& targets)
{
	t_combat_creature_list::iterator       position = m_selected_creatures.begin();
	t_combat_creature_list::iterator       current;
	t_combat_creature_list::iterator       stop = m_selected_creatures.end();
	t_combat_creature_list::const_iterator target;

	while (position != stop)
	{
		current = position;
		position++;
		if (std::find(targets.begin(), targets.end(), *current) == targets.end())
		{
			(*current)->set_selection_shadow(false);
			if (*current != m_acting_creature)
			{
				(*current)->set_selected(false);
				m_selected_creatures.erase(current);
			}
		}
	}
	for (target = targets.begin(); target != targets.end(); target++)
	{
		select(**target, true);
		(*target)->set_selection_shadow(true);
	}
	set_transparency();
}

VA(0x00576ca0, 0x1d1)
void t_battlefield::select_targets(t_map_point_2d const& position, t_combat_creature const& attacker)
{
	t_combat_creature_list targets;

	targets = get_area_targets(get_cell_center(position), attacker);
	select_targets(targets);
}

VA(0x00576e80, 0x120)
void t_battlefield::select_target(t_combat_creature* target)
{
	t_combat_creature_list targets;

	if (target != NULL)
		targets.push_back(target);
	select_targets(targets);
}

VA(0x00576fa0, 0x1c7)
t_combat_creature_list t_battlefield::get_resurrection_targets(t_screen_point const& point, bool defender, t_spell spell) const
{
	t_combat_creature_list           result;
	t_combat_creature_list::iterator position;
	t_combat_creature_list::iterator current;

	result = get_creatures_with_casualties(point, !defender, defender);
	position = result.begin();
	while (position != result.end())
	{
		current = position;
		position++;
		if (!can_place(**current, (*current)->get_cell_position()) || !can_affect(*m_acting_creature, spell, **current))
			result.erase(current);
	}
	return result;
}

VA(0x00577170, 0x269)
t_map_point_2d_list t_battlefield::get_placement_points(t_map_point_2d const& position, t_combat_creature& creature, int tolerance)
{
	t_map_point_2d      cell;
	t_map_point_2d      offset;
	t_map_point_2d      half_size;
	t_map_point_2d_list result;
	int                 cell_distance;
	int                 best_distance;

	half_size.row = half_size.column = creature.get_footprint_size() << 3;
	for (cell.row = get_size(); cell.row-- != 0;)
	{
		cell.column = get_row_start(cell.row);

		int stop = get_row_end(cell.row);

		for (; cell.column < stop; cell.column++)
		{
			if (!can_place(creature, cell))
				continue;
			offset = cell << k_subcell_shift;
			offset += half_size;
			offset -= position;
			cell_distance = sqrt(offset.row * offset.row + offset.column * offset.column);
			if (result.empty())
				best_distance = cell_distance;
			else
			{
				if (cell_distance > best_distance + tolerance)
					continue;
				if (cell_distance < best_distance)
					best_distance = cell_distance;
			}
			result.push_back(cell);
		}
	}

	t_map_point_2d_list::iterator place;
	t_map_point_2d_list::iterator current;

	place = result.begin();
	while (place != result.end())
	{
		current = place;
		place++;
		cell = *current;
		offset = cell << k_subcell_shift;
		offset += half_size;
		offset -= position;
		cell_distance = sqrt(offset.row * offset.row + offset.column * offset.column);
		if (cell_distance > best_distance + tolerance)
			current = result.erase(current);
	}
	return result;
}

VA(0x005773e0, 0x3d)
t_combat_path_data const& t_battlefield::get_path_point(t_map_point_2d const& position) const
{
	return get_current_path_finder().get_data(position);
}

VA(0x00577420, 0x16b)
void t_battlefield::place_obstacle(t_combat_object_model_cache const& model, t_map_point_2d const& position)
{
	bool is_single = model.get()->get_segments().size() == 1;

	if (is_single)
	{
		t_stationary_combat_object* object = new t_stationary_combat_object(*this, model, true);

		place_object(object, position);
	}
	else
	{
		t_counted_ptr<t_compound_object> object = new t_compound_object(model);

		object->place(*this, position);
	}
}

VA(0x00577590, 0x1ad)
void t_battlefield::use_town_gate()
{
	t_combat_action_message message(*m_acting_creature, get_short_spell_name(k_spell_town_gate), k_combat_action_message_priority_normal);
	bool                    defender = m_acting_creature->get_controller();

	assert(!m_used_town_gate[defender]);

	t_combat_creature_list::iterator current = m_creatures.begin();

	while (current != m_creatures.end())
	{
		t_combat_creature_list::iterator next = current;

		++next;

		t_combat_creature const* creature = *current;

		if (creature->belongs_to_defender() == defender && !creature->is_summoned())
		{
			m_escaped_creatures.push_back(*current);

			t_combat_creature* target = *current;

			target->set_spell(k_spell_town_gate, message, 0, k_spell_source_cast);
			target->remove_from_map();
		}
		current = next;
	}
	m_used_town_gate[defender] = true;
	update_state();
}

VA(0x00577740, 0x21a)
t_combat_creature_list t_battlefield::get_creatures_with_casualties(t_screen_point const& point, bool attackers, bool defenders) const
{
	t_map_point_2d                                 cell;
	t_combat_creature_list                         result;
	t_combat_creature_list::const_reverse_iterator stop = m_creatures.rend();
	t_combat_creature_list::const_reverse_iterator position = m_creatures.rbegin();
	unsigned long                                  time = get_time();
	bool                                           is_on_map = cell_hit_test(point, cell);

	for (; position != stop; ++position)
	{
		t_combat_creature* creature = *position;

		if (creature->belongs_to_defender() && !defenders)
			continue;
		if (!creature->belongs_to_defender() && !attackers)
			continue;
		if (creature->get_salvageable_bodies() <= 0)
			continue;
		if (creature->get_alpha() == 0)
			continue;
		if ((is_on_map && creature->in_footprint(cell)) || object_hit_test(*creature, time, point))
			result.push_back(creature);
	}
	return result;
}

VA(0x00577960, 0x9d)
t_stationary_combat_object* t_battlefield::get_tower(t_map_point_2d const& position, t_combat_footprint const& footprint) const
{
	int            size = footprint.get_size();
	t_map_point_2d offset;
	t_map_point_2d point;
	bool const*    cell = footprint.get();

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*cell++)
				continue;
			point = position + offset;
			if (m_cell_map.is_valid(point))
			{
				t_stationary_combat_object* tower = m_cell_map.get(point).get_obstacle(k_obstacle_castle_tower);

				if (tower != NULL)
					return tower;
			}
		}
	}
	return NULL;
}

VA(0x00577a00, 0xc8)
bool t_battlefield::gate_is_blocked() const
{
	if (m_gate == NULL)
		return false;
	if (!gate_is_open())
		return false;

	t_map_rect_2d  rect;
	t_map_point_2d cell;

	rect = m_gate->get_open_rect();
	for (cell.row = rect.top(); cell.row < rect.bottom(); cell.row++)
	{
		for (cell.column = rect.left(); cell.column < rect.right(); cell.column++)
		{
			if (m_cell_map.get(cell).get_creature() != NULL)
				return true;
		}
	}
	return false;
}

VA(0x00577ad0, 0x23)
bool t_battlefield::gate_is_open() const
{
	if (m_gate == NULL)
		return true;
	return m_gate->is_open();
}

// Chosen for the match, not proven: the closing `return;`. In all releases and in the debug
// build open_gate and check_gate_close call this function, so it costs 175 or more, and without
// the `return;` it costs 174 and is copied into both. A closing `return;` is proven in net_join
// of the main menu. Braces round the statement of the inner loop and a t_map_point_3d for the
// cell fit Complete, the Chinese edition, 2.2, 1.1, 1.0 and the debug build as well. An
// initialized rect fits none of them, and a local for the cell of the map not the debug build.
VA(0x00577b00, 0x9b)
void t_battlefield::mark_gate(bool is_open)
{
	t_map_rect_2d  rect;
	t_map_point_2d cell;

	rect = m_gate->get_open_rect();
	for (cell.row = rect.top(); cell.row < rect.bottom(); cell.row++)
	{
		for (cell.column = rect.left(); cell.column < rect.right(); cell.column++)
			m_cell_map.get(cell).set_gate(is_open);
	}
	return;
}

VA(0x00577ba0, 0x89)
void t_battlefield::open_gate(t_handler handler)
{
	assert(m_gate != NULL);
	m_gate->start_animation(*this, k_gate_animation_open, handler);
	mark_gate(true);
}

VA(0x00577c30, 0x9f)
void t_battlefield::check_gate_close()
{
	if (m_gate == NULL)
		return;
	if (!m_gate->is_open() || !m_gate->is_alive())
		return;
	if (!gate_is_blocked())
	{
		m_gate->start_animation(*this, k_gate_animation_close, NULL);
		mark_gate(false);
	}
}

VA(0x00577cd0, 0x23)
bool t_battlefield::has_gate() const
{
	if (m_gate == NULL)
		return false;
	return m_gate->is_alive();
}

VA(0x00577d00, 0x2f)
t_map_point_2d t_battlefield::get_gate_position() const
{
	return m_gate->get_position() >> k_subcell_shift;
}

VA(0x00577d30, 0x31)
t_map_rect_2d t_battlefield::get_gate_rect() const
{
	return m_gate->get_open_rect();
}

VA(0x00577d70, 0xbc)
void t_battlefield::added(t_attackable_obstacle* obstacle)
{
	m_attackable_obstacles.push_back(obstacle);
}

VA(0x00577e30, 0xbc)
void t_battlefield::removed(t_attackable_obstacle* obstacle)
{
	t_counted_ptr<t_attackable_obstacle> counted_obstacle = obstacle;

	m_attackable_obstacles.remove(counted_obstacle);
}

VA(0x00577ef0, 0x8)
int t_battlefield::get_retaliation_time_stamp() const
{
	return m_acting_creature->get_adjusted_speed();
}

void t_battlefield::update_retaliation()
{
	t_combat_creature_list::iterator position;
	t_combat_creature_list::iterator stop;
	int                              time = get_retaliation_time_stamp();

	stop = m_creatures.end();
	for (position = m_creatures.begin(); position != stop; ++position)
		(*position)->update_retaliation(time);
}

VA(0x00577f00, 0x10)
t_creature_array& t_battlefield::get_army(bool defender) const
{
	return *m_armies[defender];
}

VA(0x00577f10, 0x13)
t_abstract_grail_data_source const& t_battlefield::get_grail_data(bool defender) const
{
	return *m_grail_data[defender];
}

VA(0x00577f30, 0x10)
long t_battlefield::get_new_battlefield_id()
{
	return m_next_battlefield_id++;
}

VA(0x00577f40, 0x8)
long t_battlefield::get_last_battlefield_id() const
{
	return m_next_battlefield_id - 1;
}

VA(0x00577f50, 0x10)
long t_battlefield::get_new_stationary_object_id()
{
	return m_next_stationary_object_id++;
}

VA(0x00577f60, 0x5d)
int t_battlefield::get_active_creature_count(bool defender) const
{
	t_combat_creature_list::const_iterator stop = m_creatures.end();
	t_combat_creature_list::const_iterator position = m_creatures.begin();
	int                                    result = 0;

	for (; position != stop; ++position)
	{
		t_combat_creature const* creature = *position;

		if (creature->get_controller() != defender)
			continue;
		if (creature->get_number() == 0)
			continue;
		if (creature->is_incapacitated())
			continue;
		result++;
	}
	return result;
}

VA(0x00577fc0, 0xdd)
t_combat_creature* t_battlefield::find_summoned_creature(t_spell spell, t_creature_type type, bool defender)
{
	t_combat_creature_list::iterator stop = m_creatures.end();
	t_combat_creature_list::iterator position = m_creatures.begin();
	t_spell                          other_spell = spell;

	if (spell == k_spell_illusionary_ally)
		other_spell = k_spell_clone;
	else if (spell == k_spell_clone)
		other_spell = k_spell_illusionary_ally;
	for (; position != stop; ++position)
	{
		t_combat_creature* creature = *position;

		if (creature->belongs_to_defender() != defender)
			continue;
		if (!creature->is_summoned())
			continue;
		if (!creature->is_active(spell) && !creature->is_active(other_spell))
			continue;
		if (creature->get_hero() != NULL)
			continue;
		if (creature->get_creature_type() == type)
			return creature;
	}
	return NULL;
}

// The versions of a saved combat, by what came with them.
static int const k_battlefield_version_with_cell_version = 3;
static int const k_battlefield_version_with_magic_dampener = 4;
static int const k_battlefield_version_with_object_version = 5;
static int const k_battlefield_version_with_sanctuary_limits = 6;
static int const k_battlefield_version = k_battlefield_version_with_sanctuary_limits;
static int const k_turns_without_sanctuary = 3; // for the side whose last sanctuary has ended

// The ground in a saved combat. Only the cells that the map has are there, one row after the other,
// each from get_row_start to get_row_end:
//
//     0         2        4                   8
//     +---------+--------+----+----+----+----+----+----
//     | version |  size  | te | su | fo | ng | te | ...
//     +---------+--------+----+----+----+----+----+----
//
// te terrain, su its subtype, fo forbidden, ng no grid: a byte each. Before version 3 of the
// combat there is no version of the cells, and the version 0 of them has no ng. The vertices come
// behind, as the size, two bytes, and the height of each, two bytes too. That size is again the
// one of the cells, one less than that of their own map.
static bool read_cell_map(std::streambuf& stream, t_isometric_map<t_battlefield_cell>& map, int file_version)
{
	t_map_point_2d position;
	unsigned short version;
	int            size;

	if (file_version >= k_battlefield_version_with_cell_version)
		version = get<unsigned short>(stream);
	else
		version = 0;
	size = get<short>(stream);
	map = t_isometric_map<t_battlefield_cell>(size, k_combat_tile_height, k_battlefield_size, t_battlefield_cell());
	for (position.row = 0; position.row < map.get_size(); position.row++)
	{
		position.column = map.get_row_start(position.row);

		t_battlefield_cell* cell = &map.get(position);
		int                 count = map.get_row_size(position.row);

		while (count-- != 0)
		{
			if (!cell->read(stream, version))
				return false;
			cell++;
		}
	}
	return true;
}

static bool read_vertex_map(std::streambuf& stream, t_isometric_vertex_map<t_battlefield_cell_vertex>& map)
{
	t_map_point_2d position;
	int            size = get<unsigned short>(stream);

	map = t_isometric_vertex_map<t_battlefield_cell_vertex>(size, k_combat_tile_height, k_battlefield_size,
	                                                        t_battlefield_cell_vertex());
	for (position.row = 0; position.row < map.get_size(); position.row++)
	{
		position.column = map.get_row_start(position.row);

		t_battlefield_cell_vertex* vertex = &map.get(position);
		int                        count = map.get_row_size(position.row);

		while (count-- != 0)
		{
			vertex->set_height(get<short>(stream));
			vertex++;
		}
	}
	return true;
}

// Reads a combat from a saved game. Version 1 brings the two flags about a checked retreat,
// version 2 the row where the inside of the castle ends (before that the first row outside
// less three), version 4 the bonuses of the magic dampener (before that asked from the
// armies), version 5 the two counters for ids and the version of the objects, and version 6
// the limits on Sanctuary. Without these a side that has a Sanctuary now may cast no new one
// for three turns from here, and the other side is free.
//
// Retail bug: nobody calls mark_gate here. If somebody stands in the open gate of a castle, its
// cells have lost their has_gate, which made the bridge count as grass. The moat costs a step no
// more than grass, but quicksand on the bridge slows creatures down from now on.
VA(0x005780a0, 0x9d3)
bool t_battlefield::read(std::streambuf& stream, t_combat_context* context)
{
	int            version = get<unsigned short>(stream);
	unsigned short object_version;
	long           count = 0;
	int            i;

	if (version < 0 || version > k_battlefield_version)
		return false;
	m_base_height = get<short>(stream);
	m_castle_level = t_town_image_level(get<signed char>(stream));
	m_castle_row = get<short>(stream);
	if (version < 2)
		m_castle_inside_row = m_castle_row - 3;
	else
		m_castle_inside_row = get<unsigned short>(stream);
	if (!read_cell_map(stream, m_cell_map, version))
		return false;
	if (!read_vertex_map(stream, m_cell_vertex_map))
		return false;
	m_cursor_mode = t_combat_cursor_mode(get<signed char>(stream));
	m_data_cache.new_action();
	m_data_cache.clear_paths();
	m_is_sea_battle = get<signed char>(stream) != 0;
	m_is_town_battle = context->get_town() != NULL;
	m_last_side_is_defender = get<signed char>(stream) != 0;
	::read(stream, m_morale_changes, sizeof(m_morale_changes));
	if (version >= 1)
		::read(stream, m_retreat_checked, sizeof(m_retreat_checked));
	else
		memset(m_retreat_checked, 0, sizeof(m_retreat_checked));
	if (version < k_battlefield_version_with_object_version)
	{
		get<long>(stream);
		m_next_battlefield_id = 1;
		m_next_stationary_object_id = 1;
		object_version = 0;
	}
	else
	{
		m_next_battlefield_id = get<unsigned long>(stream);
		m_next_stationary_object_id = get<unsigned long>(stream);
		object_version = get<unsigned short>(stream);
	}

	t_combat_reader reader(*this, stream, object_version);

	m_objects.clear();
	count = get<long>(stream);
	while (count-- != 0)
	{
		t_abstract_combat_object* object = reader.read_abstract_object();

		if (object == NULL)
			return false;
		object->place_during_read(*this);
	}
	m_acting_creature = reader.read_creature();
	count = get<unsigned long>(stream);
	while (count-- != 0)
	{
		t_attackable_obstacle* obstacle = reader.read_attackable_obstacle();

		m_attackable_obstacles.push_back(obstacle);
	}
	m_gate = reader.read_gate();
	::read(stream, m_original_hits, sizeof(m_original_hits));
	assert(m_animation_count == 0);
	count = get<long>(stream);
	while (count-- != 0)
	{
		t_combat_creature* creature = reader.read_creature();

		m_selected_creatures.push_back(creature);
	}
	m_state = k_combat_state_none;
	m_turn = get<unsigned long>(stream);
	count = get<long>(stream);
	m_castle_objects.clear();
	while (count-- != 0)
	{
		t_stationary_combat_object* object = reader.read_stationary_object();

		m_castle_objects.push_back(object);
	}
	if (version < k_battlefield_version_with_magic_dampener)
	{
		for (i = 0; i < k_combat_side_count; i++)
			m_magic_dampener_bonus[i] = m_armies[i]->get_magic_dampener_bonus();
	}
	else
	{
		for (i = 0; i < k_combat_side_count; i++)
			m_magic_dampener_bonus[i] = get<unsigned char>(stream);
	}
	if (version < k_battlefield_version_with_sanctuary_limits)
	{
		bool                             has_sanctuary[k_combat_side_count];
		t_combat_creature_list::iterator position;

		memset(has_sanctuary, 0, sizeof(has_sanctuary));
		for (position = m_creatures.begin(); position != m_creatures.end(); ++position)
		{
			if ((*position)->is_active(k_spell_sanctuary))
				has_sanctuary[(*position)->belongs_to_defender()] = true;
		}
		for (i = 0; i < k_combat_side_count; i++)
		{
			if (has_sanctuary[i])
			{
				m_sanctuary_turns[i] = m_turn + k_turns_without_sanctuary;
				m_sanctuary_speeds[i] = INT_MAX;
			}
			else
			{
				m_sanctuary_turns[i] = -1;
				m_sanctuary_speeds[i] = 0;
			}
		}
	}
	else
	{
		for (i = 0; i < k_combat_side_count; i++)
		{
			m_sanctuary_speeds[i] = get<int>(stream);
			m_sanctuary_turns[i] = get<int>(stream);
		}
	}
	return true;
}

static bool write_cell_map(std::streambuf& stream, t_isometric_map<t_battlefield_cell> const& map)
{
	t_map_point_2d position;

	put<short>(stream, t_battlefield_cell::get_version());
	put<short>(stream, map.get_size());
	for (position.row = 0; position.row < map.get_size(); position.row++)
	{
		position.column = map.get_row_start(position.row);

		t_battlefield_cell const* cell = &map.get(position);
		int                       count = map.get_row_size(position.row);

		while (count-- != 0)
		{
			if (!cell->write(stream))
				return false;
			cell++;
		}
	}
	return true;
}

static bool write_vertex_map(std::streambuf& stream, t_isometric_vertex_map<t_battlefield_cell_vertex> const& map)
{
	t_map_point_2d position;

	put<short>(stream, map.get_size() - 1);
	for (position.row = 0; position.row < map.get_size(); position.row++)
	{
		position.column = map.get_row_start(position.row);

		t_battlefield_cell_vertex const* vertex = &map.get(position);
		int                              count = map.get_row_size(position.row);

		while (count-- != 0)
		{
			put<short>(stream, vertex->get_height());
			vertex++;
		}
	}
	return true;
}

// Retail bug: m_used_town_gate and m_escaped_creatures are not saved. If a combat is saved while
// the summoned creatures of a side that has left by Town Gate still fight, then after loading that
// side is simply beaten when they die: the heroes who had escaped become prisoners, their
// artifacts go to the winner, and the creatures keep the numbers from before the combat.
VA(0x00578f20, 0x74a)
bool t_battlefield::write(std::streambuf& stream) const
{
	t_combat_writer writer(*this, stream);
	int             i;

	put<unsigned short>(stream, k_battlefield_version);
	put<short>(stream, m_base_height);
	put<signed char>(stream, m_castle_level);
	put<short>(stream, m_castle_row);
	put<unsigned short>(stream, m_castle_inside_row);
	if (!write_cell_map(stream, m_cell_map))
		return false;
	else if (!write_vertex_map(stream, m_cell_vertex_map))
		return false;
	put<signed char>(stream, m_cursor_mode);
	put<signed char>(stream, m_is_sea_battle);
	put<signed char>(stream, m_last_side_is_defender);
	::write(stream, m_morale_changes, sizeof(m_morale_changes));
	::write(stream, m_retreat_checked, sizeof(m_retreat_checked));
	put(stream, m_next_battlefield_id);
	put(stream, m_next_stationary_object_id);
	put<unsigned short>(stream, t_abstract_combat_object::get_version());

	t_combat_object_list::const_iterator object;
	t_combat_object_list::const_iterator stop;

	stop = m_objects.end();

	long count = m_objects.size();

	for (object = m_objects.begin(); object != stop; ++object)
	{
		if ((*object)->get_object_type() == k_combat_object_unsaved)
			count--;
	}
	put<long>(stream, count);
	for (object = m_objects.begin(); object != stop; ++object)
	{
		if ((*object)->get_object_type() != k_combat_object_unsaved)
			writer.write(*object);
	}
	writer.write(m_acting_creature);

	std::list<t_counted_ptr<t_attackable_obstacle> >::const_iterator obstacle = m_attackable_obstacles.begin();

	put<unsigned long>(stream, m_attackable_obstacles.size());
	for (; obstacle != m_attackable_obstacles.end(); ++obstacle)
		writer.write(*obstacle);
	writer.write(m_gate);
	::write(stream, m_original_hits, sizeof(m_original_hits));
	assert(m_animation_count == 0);

	t_combat_creature_list::const_iterator creature = m_selected_creatures.begin();

	put<unsigned long>(stream, m_selected_creatures.size());
	for (; creature != m_selected_creatures.end(); ++creature)
		writer.write(*creature);
	assert(m_state == k_combat_state_player_turn);
	put<unsigned long>(stream, m_turn);
	put<unsigned long>(stream, m_castle_objects.size());

	t_stationary_combat_object_list::const_iterator stationary_object;

	for (stationary_object = m_castle_objects.begin(); stationary_object != m_castle_objects.end(); ++stationary_object)
		writer.write(*stationary_object);
	for (i = 0; i < k_combat_side_count; i++)
		put<unsigned char>(stream, m_magic_dampener_bonus[i]);
	for (i = 0; i < k_combat_side_count; i++)
	{
		put<int>(stream, m_sanctuary_speeds[i]);
		put<int>(stream, m_sanctuary_turns[i]);
	}
	return true;
}

VA(0x00579770, 0xe)
bool t_battlefield::get_acting_side() const
{
	return m_acting_creature->get_controller();
}

// The hero with the best charm or diplomacy.
VA(0x005797e0, 0xdd)
static t_hero const* get_charm(t_battlefield& battlefield, bool defender, t_skill& skill)
{
	t_combat_creature_list::const_iterator stop = battlefield.creatures_end();
	t_combat_creature_list::const_iterator position = battlefield.creatures_begin();
	t_hero const*                          result = NULL;

	skill.mastery = k_mastery_none;
	for (; position != stop; ++position)
	{
		t_combat_creature* creature = *position;

		if (creature->get_number() == 0 || creature->is_summoned())
			continue;
		if (creature->belongs_to_defender() != defender)
			continue;

		t_hero* hero = creature->get_hero();

		if (hero == NULL)
			continue;
		if (hero->get_skill(k_skill_charm) > skill.mastery)
		{
			skill.mastery = hero->get_skill(k_skill_charm);
			skill.type = k_skill_charm;
			result = hero;
		}
		if (hero->get_skill(k_skill_diplomacy) > skill.mastery)
		{
			skill.mastery = hero->get_skill(k_skill_diplomacy);
			skill.type = k_skill_diplomacy;
			result = hero;
		}
	}
	return result;
}

VA(0x00579780, 0x54)
bool t_battlefield::can_force_surrender(bool defender, t_hero const*& hero, t_skill& skill)
{
	t_skill enemy_skill;

	hero = get_charm(*this, defender, skill);
	get_charm(*this, !defender, enemy_skill);
	return enemy_skill.mastery < skill.mastery;
}

VA(0x005798c0, 0x161)
int t_battlefield::calculate_surrender_cost(bool defender) const
{
	int                                    cost = 0;
	t_skill_mastery                        charm = k_mastery_none;
	t_skill_mastery                        diplomacy = k_mastery_none;
	t_combat_creature_list::const_iterator stop = m_creatures.end();
	t_combat_creature_list::const_iterator position = m_creatures.begin();

	for (; position != stop; ++position)
	{
		t_combat_creature* creature = *position;

		if (creature->is_summoned())
			continue;
		if (creature->get_number() == 0 && creature->get_hero() == NULL)
			continue;
		if (creature->belongs_to_defender() != defender)
			continue;

		t_hero const* hero = creature->get_hero();

		if (hero == NULL)
		{
			t_creature_stack*        stack = creature->get_creature_stack();
			t_creature_traits const& traits = stack->get_creature()->get_traits();

			cost += creature->get_number() * traits.cost[k_gold];
		}
		else
		{
			cost += hero->get_resurrection_cost();
			if (hero->get_skill(k_skill_charm) > charm)
				charm = hero->get_skill(k_skill_charm);
			if (hero->get_skill(k_skill_diplomacy) > diplomacy)
				diplomacy = hero->get_skill(k_skill_diplomacy);
		}
	}

	float percentage = get_charm_surrender_percentage(charm);

	if (percentage > get_diplomacy_surrender_percentage(diplomacy))
		percentage = get_diplomacy_surrender_percentage(diplomacy);
	cost = cost * percentage / 100.0;
	return cost;
}

VA(0x00579a30, 0x82)
void t_battlefield::surrender()
{
	bool defender = get_acting_side();
	int  cost = calculate_surrender_cost(defender);

	get_player(defender)->spend(k_gold, cost);
	get_player(!defender)->gain(k_gold, cost);
	if (defender)
		m_combat_window->force_combat_termination(k_combat_result_defender_surrendered);
	else
		m_combat_window->force_combat_termination(k_combat_result_attacker_surrendered);
}

DATA_AT(0x00aa0ea8)
static t_external_string const k_text_shackles_prevent_retreat("shackles_prevent_retreat.misc");

VA(0x00579bd0, 0x15a)
bool t_battlefield::shackles_of_war_present(std::string* text) const
{
	t_combat_creature_list::const_iterator position = m_creatures.begin();
	t_combat_creature_list::const_iterator stop = m_creatures.end();

	for (; position != stop; ++position)
	{
		t_combat_creature* creature = *position;

		if (creature->get_number() == 0)
			continue;

		t_hero const*     hero = creature->get_hero();
		t_artifact const* artifact;

		if (hero == NULL)
			continue;
		if (has_shackles_of_war(*hero, artifact))
		{
			if (text != NULL)
			{
				t_hero_keyword_replacer replacer;

				replacer.add_hero(hero);
				replacer.add_artifact(*artifact);
				*text = replacer(k_text_shackles_prevent_retreat);
			}
			return true;
		}
	}
	return false;
}

DATA_AT(0x00aa0e90)
static t_external_string const k_no_town_after_retreat("no_town_after_retreat.combat");
DATA_AT(0x00aa0e78)
static t_external_string const k_text_no_retreat_from_town("no_retreat_from_town.combat");
DATA_AT(0x00aa0e60)
static t_external_string const k_town_blocked_by_enemy_retreat("town_blocked_by_enemy_retreat.combat");
DATA_AT(0x00aa0e48)
static t_external_string const k_town_blocked_retreat("town_blocked_retreat.combat");
DATA_AT(0x00aa0e30)
static t_external_string const k_wish_to_retreat("wish_to_retreat.combat");
DATA_AT(0x00aa0e18)
static t_external_string const k_text_concede("concede.combat"); // Dead in retail (never read)
DATA_AT(0x00aa0e00)
static t_external_string const k_text_no_heroes("no_heroes.misc");
DATA_AT(0x00aa0de8)
static t_external_string const k_text_town_too_close("town_too_close.combat");

// Whether the side may retreat, with the question to ask or the reason why not in `text`.
// What the adventure map decided before the combat comes first. Where that allows it, the
// Shackles of War on any living hero of either side forbid it, and so does a side without a
// living hero. An empty text means that there is nothing to say.
VA(0x0057a5b0, 0x5dc)
bool t_battlefield::can_retreat(bool defender, std::string* text) const
{
	t_escape_status status = m_escape_data->retreat_status[defender];

	if (status == k_escape_possible)
	{
		if (shackles_of_war_present(text))
			return false;

		t_combat_creature_list::const_iterator position;
		t_combat_creature_list::const_iterator stop = m_creatures.end();

		for (position = m_creatures.begin(); position != stop; ++position)
		{
			t_combat_creature* creature = *position;

			if (creature->get_number() == 0)
				continue;
			if (creature->belongs_to_defender() != defender)
				continue;
			if (creature->get_hero() != NULL)
				break;
		}
		if (position == stop)
		{
			if (text != NULL)
				*text = k_text_no_heroes;
			return false;
		}
		if (text != NULL)
			*text = replace_keywords(k_wish_to_retreat, "%town_name", m_escape_data->town_names[defender + k_town_for_retreat]);
		return true;
	}
	if (text != NULL)
	{
		switch (status)
		{
		case k_escape_not_available:
			*text = "";
			break;
		case k_escape_object_prevents:
		{
			t_qualified_adv_object_type object_type = m_escape_data->object_type;

			*text = replace_keywords(get_string(object_type, "retreat_override"), "%object_name", get_string(object_type, "name"));
			break;
		}
		case k_escape_from_town_or_to_neutral:
			*text = k_text_no_retreat_from_town;
			break;
		case k_escape_town_blocked:
			*text = k_town_blocked_retreat;
			break;
		case k_escape_town_blocked_by_enemy:
			*text = k_town_blocked_by_enemy_retreat;
			break;
		case k_escape_town_too_close:
			*text = k_text_town_too_close;
			break;
		case k_escape_no_town:
			*text = k_no_town_after_retreat;
			break;
		default:
			*text = "";
			break;
		}
	}
	return false;
}

DATA_AT(0x00aa0dd0)
static t_external_string const k_no_surrender_to_neutral("no_surrender_to_neutral.misc");
DATA_AT(0x00aa0db8)
static t_external_string const k_no_town_after_surrender("no_town_after_surrender.combat");
DATA_AT(0x00aa0da0)
static t_external_string const k_town_blocked_by_enemy_surrender("town_blocked_by_enemy_surrender.combat");
DATA_AT(0x00aa0d88)
static t_external_string const k_town_blocked_surrender("town_blocked_surrender.combat");
DATA_AT(0x00aa0d70)
static t_external_string const k_wish_to_surrender("wish_to_surrender.combat");
DATA_AT(0x00aa0d58)
static t_external_string const k_text_insufficient_gold("insufficient_gold.combat");

// Whether the side may surrender, with the question to ask or the reason why not in `text`.
// What the adventure map decided before the combat comes first. Where that allows it, the
// Shackles of War on any living hero of either side forbid it, and so does a price above the
// gold of the player. Unlike a retreat it needs no living hero.
VA(0x0057b1f0, 0x5f4)
bool t_battlefield::can_surrender(bool defender, std::string* text) const
{
	t_escape_status status = m_escape_data->surrender_status[defender];

	if (status == k_escape_possible)
	{
		if (shackles_of_war_present(text))
			return false;

		int cost = calculate_surrender_cost(defender);

		if (cost > m_escape_data->gold[defender])
		{
			if (text != NULL)
				*text = k_text_insufficient_gold;
			return false;
		}
		if (text != NULL)
		{
			std::string cost_text = format_string("%i", cost);

			*text = replace_keywords(k_wish_to_surrender, "%surrender_cost", cost_text, "%town_name",
			                         m_escape_data->town_names[defender + k_town_for_surrender]);
		}
		return true;
	}
	if (text != NULL)
	{
		switch (status)
		{
		case k_escape_not_available:
			*text = "";
			break;
		case k_escape_object_prevents:
		{
			t_qualified_adv_object_type object_type = m_escape_data->object_type;

			*text = replace_keywords(get_string(object_type, "surrender_override"), "%object_name", get_string(object_type, "name"));
			break;
		}
		case k_escape_from_town_or_to_neutral:
			*text = k_no_surrender_to_neutral;
			break;
		case k_escape_town_blocked:
			*text = k_town_blocked_surrender;
			break;
		case k_escape_town_blocked_by_enemy:
			*text = k_town_blocked_by_enemy_surrender;
			break;
		case k_escape_town_too_close:
			*text = k_text_town_too_close;
			break;
		case k_escape_no_town:
			*text = k_no_town_after_surrender;
			break;
		default:
			*text = "";
			break;
		}
	}
	return false;
}

VA(0x0057b7f0, 0x21)
bool t_battlefield::is_in_castle(t_map_point_2d const& position) const
{
	if (m_castle_level == k_town_image_village)
		return false;
	return position.row < m_castle_inside_row;
}

VA(0x0057b820, 0x83)
int t_battlefield::get_wall_thickness() const
{
	t_stationary_combat_object_list::const_iterator position = m_castle_objects.begin();
	t_stationary_combat_object_list::const_iterator stop = m_castle_objects.end();
	bool                                            is_found = false;
	int                                             result;

	for (; position != stop; ++position)
	{
		t_stationary_combat_object* object = *position;

		if (object->get_obstacle_type() != k_obstacle_castle_wall)
			continue;

		t_compound_object* compound_object = object->get_compound_object();
		int                thickness
			= compound_object != NULL ? compound_object->get_cell_rect().height() : object->get_cell_rect().height();

		if (!is_found || thickness <= result)
		{
			is_found = true;
			result = thickness;
		}
	}
	return result;
}

VA(0x0057b8b0, 0xb4)
void t_battlefield::remove_gate(t_stationary_combat_object* gate)
{
	t_counted_ptr<t_stationary_combat_object> counted_gate = gate;

	m_castle_objects.remove(counted_gate);
}

VA(0x0057b970, 0xba)
void t_battlefield::add_gate(t_stationary_combat_object* gate)
{
	m_castle_objects.push_back(gate);
}

// Whoever strikes down from the wall does so many times the damage, whoever strikes up so many
// times less. One for each level of the castle.
DATA_AT(0x0097cb68)
static double const k_castle_wall_bonuses[] = { 1.0, 1.25, 1.5, 2.0 };

VA(0x0057ba30, 0xb)
double t_battlefield::get_castle_wall_bonus() const
{
	int level = get_castle_level();

	return k_castle_wall_bonuses[level];
}

VA(0x0057ba40, 0x41)
t_difficulty t_battlefield::get_difficulty() const
{
	t_combat_context* context = m_combat_window->get_context();
	t_adventure_map*  map = context->get_adventure_map();

	return map->get_player_difficulty();
}

VA(0x0057ba90, 0x43)
void t_battlefield::hide_movement_shading()
{
	if (m_movement_shader != NULL)
		m_movement_shader->clear(*this);
	m_shading_creature = NULL;
	m_movement_shading_callback.stop();
}

// Shows the places that the creature reaches in one turn.
VA(0x0057bae0, 0x304)
void t_battlefield::show_movement_shading(t_combat_creature* creature)
{
	if (m_movement_shader == NULL)
	{
		m_movement_shader = new t_combat_area_shader(this);
		place_object(m_movement_shader.get(), t_map_point_3d(0, 0, 0));
	}
	m_shading_creature = creature;

	t_combat_path_finder&    path_finder = creature->get_path_finder(false);
	int                      size = m_cell_map.get_size();
	t_combat_area_shader_map map(size);
	unsigned char            color = map.add_color(convert_to_16_bit(50, 50, 200));
	t_map_point_2d           position;

	for (position.row = 0; position.row < size; position.row++)
	{
		for (position.column = 0; position.column < size; position.column++)
		{
			if (!is_valid(position))
				continue;

			t_combat_path_data const& data = path_finder.get_data(position);

			if (data.can_land)
			{
				t_map_point_2d            landing_point = data.landing_point;
				t_combat_path_data const& landing_data = path_finder.get_data(landing_point);

				if (landing_data.cost > 0 && get_turns_to_reach(creature, landing_point) == 1)
					map.set(position, color);
			}
		}
	}
	m_movement_shader->set_area(map, *this);
	m_movement_shading_callback.stop();
}

VA(0x0057bec0, 0xe)
t_combat_creature* t_battlefield::get_movement_shading_creature() const
{
	if (m_shading_creature != NULL)
		return m_shading_creature;
	return m_acting_creature;
}

VA(0x0057bed0, 0x62)
void t_battlefield::update_movement_shading()
{
	if (get_show_combat_movement_shading() && m_state == k_combat_state_player_turn)
		show_movement_shading(m_acting_creature);
	else
		hide_movement_shading();
}

// When the last Sanctuary of a side has ended, the side cannot cast it again for three turns. The
// moment is kept as the turn and, within it, the speed of the creature that acted then.
VA(0x0057bf40, 0x32)
void t_battlefield::sanctuary_cast(bool defender)
{
	m_sanctuary_turns[defender] = m_turn + (k_sanctuary_turns + k_turns_without_sanctuary);
	m_sanctuary_speeds[defender] = m_acting_creature->get_adjusted_speed();
}

VA(0x0057bf80, 0xa0)
void t_battlefield::sanctuary_ended(bool defender)
{
	t_combat_creature_list::iterator position;

	for (position = m_creatures.begin(); position != m_creatures.end(); ++position)
	{
		if ((*position)->get_controller() == defender && (*position)->is_active(k_spell_sanctuary))
			return;
	}

	int turn = m_turn + k_turns_without_sanctuary;
	int speed = m_acting_creature->get_adjusted_speed();

	if (turn < m_sanctuary_turns[defender] || (turn == m_sanctuary_turns[defender] && speed > m_sanctuary_speeds[defender]))
	{
		m_sanctuary_turns[defender] = turn;
		m_sanctuary_speeds[defender] = speed;
	}
}

VA(0x0057c020, 0x43)
bool t_battlefield::is_sanctuary_blocked(bool defender) const
{
	return m_turn < m_sanctuary_turns[defender]
	       || (m_turn == m_sanctuary_turns[defender] && m_sanctuary_speeds[defender] < m_acting_creature->get_adjusted_speed());
}
