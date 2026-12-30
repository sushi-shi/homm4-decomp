// The window in which a combat takes place: it makes the battlefield out of the adventure map
// around the combat, places the two armies, has the buttons and displays, and exchanges the actions
// with the other player of a network game.
#include "precompiled.h"

#include "combat_window.h"

#include <algorithm>
#include <list>
#include <string>
#include <vector>

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "adventure_sounds.h"
#include "army.h"
#include "army_dialog_base.h"
#include "army_info_window.h"
#include "artifact_effect_visitor.h"
#include "artifact_props.h"
#include "basic_dialog.h"
#include "battlefield_preset_map_cache.h"
#include "battlefield_terrain_map.h"
#include "battlefield_window.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "chat_window.h"
#include "cheat_commands.h"
#include "combat_actor_model_cache.h"
#include "combat_ai.h"
#include "combat_creature.h"
#include "combat_creature_icon.h"
#include "combat_escape_data.h"
#include "combat_random_number_generator.h"
#include "combat_side.h"
#include "combat_spell.h"
#include "combat_spell_registration.h"
#include "combat_start_position.h"
#include "combat_target.h"
#include "combat_termination_listener.h"
#include "creature.h"
#include "creature_array.h"
#include "creature_traits.h"
#include "dialog_cheat.h"
#include "dialog_combat_options.h"
#include "direction.h"
#include "elements_of.h"
#include "enum_operators.h"
#include "external_string.h"
#include "flag_guard.h"
#include "format_string.h"
#include "game_application.h"
#include "handler.h"
#include "hero.h"
#include "interface_help.h"
#include "key_code.h"
#include "main_menu.h"
#include "main_window.h"
#include "map_rect_2d.h"
#include "memory_window.h"
#include "menu_commands.h"
#include "music.h"
#include "network_manager.h"
#include "network_message.h"
#include "options.h"
#include "player.h"
#include "random.h"
#include "saved_combat.h"
#include "screen_resolution.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_cache.h"
#include "sound_configurations.h"
#include "spell_icon_window.h"
#include "spell_properties.h"
#include "standard_fonts.h"
#include "streambuf_map_point_2d.h"
#include "streambuf_operators.h"
#include "terrain_subtype.h"
#include "text_window.h"
#include "toggle_button.h"

#include "debug_message.h"

namespace
{
	t_external_string const k_hot_key_cast_spell_combat("cast_spell_combat.hot_keys");
	t_external_string const k_hot_key_defend("defend.hot_keys");
	t_external_string const k_hot_key_wait("wait.hot_keys");
	t_external_string const k_hot_key_auto_combat("auto_combat.hot_keys");
	t_external_string const k_hot_key_combat_options("combat_options.hot_keys");
	t_external_string const k_hot_key_retreat("retreat.hot_keys");
	t_external_string const k_hot_key_surrender("surrender.hot_keys");
	t_external_string const k_hot_key_combat_grid_toggle("combat_grid_toggle.hot_keys");

	t_counted_ptr<t_dialog_cheat> g_cheats_window;
}

// The places in which an army of the computer puts its stacks, best first: those that fight at the
// front, and those that shoot or cast spells.
//
//     the places     fighters: 1 is      shooters
//                    the best place
//      0 2 4 6           3 1 2 4         6 4 5 7     the front row
//       1 3 5             6 5 7           2 1 3      the back row
static i32 const k_arrange_order[2][t_creature_array::k_size] = {{2, 4, 0, 6, 3, 1, 5}, {3, 1, 5, 2, 4, 0, 6}};

namespace
{
	enum t_combat_type
	{
		k_combat_lower_ship, // the ship of the attacker
		k_combat_upper_ship,
		k_combat_single_ship, // the other side stands on land
		k_combat_normal_bridge,
		k_combat_evil_bridge
	};

	struct t_terrain_texture
	{
		t_terrain_type terrain;
		i32            preferred; // of most cells
		i32            alternate; // strewn over some of the cells
	};
}

static t_terrain_texture const k_terrain_textures[] = {
	{k_terrain_grass, k_grass_lush, k_grass_dry},
	{k_terrain_rough, k_rough_rocky, k_rough_rocky},
	{k_terrain_swamp, k_swamp_shallow, k_swamp_deep},
	{k_terrain_volcanic, k_volcanic_hot, k_volcanic_hot},
	{k_terrain_snow, k_snow_plain, k_snow_ice},
	{k_terrain_sand, k_sand_beach, k_sand_beach},
	{k_terrain_dirt, k_dirt_plain, k_dirt_mossy},
	{k_terrain_subterranean, k_subterranean_dirt, k_subterranean_rock}};

u32 const k_terrain_texture_count = ELEMENTS_OF(k_terrain_textures);

namespace
{
	std::string create_ship_resource_name(t_combat_type type, t_town_type town)
	{
		std::string result;

		switch (town)
		{
			case k_town_life:
				result += "Life.";
				break;
			case k_town_order:
				result += "Order.";
				break;
			case k_town_death:
				result += "Death.";
				break;
			case k_town_chaos:
				result += "Chaos.";
				break;
			case k_town_nature:
				result += "Nature.";
				break;
			case k_town_might:
				result += "Might.";
				break;
			default: // no ship is neutral; the files for one have the name "neutral", spelled right
				result += "netural.";
				break;
		}
		switch (type)
		{
			case k_combat_lower_ship:
				result += "lower";
				break;
			case k_combat_upper_ship:
				result += "upper";
				break;
			case k_combat_single_ship:
				result += "single";
				break;
			default:
				result += "single";
				break;
		}
		return result;
	}

	std::string create_bridge_resource_name(t_combat_type type)
	{
		std::string result;

		result += "Bridge.";
		switch (type)
		{
			case k_combat_normal_bridge:
				result += "normal.single";
				break;
			case k_combat_evil_bridge:
				result += "evil.single";
				break;
			default:
				result += "normal.single";
				break;
		}
		return result;
	}

	t_battlefield_preset_map_cache const k_life_lower_ship(create_ship_resource_name(k_combat_lower_ship, k_town_life));
	t_battlefield_preset_map_cache const k_order_lower_ship(create_ship_resource_name(k_combat_lower_ship, k_town_order));
	t_battlefield_preset_map_cache const k_death_lower_ship(create_ship_resource_name(k_combat_lower_ship, k_town_death));
	t_battlefield_preset_map_cache const k_chaos_lower_ship(create_ship_resource_name(k_combat_lower_ship, k_town_chaos));
	t_battlefield_preset_map_cache const k_nature_lower_ship(create_ship_resource_name(k_combat_lower_ship, k_town_nature));
	t_battlefield_preset_map_cache const k_might_lower_ship(create_ship_resource_name(k_combat_lower_ship, k_town_might));

	t_battlefield_preset_map_cache const k_life_upper_ship(create_ship_resource_name(k_combat_upper_ship, k_town_life));
	t_battlefield_preset_map_cache const k_order_upper_ship(create_ship_resource_name(k_combat_upper_ship, k_town_order));
	t_battlefield_preset_map_cache const k_death_upper_ship(create_ship_resource_name(k_combat_upper_ship, k_town_death));
	t_battlefield_preset_map_cache const k_chaos_upper_ship(create_ship_resource_name(k_combat_upper_ship, k_town_chaos));
	t_battlefield_preset_map_cache const k_nature_upper_ship(create_ship_resource_name(k_combat_upper_ship, k_town_nature));
	t_battlefield_preset_map_cache const k_might_upper_ship(create_ship_resource_name(k_combat_upper_ship, k_town_might));

	t_battlefield_preset_map_cache const k_life_single_ship(create_ship_resource_name(k_combat_single_ship, k_town_life));
	t_battlefield_preset_map_cache const k_order_single_ship(create_ship_resource_name(k_combat_single_ship, k_town_order));
	t_battlefield_preset_map_cache const k_death_single_ship(create_ship_resource_name(k_combat_single_ship, k_town_death));
	t_battlefield_preset_map_cache const k_chaos_single_ship(create_ship_resource_name(k_combat_single_ship, k_town_chaos));
	t_battlefield_preset_map_cache const k_nature_single_ship(create_ship_resource_name(k_combat_single_ship, k_town_nature));
	t_battlefield_preset_map_cache const k_might_single_ship(create_ship_resource_name(k_combat_single_ship, k_town_might));

	t_battlefield_preset_map_cache const k_normal_bridge(create_bridge_resource_name(k_combat_normal_bridge));
	t_battlefield_preset_map_cache const k_evil_bridge(create_bridge_resource_name(k_combat_evil_bridge));
}

// Makes the battlefield, as soon as its terrain is known.
class t_battlefield_creator
{
public:
	virtual ~t_battlefield_creator()
	{
	}

	virtual t_counted_ptr<t_battlefield> create(t_screen_point const& view_size, t_battlefield_terrain_map& map,
                                             std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > const& preset_maps,
                                             bool is_sea_battle, i32 seed) = 0;
};

namespace
{
	class t_normal_battlefield_creator : public t_battlefield_creator
	{
	public:
		t_normal_battlefield_creator(t_combat_window* window, t_combat_context* context, t_combat_escape_data const* escape_data);
		virtual ~t_normal_battlefield_creator();

		virtual t_counted_ptr<t_battlefield> create(t_screen_point const& view_size, t_battlefield_terrain_map& map,
                                              std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > const& preset_maps,
                                              bool is_sea_battle, i32 seed);

	private:
		t_combat_window*            m_window;
		t_combat_context*           m_context;
		t_combat_escape_data const* m_escape_data;
	};

	// For the defender in a network game: what the attacker's computer knows has come in a message.
	class t_remote_battlefield_creator : public t_battlefield_creator
	{
	public:
		t_remote_battlefield_creator(t_combat_window* window, t_combat_context* context, i32 const* dampener_bonuses,
                               t_combat_escape_data const* escape_data, t_town_image_level castle_level,
                               t_town_type town_type, bool is_garrison);
		virtual ~t_remote_battlefield_creator();

		virtual t_counted_ptr<t_battlefield> create(t_screen_point const& view_size, t_battlefield_terrain_map& map,
                                              std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > const& preset_maps,
                                              bool is_sea_battle, i32 seed);

	private:
		t_combat_context*           m_context;
		t_combat_window*            m_window;
		bool                        m_is_garrison;
		i32                         m_dampener_bonuses[k_combat_side_count];
		t_combat_escape_data const* m_escape_data;
		t_town_type                 m_town_type;
		t_town_image_level          m_castle_level;
	};

	t_normal_battlefield_creator::t_normal_battlefield_creator(t_combat_window* window, t_combat_context* context,
                                                            t_combat_escape_data const* escape_data)
		: m_window(window), m_context(context), m_escape_data(escape_data)
	{
	}

	t_normal_battlefield_creator::~t_normal_battlefield_creator()
	{
	}

	t_counted_ptr<t_battlefield> t_normal_battlefield_creator::create(
		t_screen_point const& view_size, t_battlefield_terrain_map& map,
		std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > const& preset_maps, bool is_sea_battle, i32 seed)
	{
		return new t_battlefield(*m_context, view_size, map, m_window, preset_maps, is_sea_battle, m_escape_data, seed);
	}

	t_remote_battlefield_creator::t_remote_battlefield_creator(t_combat_window* window, t_combat_context* context,
                                                            i32 const* dampener_bonuses,
                                                            t_combat_escape_data const* escape_data,
                                                            t_town_image_level castle_level, t_town_type town_type,
                                                            bool is_garrison)
		: m_context(context), m_window(window), m_is_garrison(is_garrison), m_escape_data(escape_data),
		  m_town_type(town_type), m_castle_level(castle_level)
	{
		for (i32 i = 0; i < k_combat_side_count; i++)
			m_dampener_bonuses[i] = dampener_bonuses[i];
	}

	t_remote_battlefield_creator::~t_remote_battlefield_creator()
	{
	}

	t_counted_ptr<t_battlefield> t_remote_battlefield_creator::create(
		t_screen_point const& view_size, t_battlefield_terrain_map& map,
		std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > const& preset_maps, bool is_sea_battle, i32 seed)
	{
		return new t_battlefield(*m_context, view_size, map, m_window, preset_maps, is_sea_battle, m_dampener_bonuses,
                           m_escape_data, m_castle_level, m_town_type, m_is_garrison, seed);
	}
}

static t_external_string const k_text_wait_for_surrender_answer("wait_for_surrender_answer.combat");
static t_external_string const k_text_surrender_refused("surrender_refused.combat");

namespace
{
	// Waits for the other player to accept or to refuse the surrender.
	class t_surrender_request_listener : public t_network_message_processor
	{
	public:
		t_surrender_request_listener(u32 player_id)
			: m_is_answered(false), m_player_id(player_id)
		{
			get_network_manager()->add_message_processor(this);
		}
		~t_surrender_request_listener();

		virtual bool process_message(t_counted_ptr<t_network_message> message);

		bool is_accepted() const
		{
			return m_is_accepted;
		}
		void wait_for_answer()
		{
			if (!m_is_answered)
			{
				m_dialog = new t_basic_dialog(NULL);
				m_dialog->set_text(k_text_wait_for_surrender_answer);
				m_dialog->open();
				m_dialog->run_modal();
			}
		}

	private:
		bool                          m_is_accepted;
		bool                          m_is_answered;
		u32                 m_player_id;
		t_counted_ptr<t_basic_dialog> m_dialog;
	};

	t_surrender_request_listener::~t_surrender_request_listener()
	{
		get_network_manager()->remove_message_processor(this);
		if (m_dialog != NULL && m_dialog->is_open())
			m_dialog->close();
	}

	bool t_surrender_request_listener::process_message(t_counted_ptr<t_network_message> message)
	{
		switch (message->get_type())
		{
			case k_message_surrender_answer:
				m_is_accepted = get<bool>(*message);
				m_is_answered = true;
				if (m_dialog->is_open())
					m_dialog->close();
				return true;
			case k_message_player_left:
				if (get<u32>(*message) == m_player_id)
				{
					m_is_accepted = true;
					m_is_answered = true;
					if (m_dialog->is_open())
						m_dialog->close();
				}
				return false;
		}
		return false;
	}
}

t_cached_ptr<t_battlefield_preset_map_in_game> get_battlefield_preset_map_resource_attacker(t_town_type town)
{
	t_cached_ptr<t_battlefield_preset_map_in_game> result;

	switch (town)
	{
		case k_town_life:
			result = k_life_lower_ship.get();
			break;
		case k_town_order:
			result = k_order_lower_ship.get();
			break;
		case k_town_death:
			result = k_death_lower_ship.get();
			break;
		case k_town_chaos:
			result = k_chaos_lower_ship.get();
			break;
		case k_town_nature:
			result = k_nature_lower_ship.get();
			break;
		case k_town_might:
			result = k_might_lower_ship.get();
			break;
	}
	return result;
}

t_cached_ptr<t_battlefield_preset_map_in_game> get_battlefield_preset_map_resource_defender(t_town_type town)
{
	t_cached_ptr<t_battlefield_preset_map_in_game> result;

	switch (town)
	{
		case k_town_life:
			result = k_life_upper_ship.get();
			break;
		case k_town_order:
			result = k_order_upper_ship.get();
			break;
		case k_town_death:
			result = k_death_upper_ship.get();
			break;
		case k_town_chaos:
			result = k_chaos_upper_ship.get();
			break;
		case k_town_nature:
			result = k_nature_upper_ship.get();
			break;
		case k_town_might:
			result = k_might_upper_ship.get();
			break;
	}
	return result;
}

t_cached_ptr<t_battlefield_preset_map_in_game> get_battlefield_preset_map_resource_single(t_town_type town)
{
	t_cached_ptr<t_battlefield_preset_map_in_game> result;

	switch (town)
	{
		case k_town_life:
			result = k_life_single_ship.get();
			break;
		case k_town_order:
			result = k_order_single_ship.get();
			break;
		case k_town_death:
			result = k_death_single_ship.get();
			break;
		case k_town_chaos:
			result = k_chaos_single_ship.get();
			break;
		case k_town_nature:
			result = k_nature_single_ship.get();
			break;
		case k_town_might:
			result = k_might_single_ship.get();
			break;
	}
	return result;
}

// Nothing asks for the evil bridge.
t_cached_ptr<t_battlefield_preset_map_in_game> get_battlefield_preset_map_resource_bridge(t_combat_type type)
{
	t_cached_ptr<t_battlefield_preset_map_in_game> result;

	switch (type)
	{
		case k_combat_normal_bridge:
			result = k_normal_bridge.get();
			break;
		case k_combat_evil_bridge:
			result = k_evil_bridge.get();
			break;
		default:
			result = k_normal_bridge.get();
			break;
	}
	return result;
}

static t_bitmap_group_cache const k_bitmaps_800("combat.0800");
static t_bitmap_group_cache const k_bitmaps_1024("combat.1024");
static t_bitmap_group_cache const k_bitmaps_1280("combat.1280");

// Unused
static t_sound_cache const k_start_sound("combat.start");

static t_sound_cache const k_combat_music[] = {t_sound_cache("combat.music.1"), t_sound_cache("combat.music.2"),
                                               t_sound_cache("combat.music.3"), t_sound_cache("combat.music.4"),
                                               t_sound_cache("combat.music.5"), t_sound_cache("combat.music.6")};

static void get_preset_maps(std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> >& preset_maps,
                            t_town_type attacker_boat_type, t_town_type defender_boat_type, t_adv_map_point const& location)
{
	t_cached_ptr<t_battlefield_preset_map_in_game> attacker_map;
	t_cached_ptr<t_battlefield_preset_map_in_game> defender_map;
	// Ours, not proven.
	i32                                            i = 0;
	i32                                            count = 0;
	bool                                           is_found = false;

	if (attacker_boat_type != k_town_none && defender_boat_type != k_town_none)
	{
		attacker_map = get_battlefield_preset_map_resource_attacker(attacker_boat_type);
		defender_map = get_battlefield_preset_map_resource_defender(defender_boat_type);
	}
	if (attacker_boat_type != k_town_none && defender_boat_type == k_town_none)
		attacker_map = get_battlefield_preset_map_resource_single(attacker_boat_type);
	else if (attacker_boat_type == k_town_none && defender_boat_type != k_town_none)
		defender_map = get_battlefield_preset_map_resource_single(defender_boat_type);
	if (defender_map.get() != NULL)
		preset_maps.push_back(defender_map);
	if (attacker_map.get() != NULL)
		preset_maps.push_back(attacker_map);
	if (preset_maps.size() != 0)
		return;

	t_cached_ptr<t_battlefield_preset_map_in_game> bridge_map;

	if (location.on_bridge)
	{
		bridge_map = get_battlefield_preset_map_resource_bridge(k_combat_normal_bridge);
		if (bridge_map.get() != NULL)
			preset_maps.push_back(bridge_map);
	}
}

static void update_active_spell_effects(t_battlefield& battlefield)
{
	t_combat_creature_list::iterator it = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();

	for (; it != end; ++it)
		(*it)->change_active_spell_effect();
}

// Goes on with a saved combat.
//
// Retail bug: nobody calls set_influences here, as place_combatants does for a new combat. What
// goes wrong until the creatures have moved again stands at t_combat_creature::read.
t_combat_window::t_combat_window(t_saved_combat& saved_combat, t_window* parent)
	: t_window(k_opaque, parent)
{
	t_combat_context* context = saved_combat.get_context();
	t_battlefield*    battlefield = saved_combat.get_battlefield(); // Never read

	m_is_message_processor = false;
	m_context = context;
	m_is_remote_combat = saved_combat.is_remote();
	m_terrain_map = saved_combat.get_terrain_map();
	m_battlefield = saved_combat.get_battlefield();
	m_battlefield->set_combat_window(this);
	initialize();

	std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > preset_maps;
	bool                                                         is_sea_battle;

	get_preset_maps(preset_maps, context->get_attacker()->get_boat_type(), context->get_defender()->get_boat_type(),
                 context->get_location());
	is_sea_battle = context->get_attacker()->is_boat() || context->get_defender()->is_boat();
	m_battlefield_window =
		new t_battlefield_window(t_screen_point(0, 0), this, m_battlefield, *m_terrain_map, preset_maps, !is_sea_battle);
	m_battlefield_window->move_to_back();
	update_active_spell_effects(*m_battlefield);
	m_battlefield_window->show_combat_grid(get_show_combat_grid());
#if HOMM4_FIX_BUGS
	// The creatures come without the bonuses that they give each other, and without the water
	// and brush under them. They are worked out as at the beginning of a combat.
	m_battlefield->set_influences();
#endif
}

t_combat_window::t_combat_window(t_combat_context* context, t_window* parent, t_combat_escape_data const* escape_data, i32 seed)
	: t_window(k_opaque, parent)
{
	m_is_message_processor = false;
	m_context = context;
	m_is_remote_combat = false;
	m_terrain_map = new t_battlefield_terrain_map;

	t_normal_battlefield_creator creator(this, m_context, escape_data);
	t_creature_array*            attacker = context->get_attacker();
	t_creature_array*            defender = context->get_defender();
	t_town*                      town = context->get_town();

	create_battlefield(creator, town != NULL, attacker->get_boat_type(), defender->get_boat_type(), seed);
	place_combatants(context->get_defender()->get_castle_level());
	m_battlefield_window->show_combat_grid(get_show_combat_grid());
}

t_combat_window::t_combat_window(t_combat_context* context, t_window* parent, i32 const* dampener_bonuses,
                                 t_combat_escape_data const* escape_data, t_town_image_level castle_level, t_town_type town_type,
                                 bool in_town, bool is_garrison, t_town_type attacker_boat_type, t_town_type defender_boat_type,
                                 i32 seed)
	: t_window(k_opaque, parent)
{
	m_is_message_processor = false;
	m_context = context;
	m_is_remote_combat = true;
	m_terrain_map = new t_battlefield_terrain_map;

	t_remote_battlefield_creator creator(this, m_context, dampener_bonuses, escape_data, castle_level, town_type, is_garrison);

	create_battlefield(creator, in_town, attacker_boat_type, defender_boat_type, seed);
	place_combatants(castle_level);
	m_battlefield_window->show_combat_grid(get_show_combat_grid());
}

void t_combat_window::initialize()
{
	t_creature_array* attacking_army = m_context->get_attacker();
	t_creature_array* defending_army = m_context->get_defender();
	t_player*         attacker = attacking_army->get_owner();
	t_player*         defender = defending_army->get_owner();

	t_adventure_map* map = m_context->get_adventure_map(); // Never read

	t_adventure_frame*    frame = m_context->get_adventure_frame();
	t_screen_rect         rect = get_parent()->get_client_rect();
	t_screen_point        point(0, 0);
	t_cached_ptr<t_sound> sound; // Unused: the game builds and destroys it

	m_declined_retreat = false;
	close_active_sounds();
	if (get_network_manager()->is_active())
	{
		m_is_message_processor = true;
		get_network_manager()->add_message_processor(this);
		if (defender && !defender->is_local())
		{
			m_remote_opponent_player_id = defender->get_network_id();
			m_is_networked_combat = !defender->is_computer();
		}
		else if (attacker && !attacker->is_local())
		{
			m_remote_opponent_player_id = attacker->get_network_id();
			m_is_networked_combat = !attacker->is_computer();
		}
		else
		{
			m_is_networked_combat = false;
			m_remote_opponent_player_id = k_no_network_player;
		}
	}
	else
	{
		m_is_networked_combat = false;
		m_remote_opponent_player_id = k_no_network_player;
	}
	frame->get_map_window()->enable_animation(false);
	t_game_application::set_cursor_visible(false);
	::paint_windows();
	play_music(k_combat_music[random(ELEMENTS_OF(k_combat_music))]);
	m_result = k_combat_result_none;
	switch (rect.width())
	{
		case k_low_resolution_width:
			m_bitmaps = k_bitmaps_800.get();
			break;
		case k_medium_resolution_width:
			m_bitmaps = k_bitmaps_1024.get();
			break;
		case k_high_resolution_width:
			m_bitmaps = k_bitmaps_1280.get();
			break;
	}
	m_ready_creature = NULL;

	t_window*             background;
	t_window*             border; // Never read
	t_bitmap_layer const* layer = m_bitmaps->find("background");

	background = new t_bitmap_layer_window(layer, point, this);
	layer = m_bitmaps->find("border");
	border = new t_bitmap_layer_window(layer, point, this);
	create_buttons(background);
	create_displays(background);
	init(rect);
	t_game_application::set_cursor_visible(true);
	move_memory_window_to_front();
}

t_combat_window::~t_combat_window()
{
	if (m_is_message_processor)
		get_network_manager()->remove_message_processor(this);
	if (g_cheats_window != NULL)
	{
		if (g_cheats_window->is_open())
			g_cheats_window->close();
		g_cheats_window = NULL;
	}
}

void t_combat_window::start()
{
	m_battlefield->update_state();
}

void t_combat_window::quit()
{
	assert(m_context);
	assert(m_context->get_adventure_frame());
	if (yes_no_dialog(k_text_do_you_want_to_quit))
		m_context->get_adventure_frame()->do_quit(NULL);
}

t_battlefield_terrain_map* t_combat_window::get_terrain_map()
{
	return m_terrain_map;
}

i32 const k_normal_height = 30;
i32 const k_greatest_height = 255;
i32 const k_height_shift = 4; // neighboring corners differ by 16 at the most

// Gives the corner halfway between two others their average height. Near the edge of
// the map everything is flat.
void set_height(t_battlefield_terrain_map& map, t_map_point_2d const& first, t_map_point_2d const& second)
{
	t_map_point_2d middle = (first + second) / 2;

	if (!map.is_valid(middle))
		return;

	i32 row_start = map.get_tile_vertex_row_start(middle.row);
	i32 row_end = map.get_tile_vertex_row_end(middle.row);
	i32 distance = middle.column - row_start - 2;
	i32 right_distance = row_end - middle.column - 2;

	if (distance > right_distance)
		distance = right_distance;
	if (distance <= 0)
	{
		map.get_tile_vertex(middle).set_height(k_normal_height);
		return;
	}

	distance <<= k_height_shift;

	i32 low = k_normal_height - distance;
	i32 high = k_normal_height + distance;
	i32 height;

	if (map.is_valid(first))
		height = map.get_tile_vertex(first).get_height();
	else
		height = k_normal_height;
	if (map.is_valid(second))
		height += map.get_tile_vertex(second).get_height();
	else
		height += k_normal_height;
	height >>= 1;
	if (height < low)
		height = low;
	if (height > high)
		height = high;
	map.get_tile_vertex(middle).set_height(height);
}

static i32 get_alternate_texture(t_terrain_type terrain)
{
	i32          textures[k_basic_terrain_count];
	u32 i;
	// Ours, not proven.
	i32 const    size = sizeof(textures);
	i32 const    count = k_terrain_texture_count;
	i32          index = terrain;

	memset(textures, 0, size);
	for (i = 0; i < count; i++)
		textures[k_terrain_textures[i].terrain] = k_terrain_textures[i].alternate;
	return textures[index];
}

static i32 get_preferred_texture(t_terrain_type terrain)
{
	i32          textures[k_basic_terrain_count];
	u32 i;
	// Ours, not proven.
	i32 const    size = sizeof(textures);
	i32 const    count = k_terrain_texture_count;
	i32          index = terrain;

	memset(textures, 0, size);
	for (i = 0; i < count; i++)
		textures[k_terrain_textures[i].terrain] = k_terrain_textures[i].preferred;
	return textures[index];
}

static void place_terrain(t_battlefield_terrain_map& map, t_map_point_2d const& point, t_map_point_2d const& size,
                          t_terrain_type terrain, i32 texture)
{
	i32 map_size = map.get_size();
	i32 start_row = point.row;
	i32 end_row = point.row + size.row;

	if (start_row < 0)
		start_row = 0;
	if (end_row > map_size)
		end_row = map_size;

	t_map_point_2d position;

	for (position.row = start_row; position.row < end_row; position.row++)
	{
		i32 start_column = point.column;
		i32 end_column = point.column + size.column;
		i32 row_start = map.get_tile_row_start(position.row);
		i32 row_end = map.get_tile_row_end(position.row);

		if (start_column < row_start)
			start_column = row_start;
		if (end_column > row_end)
			end_column = row_end;
		for (position.column = start_column; position.column < end_column; position.column++)
		{
			t_battlefield_terrain_tile& tile = map.get_tile(position);

			tile.set_terrain(terrain);
			tile.set_terrain_subtype(texture);
		}
	}
}

// Chooses the terrain of each cell at random, by the weights of the terrains.
static void place_terrain(t_battlefield_terrain_map& map, t_map_point_2d const& point, t_map_point_2d const& size,
                          i32 const* weights, t_combat_random_number_generator& random)
{
	i32            map_size = map.get_size();
	i32            start_row = point.row;
	i32            end_row = point.row + size.row;
	i32            total = 0;
	t_terrain_type terrain;
	t_map_point_2d position;

	for (terrain = k_terrain_grass; terrain < k_basic_terrain_count; enum_incr(terrain))
		total += weights[terrain];
	if (start_row < 0)
		start_row = 0;
	if (end_row > map_size)
		end_row = map_size;
	for (position.row = start_row; position.row < end_row; position.row++)
	{
		i32 start_column = point.column;
		i32 end_column = point.column + size.column;
		i32 row_start = map.get_tile_row_start(position.row);
		i32 row_end = map.get_tile_row_end(position.row);

		if (start_column < row_start)
			start_column = row_start;
		if (end_column > row_end)
			end_column = row_end;
		for (position.column = start_column; position.column < end_column; position.column++)
		{
			t_battlefield_terrain_tile& tile = map.get_tile(position);
			i32                         roll = random(total, position.row, position.column, k_combat_random_terrain);

			terrain = t_terrain_type(k_basic_terrain_count);
			while (enum_decr(terrain) > k_terrain_grass)
			{
				roll -= weights[terrain];
				if (roll < 0)
					break;
			}
			tile.set_terrain(terrain);

			i32 texture = get_preferred_texture(terrain);

			tile.set_terrain_subtype(texture);
		}
	}
}

// The terrain of a cell of the adventure map. For water it is the one that most
// of the nearest land has.
static t_terrain_type get_terrain(t_adventure_map const& map, t_level_map_point_2d const& location)
{
	i32 const terrain_count = k_basic_terrain_count;

	if (map.is_valid(location))
	{
		t_terrain_type terrain = map.get_tile(location).get_terrain();

		if (terrain != k_terrain_river && terrain != k_terrain_ice && terrain != k_terrain_water)
			return get_basic_terrain(terrain);
	}

	t_level_map_point_2d point;
	t_map_point_2d       offset;
	i32                  radius = 1;
	i32                  count = 0;
	i32                  counts[terrain_count];

	memset(counts, 0, sizeof(counts));
	while (count == 0)
	{
		for (offset.row = -radius; offset.row <= radius; offset.row++)
		{
			for (offset.column = -radius; offset.column <= radius; offset.column++)
			{
				point = location + offset;
				if (!map.is_valid(point))
					continue;

				t_terrain_type terrain = map.get_tile(point).get_terrain();

				if (terrain != k_terrain_water && terrain != k_terrain_river && terrain != k_terrain_ice)
				{
					terrain = get_basic_terrain(terrain);
					counts[terrain]++;
					count++;
				}
			}
		}
		radius++;
	}

	t_terrain_type best = k_terrain_grass;

	for (t_terrain_type terrain = k_terrain_grass; terrain < terrain_count; enum_incr(terrain))
	{
		if (counts[terrain] > counts[best])
			best = terrain;
	}
	return best;
}

// Weighs the terrains under a square as large as a cell of the adventure map, whose corner
// lies anywhere in the cell.
//
//     +-------+-------+
//     |   +---|---+   |     Four cells of the adventure map, of 16 x 16 parts each. The square has
//     |   | a | b |   |     as many. Its areas a to d, together 256, are the weights that the
//     +---|---+---|---+     terrains of the four cells get. first_width and first_height are the
//     |   | c | d |   |     sides of a.
//     |   +---|---+   |
//     +-------+-------+
static void get_terrain_weights(t_adventure_map const& map, i32* weights, t_level_map_point_2d const& location,
                                t_map_point_2d const& offset)
{
	memset(weights, 0, k_basic_terrain_count * sizeof(i32));

	i32 const            shift = 4;
	i32 const            cell_size = 1 << shift; // of the adventure map
	i32 const            cell_mask = cell_size - 1;
	t_level_map_point_2d point;
	t_map_rect_2d        area;
	t_map_rect_2d        rect;

	point.level = location.level;
	area.top_left = location;
	area.top_left <<= shift;
	area.top_left += offset;
	area.bottom_right = area.top_left;
	area.bottom_right.column += cell_size;
	area.bottom_right.row += cell_size;
	rect.top_left = area.top_left >> shift;
	rect.bottom_right = (area.bottom_right + t_map_point_2d(cell_mask, cell_mask)) >> shift;

	i32 first_height = cell_size - (area.top() & cell_mask);
	i32 first_width = cell_size - (area.left() & cell_mask);
	i32 height = first_height;

	for (point.row = rect.top(); point.row < rect.bottom(); point.row++)
	{
		i32 width = first_width;

		for (point.column = rect.left(); point.column < rect.right(); point.column++)
		{
			t_terrain_type terrain = get_terrain(map, point);

			assert(terrain >= 0 && terrain < k_basic_terrain_count);

			i32 weight = width * height;

			weights[terrain] += weight;
			if (point.column + 2 == rect.right())
				width = cell_size - (first_width & cell_mask);
			else
				width = cell_size;
		}
		if (point.row + 2 == rect.bottom())
			height = cell_size - (first_height & cell_mask);
		else
			height = cell_size;
	}
}

i32 const k_cells_per_adventure_tile = 80; // so wide is a cell of the adventure map on the battlefield

// Moves the middle of the battlefield to a border between two terrains if there is one near
// the place of the combat.
static t_map_point_2d choose_center_point(t_adventure_map const& map, t_level_map_point_2d const& location,
                                          t_combat_random_number_generator& random)
{
	t_map_point_2d       adventure_offset(0, 0);
	t_level_map_point_2d point;
	t_map_point_2d       offset(0, 0);
	t_map_point_2d_list  points;
	i32                  center_weights[k_basic_terrain_count];
	i32                  other_weights[k_basic_terrain_count];
	i32                  radius;
	t_direction          direction;
	i32                  i;

	get_terrain_weights(map, center_weights, location, t_map_point_2d(0, 0));
	for (radius = 0; radius <= 1 && points.empty(); radius++)
	{
		for (adventure_offset.row = -radius; adventure_offset.row <= radius; adventure_offset.row++)
		{
			for (adventure_offset.column = -radius; adventure_offset.column <= radius; adventure_offset.column++)
			{
				point = location + adventure_offset;
				for (direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
				{
					offset = get_direction_offset(direction) * 8;
					get_terrain_weights(map, other_weights, point, offset);
					for (i = k_terrain_grass; i < k_basic_terrain_count; i++)
					{
						if (center_weights[i] != other_weights[i])
							break;
					}
					if (i < k_basic_terrain_count)
						points.push_back(get_direction_offset(direction) * 25
                       + adventure_offset * k_cells_per_adventure_tile);
				}
			}
		}
	}
	if (points.empty())
		return t_map_point_2d(0, 0);

	u32                  choice = random(points.size(), 0, 0, k_combat_random_terrain_center);
	t_map_point_2d_list::iterator iter = points.begin();

	while (choice-- != 0)
		iter++;
	return *iter;
}

// Each part of a rectangle gets this much of its range.
static double const k_elevation_factor = 0.5;

namespace
{
	struct t_elevation_rect : public t_map_rect_2d
	{
		double range; // how far the middle may lie above or below the corners
	};
}

// The height of a corner of a rectangle. Limits that of the middle to what the slope allows.
static i32 add_point(t_battlefield_terrain_map& map, t_map_point_2d const& point, t_map_point_2d const& middle, i32& low, i32& high)
{
	i32 height;

	if (!map.is_valid(point))
		height = k_normal_height;
	else
		height = map.get_tile_vertex(point).get_height();

	i32 distance = abs(middle.column - point.column);
	i32 row_distance = abs(middle.row - point.row);

	if (distance < row_distance)
		distance = row_distance;
	distance <<= k_height_shift;
	if (height - distance > low)
		low = height - distance;
	if (height + distance < high)
		high = height + distance;
	return height;
}

static void choose_height(t_battlefield_terrain_map& map, t_map_rect_2d const& rect, t_map_point_2d const& point, i32 range,
                          t_combat_random_number_generator& random)
{
	if (point.row >= map.get_size())
		return;

	i32 row_start = map.get_tile_vertex_row_start(point.row);
	i32 row_end = map.get_tile_vertex_row_end(point.row);

	if (point.column < row_start || point.column >= row_end)
		return;

	i32 distance = point.column - row_start - 2;
	i32 right_distance = row_end - point.column - 2;

	if (distance > right_distance)
		distance = right_distance;
	if (distance <= 0)
	{
		map.get_tile_vertex(point).set_height(k_normal_height);
		return;
	}

	distance <<= k_height_shift;

	i32 low = k_normal_height - distance;
	i32 high = k_normal_height + distance;
	i32 height = add_point(map, rect.top_left, point, low, high);

	height += add_point(map, rect.top_right(), point, low, high);
	height += add_point(map, rect.bottom_left(), point, low, high);
	height += add_point(map, rect.bottom_right, point, low, high);
	if (low < 0)
		low = 0;
	if (high > k_greatest_height)
		high = k_greatest_height;
	height >>= 1;
	if (range > high - low)
		range = high - low;
	if (map.is_valid(point))
	{
		t_terrain_type terrain = map.get_tile(point).get_terrain();

		if (terrain == k_terrain_swamp || terrain == k_terrain_river || terrain == k_terrain_ice || terrain == k_terrain_water)
			range = 0;
	}
	if (range > 0)
		height += random(-range, range, point.row, point.column, k_combat_random_elevation);
	height >>= 1;
	if (height < low)
		height = low;
	if (height > high)
		height = high;
	map.get_tile_vertex(point).set_height(height);
}

// Gives the battlefield its hills: divides it into ever smaller rectangles and moves the
// middle of each up or down.
//
//     o----e----o     o  the corners
//     |    |    |     e  the mean of the two corners beside it (set_height)
//     e----m----e     m  the mean of the four corners, and by chance up to half of the range higher
//     |    |    |        or lower (choose_height)
//     o----e----o
//
// The four parts are divided in the same way, each time with half of the range: 800, 400, 200 and
// so on. From each of the four corners m differs by at most 16 for each cell of the distance.
static void randomize_elevation(t_battlefield_terrain_map& map, t_combat_random_number_generator& random)
{
	i32                           size = map.get_size();
	std::vector<t_elevation_rect> rects;
	t_elevation_rect              rect;
	t_elevation_rect              part;
	t_map_point_2d                point;

	for (point.row = 0; point.row < size; point.row++)
	{
		i32 row_start = map.get_tile_vertex_row_start(point.row);
		i32 row_end = map.get_tile_vertex_row_end(point.row);

		for (point.column = row_start; point.column < row_end; point.column++)
			map.get_tile_vertex(point).set_height(k_normal_height);
	}
	rect.top_left = t_map_point_2d(0, 0);
	rect.bottom_right = t_map_point_2d(size, size);
	rect.range = 800.0;
	rects.push_back(rect);
	point = (rect.top_left + rect.bottom_right) / 2;
	while (rects.size() != 0)
	{
		i32 range;

		rect = rects.back();
		rects.pop_back();
		part = rect;
		part.range = k_elevation_factor * rect.range;
		range = rect.range;
		point = (rect.top_left + rect.bottom_right) / 2;
		set_height(map, rect.top_left, rect.top_right());
		set_height(map, rect.top_left, rect.bottom_left());
		set_height(map, rect.top_right(), rect.bottom_right);
		set_height(map, rect.bottom_left(), rect.bottom_right);
		if (point.row != rect.top_left.row && point.column != rect.top_left.column)
			choose_height(map, rect, point, range, random);
		part.bottom_right = point;
		if (part.height() > 1 || part.width() > 1)
			rects.push_back(part);
		part.top_left.row = rect.top_left.row;
		part.top_left.column = point.column;
		part.bottom_right.row = point.row;
		part.bottom_right.column = rect.bottom_right.column;
		if (part.height() > 1 || part.width() > 1)
			rects.push_back(part);
		part.top_left = point;
		part.bottom_right = rect.bottom_right;
		if (part.height() > 1 || part.width() > 1)
			rects.push_back(part);
		part.top_left.row = point.row;
		part.top_left.column = rect.top_left.column;
		part.bottom_right.row = rect.bottom_right.row;
		part.bottom_right.column = point.column;
		if (part.height() > 1 || part.width() > 1)
			rects.push_back(part);
	}
}

// Unreachable. Whether a square of cells, as far as it lies on the map, is
// snow or ice throughout.
static bool is_all_snow(t_battlefield_terrain_map& map, t_map_point_2d const& point, i32 size)
{
	t_map_point_2d position;
	t_map_point_2d end;
	// Ours, not proven.
	i32            row;
	i32            column;
	i32            count;

	position.row = point.row;
	end.row = point.row + size;
	if (position.row < 0)
		position.row = 0;
	if (end.row > map.get_size())
		end.row = map.get_size();
	for (; position.row < end.row; position.row++)
	{
		position.column = point.column;
		end.column = position.column + size;

		i32 row_start = map.get_tile_row_start(position.row);

		if (position.column < row_start)
			position.column = row_start;

		i32 row_end = map.get_tile_row_end(position.row);

		if (end.column > row_end)
			end.column = row_end;
		for (; position.column < end.column; position.column++)
		{
			t_terrain_type terrain = map.get_tile(position).get_terrain();

			if (terrain != k_terrain_snow && terrain != k_terrain_ice)
				return false;
		}
	}
	return true;
}

static void draw_river(t_battlefield_terrain_map& map, t_map_point_2d const& start, t_map_point_2d const& end,
                       t_combat_random_number_generator& random)
{
	t_map_point_2d      current = start;
	t_map_point_2d      target;
	t_map_point_2d      offset;
	t_map_point_2d      side;
	t_map_point_2d      middle;
	t_map_point_2d_list pending;
	t_map_point_2d_list path;
	t_terrain_type      terrain = k_terrain_river;

	pending.push_back(end);
	while (!pending.empty())
	{
		target = pending.back();
		offset = target - current;
		if (abs(offset.column) < 2 && abs(offset.row) < 2)
		{
			t_map_rect_2d rect; // Unused

			path.push_back(current);
			if (terrain == k_terrain_ice && !is_all_snow(map, current, 2))
				terrain = k_terrain_river;
			current = target;
			pending.pop_back();
			continue;
		}
		offset = offset / 2;

		i32 length = sqrt(offset.row * offset.row + offset.column * offset.column);
		i32 shift = length / 2;

		if (shift > 0)
			shift = random(-shift, shift, target.row, target.column, k_combat_random_river_bend);
		if (shift != 0)
		{
			side.row = -(shift * offset.column / length);
			side.column = shift * offset.row / length;
			offset += side;
		}
		middle = current + offset;
		pending.push_back(middle);
	}
	while (!path.empty())
	{
		place_terrain(map, path.front(), t_map_point_2d(2, 2), terrain, 0);
		path.pop_front();
	}
}

// Whether the water at a cell is so narrow that there is land on both sides of it.
static bool is_river(t_adventure_map const& map, t_level_map_point_2d const& location)
{
	t_level_map_point_2d point;
	t_direction          direction;
	t_terrain_type       terrain = map.get_tile(location).get_terrain();
	i32                  i;

	if (terrain != k_terrain_water && terrain != k_terrain_river && terrain != k_terrain_ice)
		return false;
	direction = k_direction_northeast;
	for (i = 0; i < k_direction_count; i++)
	{
		point = location + get_direction_offset(direction);
		if (!map.is_valid(point))
			return false;
		terrain = map.get_tile(point).get_terrain();
		if (terrain == k_terrain_water || terrain == k_terrain_river || terrain == k_terrain_ice)
			break;
		direction = clockwise(direction, 1);
	}
	if (i == k_direction_count)
		return false;
	direction = clockwise(direction, 1);
	point = location + get_direction_offset(direction);
	if (!map.is_valid(point))
		return false;
	terrain = map.get_tile(point).get_terrain();
	if (terrain == k_terrain_water || terrain == k_terrain_river || terrain == k_terrain_ice)
		return false;
	direction = counter_clockwise(direction, 2);
	point = location + get_direction_offset(direction);
	if (!map.is_valid(point))
		return false;
	terrain = map.get_tile(point).get_terrain();
	if (terrain == k_terrain_water || terrain == k_terrain_river || terrain == k_terrain_ice)
		return false;
	return true;
}

// Covers the battlefield with the terrain of the adventure map around the combat. Two cells of the
// adventure map meet halfway between their middles, where their terrains mix over 10 cells.
//
// Of the 128 parts from the middle of one cell to that of the next, 16 lie in the mixed part:
//
//     0                    56        72                  127
//     +--------------------+---------+--------------------+
//     |     this cell      |  mixed  |   the next cell    |
//     +--------------------+---------+--------------------+
//     offset     0           0 .. 15           0
static void choose_terrain(t_adventure_map const& adventure_map, t_battlefield_terrain_map& map,
                           t_level_map_point_2d const& location, t_combat_random_number_generator& random)
{
	i32 const            shift = 7;
	i32 const            cell_size = 1 << shift;
	i32 const            cell_mask = cell_size - 1;
	i32                  step = 2;
	t_map_point_2d       size(step, step);
	t_map_point_2d       point;
	t_map_point_2d       position;
	t_map_point_2d       offset;
	t_level_map_point_2d adventure_point;
	i32                  map_size = map.get_size();
	t_map_point_2d       origin(step << 6, step << 6);
	t_map_point_2d       half_size(map_size << 6, map_size << 6);
	i32                  weights[k_basic_terrain_count];

	origin += choose_center_point(adventure_map, location, random) << shift;
	for (point.row = 0; point.row < map_size; point.row += step)
	{
		point.column = map.get_tile_row_start(point.row);

		i32 row_end = map.get_tile_row_end(point.row);

		for (; point.column < row_end; point.column += step)
		{
			position = point << shift;
			position -= half_size;
			position += origin;
			position /= k_cells_per_adventure_tile;
			position.row += location.row << shift;
			position.column += location.column << shift;
			adventure_point.row = position.row >> shift;
			adventure_point.column = position.column >> shift;
			adventure_point.level = location.level;
			offset.column = (position.column & cell_mask) - 56;
			offset.row = (position.row & cell_mask) - 56;
			if (offset.column < 0)
				offset.column = 0;
			if (offset.column > 15)
			{
				offset.column = 0;
				adventure_point.column++;
			}
			if (offset.row < 0)
				offset.row = 0;
			if (offset.row > 15)
			{
				offset.row = 0;
				adventure_point.row++;
			}
			get_terrain_weights(adventure_map, weights, adventure_point, offset);
			place_terrain(map, point, size, weights, random);
		}
	}
}

// Gives 15 of 100 cells the other texture of their terrain.
static void place_alternate_texture(t_battlefield_terrain_map& map, t_combat_random_number_generator& random)
{
	t_map_point_2d point;

	for (point.row = map.get_size(); point.row--;)
	{
		point.column = map.get_tile_row_start(point.row);

		i32 row_end = map.get_tile_row_end(point.row);

		while (point.column < row_end)
		{
			if (random(point.row, point.column, k_combat_random_texture) % 100 < 15)
			{
				t_terrain_type terrain = map.get_tile(point).get_terrain();
				i32            texture = get_alternate_texture(terrain);

				map.get_tile(point).set_terrain_subtype(texture);
			}
			point.column++;
		}
	}
}

// Whether there is a river at the place of the combat or next to it.
static bool river_is_adjacent(t_adventure_map const& map, t_level_map_point_2d const& location)
{
	t_level_map_point_2d point;
	t_map_point_2d       offset;

	for (offset.row = -1; offset.row <= 1; offset.row++)
	{
		for (offset.column = -1; offset.column <= 1; offset.column++)
		{
			point = location + offset;
			if (!map.is_valid(point))
				continue;
			if (is_river(map, point))
				return true;
		}
	}
	return false;
}

// Lets a river flow from one side of the battlefield to the other.
static void create_river(t_battlefield_terrain_map& map, t_combat_random_number_generator& random)
{
	t_map_point_2d start;
	t_map_point_2d end;
	i32            size = map.get_size();

	start.row = random(size, 0, 0, k_combat_random_river_start);
	if (start.row < size / 4)
		end.row = random(size / 4, size - 1, 0, 0, k_combat_random_river_end);
	else if (start.row > size * 3 / 4)
		end.row = random(0, size * 3 / 4, 0, 0, k_combat_random_river_end);
	else
		end.row = random(size, 0, 0, k_combat_random_river_end);
	start.column = map.get_tile_row_start(start.row);
	end.column = map.get_tile_row_end(end.row);
	draw_river(map, start, end, random);
}

void t_combat_window::create_battlefield(t_battlefield_creator& creator, bool in_town, t_town_type attacker_boat_type,
                                         t_town_type defender_boat_type, i32 seed)
{
	t_adventure_map*           adventure_map = m_context->get_adventure_map();
	t_creature_array*          attacker = m_context->get_attacker(); // Never read
	t_creature_array*          defender = m_context->get_defender(); // Never read
	t_adv_map_point const&     location = m_context->get_location();
	t_battlefield_terrain_map& map = *m_terrain_map;
	i32                        rows = map.get_size(); // Never read
	i32                        size = map.get_size();

	t_combat_random_number_generator                             random(seed, NULL);
	std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > preset_maps;
	bool is_sea_battle = attacker_boat_type != k_town_none || defender_boat_type != k_town_none;

	get_preset_maps(preset_maps, attacker_boat_type, defender_boat_type, location);

	t_adventure_tile const& tile = (*adventure_map)[location];

	if (!is_sea_battle)
	{
		if (location.on_bridge && (tile.get_terrain() == k_terrain_water || tile.get_terrain() == k_terrain_river))
			place_terrain(map, t_map_point_2d(0, 0), t_map_point_2d(size, size), k_terrain_river, 0);
		else
		{
			choose_terrain(*adventure_map, map, location, random);
			place_alternate_texture(map, random);
		}
		if (!location.on_bridge)
		{
			bool has_river = !in_town && river_is_adjacent(*adventure_map, location);

			if (has_river)
				create_river(map, random);
			randomize_elevation(map, random);
			if (has_river)
				map.set_river_height();
		}
	}

	t_screen_point size_of_window = get_parent()->get_client_rect().bottom_right();

	m_battlefield = creator.create(size_of_window, map, preset_maps, is_sea_battle, random(0, 0, k_combat_random_seed));
	if (!is_sea_battle)
		map.establish_transitions();
	initialize();
	m_battlefield_window =
		new t_battlefield_window(t_screen_point(0, 0), this, m_battlefield, map, preset_maps, !is_sea_battle);
	m_battlefield_window->remove_underlays();
	m_battlefield_window->move_to_back();
}

// Whether a stack fights from behind: heroes, and creatures that shoot or have a spell for damage.
static bool back_row_creature(t_creature_stack const& stack)
{
	if (stack.has_ability(k_ability_ranged))
		return true;
	t_creature_type type = stack.get_creature_type();

	if (type == k_creature_none)
		return true;

	t_spell spell = get_default_spell(type);

	if (spell == k_spell_none)
		return false;
	return is_damage(spell);
}

// Puts the stacks of an army of the computer player to the places that suit them, and divides the
// large ones if the enemy has more stacks.
static void auto_arrange(t_creature_array& army, t_creature_array const& enemy)
{
	t_creature_array old_army(&army);
	i32              row_stack_counts[2];
	i32              i;
	i32              slot;
	bool             back_row;
	i32              number;

	for (i = 0; i < 2; i++)
		row_stack_counts[i] = 0;
	old_army.consolidate();
	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (old_army[i].get_number() == 0)
			continue;

		i32 place;

		back_row = back_row_creature(old_army[i]);

		row_stack_counts[back_row]++;
		for (place = 0; place < t_creature_array::k_size; place++)
		{
			slot = k_arrange_order[back_row][place];
			if (army[slot].can_add(old_army[i]))
				break;
		}
		army.add(&old_army[i], slot);
	}

	i32 living_count = 0; // as many as own_stacks, for no number is below 0
	i32 own_stacks = 0;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (army[i].get_number() == 0)
			continue;
		own_stacks++;
		if (army[i].get_number() > 0)
			living_count++;
	}

	i32 enemy_count = 0;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (enemy[i].get_number() > 0)
			enemy_count++;
	}

	i32 extra_count = enemy_count - own_stacks;

	if (extra_count <= 0)
		return;
	if (living_count == 0)
		return;

	bool is_handled[t_creature_array::k_size];

	memset(is_handled, 0, sizeof(is_handled));
	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (is_handled[i])
			continue;
		if (army[i].get_number() == 0)
			continue;

		back_row = back_row_creature(army[i]);

		if (army[i].get_number() > 1)
		{
			i32 row_size;

			if (back_row)
				row_size = 3;
			else
				row_size = 4;
			if (row_size > extra_count + 1)
				row_size = extra_count + 1;

			i32 part_count = 1;
			i32 place;

			for (place = 0; place < row_size; place++)
			{
				slot = k_arrange_order[back_row][place];

				if (slot != i && army[slot].can_add(army[i]))
					part_count++;
			}
			if (part_count > army[i].get_number())
				part_count = army[i].get_number();

			i32 max_count = row_size / row_stack_counts[back_row];

			if (part_count > max_count)
				part_count = max_count;
			place = 0;

			t_creature_type type = army[i].get_creature_type();

			while (part_count-- > 1)
			{
				do
					slot = k_arrange_order[back_row][place++];
				while (slot == i || !army[slot].can_add(army[i]));

				number = army[i].get_number() / (part_count + 1);

				army.add(new t_creature(type, number), slot);
				is_handled[slot] = true;
				army.remove(number, i);
				extra_count--;
			}
		}
		row_stack_counts[back_row]--;
		is_handled[i] = true;
	}
}

namespace
{
	// Casts the spells that the artifacts of a hero cast at the beginning of a combat.
	class t_cast_once_visitor : public t_artifact_effect_visitor
	{
	public:
		t_cast_once_visitor(t_counted_ptr<t_combat_creature> creature)
			: m_creature(creature)
		{
		}

		virtual bool visit_cast_once(t_artifact_prop::t_cast_once_in_combat_base& effect);

	private:
		t_counted_ptr<t_combat_creature> m_creature;
	};

	inline bool t_cast_once_visitor::visit_cast_once(t_artifact_prop::t_cast_once_in_combat_base& effect)
	{
		t_combat_action_message message;

		m_creature->set_spell(effect.get_spell(), message, effect.get_amount(), k_spell_source_cast);
		return false;
	}
}

i32 const k_any_distance = 100; // more than the battlefield has

// Moves a creature as far as it goes, count steps at the most. False if it stands where it was.
static bool shift_creature(t_battlefield& battlefield, t_combat_creature& creature, t_map_point_2d const& offset, i32 count)
{
	t_map_point_2d start;
	t_map_point_2d position;

	start = creature.get_cell_position();
	position = start;
	do
		position += offset;
	while (battlefield.can_place(creature, position) && count--);
	position -= offset;
	if (position == start)
		return false;
	position <<= k_subcell_shift;
	battlefield.move_object(creature, position);
	return true;
}

// The same in the direction of another creature.
static bool shift_toward(t_battlefield& battlefield, t_combat_creature* creature, t_combat_creature const* target, i32 count)
{
	if (creature == NULL || target == NULL)
		return false;

	t_map_point_2d offset;

	offset = target->get_footprint_center() - creature->get_footprint_center();
	offset /= 16;
	if (offset.row < 0)
		offset.row = -1;
	if (offset.row > 0)
		offset.row = 1;
	if (offset.column < 0)
		offset.column = -1;
	if (offset.column > 0)
		offset.column = 1;
	return shift_creature(battlefield, *creature, offset, count);
}

// Those who do not shoot stand four rows behind the shooters at the wall, or as far as there is
// room.
static void move_away_from_wall(t_battlefield& battlefield, t_combat_creature& creature)
{
	t_map_point_2d start;
	t_map_point_2d position;

	shift_creature(battlefield, creature, t_map_point_2d(1, 0), k_any_distance);
	start = creature.get_cell_position();
	position = start;
	position.row -= 4;
	while (!battlefield.can_place(creature, position))
	{
		if (position == start)
			break;
		position.row++;
	}
	if (position.row != start.row)
	{
		position <<= k_subcell_shift;
		battlefield.move_object(creature, position);
	}
}

static void tighten_tight_formation(t_battlefield& battlefield, t_combat_creature** creatures)
{
	while (shift_toward(battlefield, creatures[2], creatures[4], 1) && shift_toward(battlefield, creatures[4], creatures[2], 1))
	{
	}
	shift_toward(battlefield, creatures[0], creatures[2], k_any_distance);
	shift_toward(battlefield, creatures[6], creatures[4], k_any_distance);
	shift_toward(battlefield, creatures[1], creatures[3], k_any_distance);
	shift_toward(battlefield, creatures[5], creatures[3], k_any_distance);
}

static void tighten_square_formation(t_battlefield& battlefield, t_combat_creature** creatures)
{
	shift_toward(battlefield, creatures[2], creatures[3], k_any_distance);
	shift_toward(battlefield, creatures[0], creatures[2], k_any_distance);
	shift_toward(battlefield, creatures[4], creatures[2], k_any_distance);
	shift_toward(battlefield, creatures[1], creatures[3], k_any_distance);
	shift_toward(battlefield, creatures[5], creatures[3], k_any_distance);
	shift_toward(battlefield, creatures[6], creatures[3], k_any_distance);
	shift_toward(battlefield, creatures[0], creatures[1], k_any_distance);
	shift_toward(battlefield, creatures[4], creatures[5], k_any_distance);
}

static void place_army(t_battlefield& battlefield, t_creature_array& army, t_formation_type formation, t_player_color,
                       bool defender)
{
	double                           scale = battlefield.get_model_scale();
	t_counted_ptr<t_combat_creature> creature;
	t_map_point_2d                   position;
	t_map_point_2d                   offset; // Unused
	t_combat_creature*               creatures[t_creature_array::k_size];
	i32                              i;
	// Ours, not proven.
	i32                              distance;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		creatures[i] = NULL;
		if (army[i].get_number() == 0)
			continue;
		if (army[i].get_wounds() >= army[i].get_hit_points() || army[i].is_dead())
			continue;
		creature = new t_combat_creature(battlefield, &army[i], i, &army, scale, defender);
		creatures[i] = creature;

		i32 size = creature->get_footprint_size();

		position = k_combat_start_position[formation][defender][i] - t_map_point_2d(size - 1, size - 1) / 2;
		assert(!battlefield.off_map(*creature, position));
		assert(battlefield.can_place(*creature, position, NULL));
		battlefield.place_object(creature, position << k_subcell_shift);
		creature->set_wait_animation();

		i32 frame_count = creature->get_frame_count();

		if (frame_count > 1)
			battlefield.set_current_frame_num(*creature, random(frame_count));

		t_stationary_combat_object* tower = battlefield.get_tower(creature->get_cell_position(), creature->get_footprint());

		if (tower != NULL)
			creature->place_in_tower();
		else if (formation >= k_formation_fort && formation <= k_formation_castle)
		{
			if (back_row_creature(army[i]))
				shift_creature(battlefield, *creature, t_map_point_2d(1, 0), k_any_distance);
			else
				move_away_from_wall(battlefield, *creature);
		}
		if (army[i].get_hero() != NULL)
		{
			t_cast_once_visitor visitor(creature);

			army[i].get_hero()->accept(visitor);
		}
	}
	switch (formation)
	{
		case k_formation_tight:
			tighten_tight_formation(battlefield, creatures);
			break;
		case k_formation_square:
			tighten_square_formation(battlefield, creatures);
			break;
	}
}

void t_combat_window::place_combatants(t_town_image_level castle_level)
{
	t_creature_array* attacker = m_context->get_attacker();
	t_creature_array* defender = m_context->get_defender();
	t_player*         attacker_player = attacker->get_owner();
	t_formation_type  attacker_formation = attacker->get_formation();
	t_formation_type  defender_formation = defender->get_formation();
	t_player*         defender_player = defender->get_owner();

	switch (castle_level)
	{
		case k_town_image_village:
			if (m_context->get_location().on_bridge)
			{
				defender_formation = k_formation_bridge;
				attacker_formation = k_formation_bridge;
			}
			break;
		case k_town_image_fort:
		case k_town_image_citadel:
			defender_formation = k_formation_fort;
			break;
		case k_town_image_castle:
			defender_formation = k_formation_castle;
			break;
	}
	if ((attacker_player == NULL || attacker_player->is_computer()) && m_context->allows_auto_arrange(false))
		auto_arrange(*attacker, *defender);
	place_army(*m_battlefield, *attacker, attacker_formation,
            attacker_player == NULL ? k_player_gray : attacker_player->get_color(), false);
	if ((defender_player == NULL || defender_player->is_computer()) && m_context->allows_auto_arrange(true))
		auto_arrange(*defender, *attacker);
	place_army(*m_battlefield, *defender, defender_formation,
            defender_player == NULL ? k_player_gray : defender_player->get_color(), true);
	m_battlefield->set_influences();
}

void t_combat_window::auto_combat_click(t_button* button)
{
	assert(m_battlefield);
	net_send_auto_combat();
	m_battlefield->set_auto_combat(true, button->is_pressed());
}

void t_combat_window::cast_spell_click(t_button*)
{
	m_battlefield->open_spellbook(this);
}

static t_button_cache const k_auto_combat_button("button.combat.auto");
static t_button_cache const k_cancel_spell_button("button.combat.cancel_spell");
static t_button_cache const k_cast_spell_button("button.combat.cast_spell");
static t_button_cache const k_defend_button("button.combat.defend");
static t_button_cache const k_melee_button("button.combat.melee");
static t_button_cache const k_ranged_button("button.combat.shoot");
static t_button_cache const k_move_button("button.combat.move");
static t_button_cache const k_strike_and_return_button("button.combat.strike_and_return");
static t_button_cache const k_options_button("button.combat.options");
static t_button_cache const k_retreat_button("button.combat.retreat");
static t_button_cache const k_surrender_button("button.combat.surrender");
static t_button_cache const k_wait_button("button.combat.wait");

// Retail bug: two of the buttons have no help. The table has no row "cancel_spell" for this window,
// and its row for the other is called "strike_and_return".
void t_combat_window::create_buttons(t_window* background)
{
	t_screen_point      origin = background->get_screen_rect().top_left();
	t_screen_point      point;
	t_help_block const& help = get_help_block("combat_screen");

	origin = to_client(origin);
	point = m_bitmaps->find("auto_attack")->get_rect().top_left() - origin;
	m_auto_combat_button = new t_toggle_button(k_auto_combat_button.get(), point, background, false, "");
	m_auto_combat_button->set_click_handler(bound_handler(*this, &t_combat_window::auto_combat_click));
	set_help(m_auto_combat_button, help, "auto_combat");
	m_auto_combat_button->add_hotkey(t_key_event(k_hot_key_auto_combat.c_str()[0]));

	point = m_bitmaps->find("cast_spell")->get_rect().top_left() - origin;
	m_cast_spell_button = new t_button(k_cast_spell_button.get(), point, background, "");
	m_cast_spell_button->set_click_handler(bound_handler(*this, &t_combat_window::cast_spell_click));
	set_help(m_cast_spell_button, help, "cast_spell");
	m_cast_spell_button->add_hotkey(t_key_event(k_hot_key_cast_spell_combat.c_str()[0]));

	m_cancel_spell_button = new t_button(k_cancel_spell_button.get(), point, background, "");
	m_cancel_spell_button->set_click_handler(bound_handler(*this, &t_combat_window::cancel_spell_click));
	set_help(m_cancel_spell_button, help, "cancel_spell");
	m_cancel_spell_button->set_visible(false);
	m_cancel_spell_button->add_hotkey(t_key_event(k_hot_key_cast_spell_combat.c_str()[0]));

	point = m_bitmaps->find("defend")->get_rect().top_left() - origin;
	m_defend_button = new t_button(k_defend_button.get(), point, background, "");
	m_defend_button->set_click_handler(bound_handler(*this, &t_combat_window::defend_click));
	set_help(m_defend_button, help, "defend");
	m_defend_button->add_hotkey(t_key_event(k_hot_key_defend.c_str()[0]));

	point = m_bitmaps->find("combat_options")->get_rect().top_left() - origin;
	m_options_button = new t_button(k_options_button.get(), point, background, "");
	m_options_button->set_click_handler(bound_handler(*this, &t_combat_window::options_click));
	set_help(m_options_button, help, "options");
	m_options_button->add_hotkey(t_key_event(k_hot_key_combat_options.c_str()[0]));

	point = m_bitmaps->find("retreat")->get_rect().top_left() - origin;
	m_retreat_button = new t_button(k_retreat_button.get(), point, background, "");
	m_retreat_button->set_click_handler(bound_handler(*this, &t_combat_window::retreat_click));
	set_help(m_retreat_button, help, "retreat");
	m_retreat_button->add_hotkey(t_key_event(k_hot_key_retreat.c_str()[0]));

	point = m_bitmaps->find("surrender")->get_rect().top_left() - origin;
	m_surrender_button = new t_button(k_surrender_button.get(), point, background, "");
	m_surrender_button->set_click_handler(bound_handler(*this, &t_combat_window::surrender_click));
	set_help(m_surrender_button, help, "surrender");
	m_surrender_button->add_hotkey(t_key_event(k_hot_key_surrender.c_str()[0]));

	point = m_bitmaps->find("wait")->get_rect().top_left() - origin;
	m_wait_button = new t_button(k_wait_button.get(), point, background, "");
	m_wait_button->set_click_handler(bound_handler(*this, &t_combat_window::wait_click));
	set_help(m_wait_button, help, "wait");
	m_wait_button->add_hotkey(t_key_event(k_hot_key_wait.c_str()[0]));

	point = m_bitmaps->find("melee")->get_rect().top_left() - origin;
	m_cursor_mode_buttons[k_combat_cursor_mode_melee] = new t_button(k_melee_button.get(), point, background, "");
	set_help(m_cursor_mode_buttons[k_combat_cursor_mode_melee], help, "melee_mode");
	m_cursor_mode_buttons[k_combat_cursor_mode_strike_and_return] =
		new t_button(k_strike_and_return_button.get(), point, background, "");
	set_help(m_cursor_mode_buttons[k_combat_cursor_mode_strike_and_return], help, "strike_and_return_mode");
	m_cursor_mode_buttons[k_combat_cursor_mode_ranged] = new t_button(k_ranged_button.get(), point, background, "");
	set_help(m_cursor_mode_buttons[k_combat_cursor_mode_ranged], help, "ranged_mode");
	m_cursor_mode_buttons[k_combat_cursor_mode_move] = new t_button(k_move_button.get(), point, background, "");
	set_help(m_cursor_mode_buttons[k_combat_cursor_mode_move], help, "cursor_mode");
	m_cursor_mode_buttons[k_combat_cursor_mode_spell] = new t_button(k_cast_spell_button.get(), point, background, "");
	set_help(m_cursor_mode_buttons[k_combat_cursor_mode_spell], help, "spell_mode");

	t_handler_1<t_button*> handler;
	t_combat_cursor_mode   mode;

	handler = bound_handler(*m_battlefield, &t_battlefield::cursor_mode_menu);
	for (mode = k_combat_cursor_mode_ranged; mode < k_combat_cursor_mode_count; enum_incr(mode))
		m_cursor_mode_buttons[mode]->set_click_handler(handler);
	set_cursor_mode(k_combat_cursor_mode_ranged);
}

// The windows that show the creature whose turn it is, each at its layer of the layout: its
// icon, the icons and numbers for hit points, spell points and shots, the icons of its spells
// from "spell_1" on, and the text of the action, which starts hidden. Only the icon of the
// creature and the text of the action must be in the layout; the others are left out if their
// layer is missing.
void t_combat_window::create_displays(t_window* background)
{
	t_bitmap_layer const* layer;
	t_screen_rect         rect;
	t_screen_point        origin = background->get_screen_rect().top_left();
	t_help_block const&   help = get_help_block("combat_screen");
	i32                   i;

	origin = to_client(origin);
	layer = m_bitmaps->find("creature_icon");
	rect = layer->get_rect() - origin;
	m_creature_icon = new t_combat_creature_icon(rect, background, this);

	layer = m_bitmaps->find("health_icon");
	if (layer != NULL)
	{
		m_health_icon = new t_bitmap_layer_window(layer, -origin, background);
		set_help(m_health_icon, help, "hits_left");
	}
	else
		m_health_icon = NULL;

	layer = m_bitmaps->find("health_text");
	if (layer != NULL)
	{
		m_health_text = new t_text_window(get_font(14), layer->get_rect() - origin, background, "", t_pixel_24(0, 0, 0));
		m_health_text->set_center_horizontal();
		m_health_text->set_drop_shadow(false, t_pixel_24(0, 0, 0));
		set_help(m_health_text, help, "hits_left");
	}
	else
		m_health_text = NULL;

	layer = m_bitmaps->find("spell_points_icon");
	if (layer != NULL)
	{
		m_spell_points_icon = new t_bitmap_layer_window(layer, -origin, background);
		set_help(m_spell_points_icon, help, "spell_points_left");
	}
	else
		m_spell_points_icon = NULL;

	layer = m_bitmaps->find("spell_points_text");
	if (layer != NULL)
	{
		m_spell_points_text =
			new t_text_window(get_font(14), layer->get_rect() - origin, background, "", t_pixel_24(0, 0, 0));
		m_spell_points_text->set_center_horizontal();
		m_spell_points_text->set_drop_shadow(false, t_pixel_24(0, 0, 0));
		set_help(m_spell_points_text, help, "spell_points_left");
	}
	else
		m_spell_points_text = NULL;

	layer = m_bitmaps->find("shots_icon");
	if (layer != NULL)
	{
		m_shots_icon = new t_bitmap_layer_window(layer, -origin, background);
		set_help(m_shots_icon, help, "shots_left");
	}
	else
		m_shots_icon = NULL;

	layer = m_bitmaps->find("shots_text");
	if (layer != NULL)
	{
		m_shots_text = new t_text_window(get_font(14), layer->get_rect() - origin, background, "", t_pixel_24(0, 0, 0));
		m_shots_text->set_center_horizontal();
		m_shots_text->set_drop_shadow(false, t_pixel_24(0, 0, 0));
		set_help(m_shots_text, help, "shots_left");
	}
	else
		m_shots_text = NULL;

	for (i = 0; i < k_spell_icon_count; i++)
	{
		std::string name = format_string("spell_%d", i + 1);

		layer = m_bitmaps->find(name);
		if (layer != NULL)
		{
			rect = layer->get_rect() - origin;
			m_active_spell_icons[i] = new t_spell_icon_window(k_spell_none, rect, background);
		}
		else
			m_active_spell_icons[i] = NULL;
	}

	layer = m_bitmaps->find("action_text");
	m_action_text = new t_text_window(get_font(14), layer->get_rect() - origin, background, "", t_pixel_24(0, 0, 0));
	m_action_text->set_center_horizontal();
	m_action_text->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	m_action_text->set_visible(false);
}

void t_combat_window::update_status_icons()
{
	bool shows_icons = m_action_displayers.empty();
	bool shows_creature = m_ready_creature != NULL && m_action_displayers.empty();
	bool shows_action = !m_action_displayers.empty();
	i32  i;

	if (shows_action)
	{
		assert(m_action_message.is_displayable());
		m_creature_icon->set_creature(m_action_message.get_creature(), true);
	}
	else if (shows_creature)
		m_creature_icon->set_creature(m_ready_creature, false);
	else
		m_creature_icon->clear_creature();
	if (m_health_icon != NULL)
		m_health_icon->set_visible(shows_icons);
	if (m_health_text != NULL)
		m_health_text->set_visible(shows_creature);
	if (m_spell_points_icon != NULL)
		m_spell_points_icon->set_visible(shows_icons);
	if (m_spell_points_text != NULL)
		m_spell_points_text->set_visible(shows_creature);
	if (m_shots_icon != NULL)
		m_shots_icon->set_visible(shows_icons);
	if (m_shots_text != NULL)
		m_shots_text->set_visible(shows_creature);
	for (i = 0; i < k_spell_icon_count; i++)
	{
		if (m_active_spell_icons[i] != NULL)
		{
			if (m_active_spell_icons[i]->get_spell() == k_spell_none)
				m_active_spell_icons[i]->set_visible(false);
			else
				m_active_spell_icons[i]->set_visible(shows_creature);
		}
	}
	m_action_text->set_visible(shows_action);
}

// Shows the numbers of the creature whose turn it is: hit points left, spell points and shots.
// For unlimited shots the game writes its text for infinity, and for a creature that does not
// shoot the one for "not applicable". The four icons show its active spells; the Robe of the
// Guardian comes first as long as it still takes blows. Without a creature the old numbers
// stay, and only the icons of the status are brought up to date.
void t_combat_window::display_creature_ready(t_combat_creature const* creature)
{
	std::string text;

	m_ready_creature = creature;
	if (creature != NULL)
	{
		if (m_health_text != NULL)
		{
			text = format_string("%d", creature->get_remaining_hitpoints());
			m_health_text->set_text(text);
		}
		if (m_spell_points_text != NULL)
		{
			text = format_string("%d", creature->get_spell_points());
			m_spell_points_text->set_text(text);
		}
		if (m_shots_text != NULL)
		{
			if (creature->has_ability(k_ability_ranged))
			{
				if (creature->has_ability(k_ability_unlimited_shots))
					text = k_text_infinity_abbreviation;
				else
				{
					text = format_string(" %i ", creature->get_shots());
					text += k_text_shots;
				}
			}
			else
				text = k_text_not_applicable;
			m_shots_text->set_text(text);
		}

		t_spell_list const&          spells = creature->get_active_spells();
		t_spell_list::const_iterator it = spells.begin();
		i32                          i = 0;

		if (creature->get_guardian_robe() > 0)
		{
			if (m_active_spell_icons[0] != NULL)
				m_active_spell_icons[0]->set_spell(k_spell_robe_of_the_guardian);
			i = 1;
		}
		while (it != spells.end() && i != k_spell_icon_count)
		{
			if (m_active_spell_icons[i] != NULL)
			{
				m_active_spell_icons[i]->set_spell(*it);
				it++;
			}
			i++;
		}
		while (i != k_spell_icon_count)
		{
			if (m_active_spell_icons[i] != NULL)
				m_active_spell_icons[i]->set_spell(k_spell_none);
			i++;
		}
	}
	update_status_icons();
}

void t_combat_window::display_creature_action(t_combat_action_message_displayer& displayer, t_combat_action_message const& message)
{
	if (!message.is_displayable())
		return;
	if (!m_action_displayers.empty())
	{
		if (m_action_message.get_creature() != message.get_creature() || m_action_message.get_text() != message.get_text())
		{
			if (message.get_priority() <= m_action_message.get_priority())
				return;
			m_action_displayers.clear();
		}
		else
			assert(message.get_priority() == m_action_message.get_priority());
	}
	m_action_displayers.push_back(&displayer);
	m_action_message = message;
	m_action_text->set_text(message.get_text());
	update_status_icons();
}

void t_combat_window::end_displayed_creature_action(t_combat_action_message_displayer& displayer)
{
	t_displayer_list::iterator it;

	for (it = m_action_displayers.begin(); it != m_action_displayers.end() && *it != &displayer; it++)
		;
	if (it == m_action_displayers.end())
		return;
	m_action_displayers.erase(it);
	if (m_action_displayers.empty())
	{
		m_action_message.clear();
		update_status_icons();
	}
}

void t_combat_window::set_cursor_mode(t_combat_cursor_mode mode)
{
	i32 i;

	for (i = 0; i < k_combat_cursor_mode_count; i++)
		m_cursor_mode_buttons[i]->set_visible(mode == i);
}

void t_combat_window::defend_click(t_button*)
{
	if (m_is_networked_combat)
	{
		t_counted_ptr<t_network_message> message = new t_network_message(k_message_defend);

		get_network_manager()->send(get_remote_opponent_player_id(), message);
	}
	m_battlefield->defend();
}

void t_combat_window::cancel_spell_click(t_button*)
{
	m_battlefield->cancel_spell();
}

// Never called.
void t_combat_window::melee_click(t_button* button)
{
}

void t_combat_window::new_game()
{
	if (m_battlefield->get_state() != k_combat_state_player_turn)
		return;

	t_counted_ptr<t_adventure_map> map = read_new_game(this);

	if (map == NULL)
		return;

	t_adventure_frame*             frame = m_context->get_adventure_frame();
	t_counted_ptr<t_combat_window> self = this;

	close();
	frame->close();
	launch_new_game(map);
}

// Retail bug: in a network game the others get the loaded map in place of theirs. Nobody asks them,
// or whether it is a game of the same players. The same goes for t_adventure_frame::load_game.
void t_combat_window::load_game()
{
	if (m_battlefield->get_state() != k_combat_state_player_turn)
		return;

	t_counted_ptr<t_adventure_map> map = read_saved_game(this);

	if (map == NULL)
		return;

	t_counted_ptr<t_combat_window> self = this;
	t_adventure_frame*             frame = m_context->get_adventure_frame();

	close();
	frame->close();
	launch_saved_game(map);
}

static t_external_string const k_text_save_not_supported("save_not_supported.misc");

bool t_combat_window::save_game()
{
	if (m_battlefield->get_state() != k_combat_state_player_turn)
		return false;
	if (!m_context->save_allowed())
	{
		ok_dialog(k_text_save_not_supported, false);
		return false;
	}

	t_counted_ptr<t_saved_combat> saved_combat = new t_saved_combat(*this);

	return write_saved_game(this, m_context->get_adventure_map(), saved_combat);
}

static t_external_string const k_text_not_a_hero("not_a_hero.misc");

// Lets the acting hero look and fight like one of the two cheat models.
static void hero_model_cheat(t_battlefield& battlefield, t_cheating_state state)
{
	if (battlefield.get_state() != k_combat_state_player_turn)
		return;

	t_combat_creature* creature = battlefield.get_acting_creature();
	t_hero*            hero = creature->get_hero();

	if (hero == NULL)
	{
		ok_dialog(k_text_not_a_hero);
		return;
	}

	t_cached_ptr<t_combat_actor_model> model;

	switch (state)
	{
		case k_cheating_adam:
			model = get_adam_model(battlefield.get_model_scale());
			break;
		case k_cheating_jack:
			model = get_jack_model(battlefield.get_model_scale());
			break;
	}
	creature->set_cheating(state);
	battlefield.change_model(*creature, model);
}

bool t_combat_window::menu_click(i32 item)
{
	bool is_defender = m_battlefield->get_acting_creature()->get_controller();

	switch (item)
	{
		case k_menu_new_game:
			new_game();
			return true;
		case k_menu_load_game:
			load_game();
			return true;
		case k_menu_save_game:
			save_game();
			return true;
		case k_menu_quit:
			quit();
			return true;
	}
	if (!m_context->get_adventure_map()->is_network())
	{
		switch (item)
		{
			case k_cheat_lose_combat:
				if (is_defender)
					force_combat_termination(k_combat_result_defender_defeated);
				else
					force_combat_termination(k_combat_result_attacker_defeated);
				return true;
			case k_cheat_win_combat:
				if (is_defender)
					force_combat_termination(k_combat_result_attacker_defeated);
				else
					force_combat_termination(k_combat_result_defender_defeated);
				return true;
			case k_cheat_win_scenario:
			case k_cheat_lose_scenario:
			{
				t_counted_ptr<t_combat_window> self = this;
				t_adventure_frame*             frame = m_context->get_adventure_frame();

				if (frame != NULL)
					frame->game_over(item == k_cheat_win_scenario ? k_game_over_won : k_game_over_lost,
                      frame->get_map()->get_local_player().get_team(), true);
				return true;
			}
			case k_cheat_tatooed_white_trash:
				hero_model_cheat(*m_battlefield, k_cheating_adam);
				return true;
			case k_cheat_old_man_jack:
				hero_model_cheat(*m_battlefield, k_cheating_jack);
				return true;
		}
	}
	return t_window::menu_click(item);
}

void t_combat_window::options_click(t_button*)
{
	t_counted_ptr<t_combat_window>         self = this;
	t_counted_ptr<t_dialog_combat_options> dialog;

	dialog = new t_dialog_combat_options(this);
	dialog->run_modal();
	if (is_open())
	{
		if (get_show_combat_movement_shading() && m_battlefield->get_movement_shading_creature() != NULL)
			m_battlefield->show_movement_shading(m_battlefield->get_movement_shading_creature());
		else
			m_battlefield->hide_movement_shading();
		m_battlefield_window->show_combat_grid(get_show_combat_grid());
	}
}

// Retail bug: options_click asks after its dialog whether the window is still open, this function
// and surrender_click do not. If the attacker leaves a network game while the defender still has
// the question before him, net_drop_player closes the window and there is no battlefield any more;
// "yes" then uses it all the same.
void t_combat_window::retreat_click(t_button*)
{
	bool        is_defender = m_battlefield->get_acting_side();
	std::string text;
#if HOMM4_FIX_BUGS
	t_counted_ptr<t_combat_window> self = this; // the window may close while the question stands
#endif

	if (m_battlefield->can_retreat(is_defender, &text))
	{
		if (yes_no_dialog(text, true))
		{
#if HOMM4_FIX_BUGS
			if (!is_open())
				return;
#endif
			net_send_retreat();
			if (is_defender)
				force_combat_termination(k_combat_result_defender_retreated);
			else
				force_combat_termination(k_combat_result_attacker_retreated);
		}
	}
	else
		ok_dialog(text);
}

void t_combat_window::surrender_click(t_button*)
{
	bool        is_defender = m_battlefield->get_acting_side();
	std::string text;

	if (!m_battlefield->can_surrender(is_defender, &text))
	{
		ok_dialog(text);
		return;
	}
#if HOMM4_FIX_BUGS
	t_counted_ptr<t_combat_window> self = this; // the window may close while the question stands
#endif
	if (yes_no_dialog(text, true))
	{
#if HOMM4_FIX_BUGS
		if (!is_open())
			return;
#endif
		if (is_networked_combat() && !net_request_surrender())
			return;
		m_battlefield->surrender();
	}
}

void t_combat_window::wait_click(t_button*)
{
	if (m_is_networked_combat)
	{
		t_counted_ptr<t_network_message> message = new t_network_message(k_message_wait);

		get_network_manager()->send(get_remote_opponent_player_id(), message);
	}
	m_battlefield->wait_action();
}

void t_combat_window::enable_all_buttons(bool enabled)
{
	i32 i;

	m_auto_combat_button->enable(enabled);
	m_cancel_spell_button->enable(enabled);
	m_cast_spell_button->enable(enabled);
	m_defend_button->enable(enabled);
	m_options_button->enable(enabled);
	m_retreat_button->enable(enabled);
	m_surrender_button->enable(enabled);
	m_wait_button->enable(enabled);
	for (i = 0; i < k_combat_cursor_mode_count; i++)
		m_cursor_mode_buttons[i]->enable(enabled);
}

void t_combat_window::enable_cast_spell(bool enabled)
{
	m_cast_spell_button->enable(enabled);
}

void t_combat_window::enable_cancel_spell(bool enabled)
{
	m_cancel_spell_button->enable(enabled);
}

void t_combat_window::enable_options(bool enabled)
{
	m_options_button->enable(enabled);
}

void t_combat_window::enable_wait(bool enabled)
{
	m_wait_button->enable(enabled);
}

void t_combat_window::enable_auto_combat(bool enabled)
{
	m_auto_combat_button->enable(enabled);
}

void t_combat_window::show_cancel_spell_button(bool is_shown)
{
	m_cast_spell_button->set_visible(!is_shown);
	m_cancel_spell_button->set_visible(is_shown);
}

static void kill_creatures(t_battlefield& battlefield, bool defender)
{
	t_combat_creature_list::iterator it = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();

	for (; it != end; ++it)
	{
		t_combat_creature& creature = **it;

		if (creature.belongs_to_defender() != defender)
			continue;
		creature.set_number(0);
	}
}

void t_combat_window::force_combat_termination(t_combat_result result)
{
	if (result == k_combat_result_attacker_defeated)
		kill_creatures(*m_battlefield, false);
	if (result == k_combat_result_defender_defeated)
		kill_creatures(*m_battlefield, true);
	set_result(result);
	m_battlefield->end_combat();

	t_termination_listener_list::iterator it;
	t_termination_listener_list::iterator next;

	for (it = m_termination_listeners.begin(); it != m_termination_listeners.end(); it = next)
	{
		next = it;
		++next;
		(*it)->on_combat_terminated();
	}
}

void t_combat_window::on_close()
{
	stop_music();
	m_ready_creature = NULL;
	m_battlefield = NULL;
	if (m_is_message_processor)
	{
		get_network_manager()->remove_message_processor(this);
		m_is_message_processor = false;
	}

	t_adventure_frame*      frame = m_context->get_adventure_frame();
	t_adventure_map_window* window = NULL;

	if (frame != NULL)
		window = frame->get_map_window();
	if (window != NULL)
		window->enable_animation(show_adventure_animations());
	if (g_cheats_window != NULL && g_cheats_window->is_open())
		g_cheats_window->close();
	g_cheats_window = NULL;
}

t_counted_ptr<t_army> t_combat_window::get_new_army_ptr()
{
	return m_new_army;
}

void t_combat_window::set_new_army_ptr(t_counted_ptr<t_army>& army)
{
	m_new_army = army;
}

// The keys of the combat. The chat key opens and closes the chat if the game has one, F4
// switches the full screen, F10 the shading of the movement and a key from the texts the grid;
// Tab opens the input for cheats, but in a network game it only closes one that is open.
// F5, F6 and F7 choose the attack hand to hand, the move and the spell, and F8 the shot if the
// creature can shoot, else strike and return if it has that. F9, the arrows up and down and 8
// and 2 of the keypad are taken and do nothing.
bool t_combat_window::key_down(t_key_event event)
{
	if (event.check_key_event(g_chat_key))
	{
		t_counted_ptr<t_chat_processor> processor = m_context->get_adventure_frame()->get_chat_processor();

		if (processor != NULL)
		{
			if (m_chat_window == NULL)
				m_chat_window = new t_chat_window(this, processor);
			else
			{
				m_chat_window->close();
				m_chat_window = NULL;
			}
		}
		return true;
	}
	if (event.check_key_event(k_key_tab))
	{
		if (g_cheats_window != NULL && g_cheats_window->is_open())
			g_cheats_window->close();
		if (m_context->get_adventure_map()->is_network())
			return true;
		g_cheats_window = NULL;
		g_cheats_window = new t_dialog_cheat(this, m_context->get_adventure_map());
		return true;
	}
	if (event.check_key_event(k_key_f4))
	{
		toggle_fullscreen();
		return true;
	}
	if (event.check_key_event(k_key_f5))
		m_battlefield->set_cursor_mode(k_combat_cursor_mode_melee);
	else if (event.check_key_event(k_key_f6))
		m_battlefield->set_cursor_mode(k_combat_cursor_mode_move);
	else if (event.check_key_event(k_key_f7))
		m_battlefield->set_cursor_mode(k_combat_cursor_mode_spell);
	else if (event.check_key_event(k_key_f8))
	{
		t_combat_creature* creature = m_battlefield->get_acting_creature();

		if (creature != NULL)
		{
			if (m_battlefield->can_shoot(*creature))
				m_battlefield->set_cursor_mode(k_combat_cursor_mode_ranged);
			else if (creature->has_ability(k_ability_strike_and_return))
				m_battlefield->set_cursor_mode(k_combat_cursor_mode_strike_and_return);
		}
	}
	else if (event.check_key_event(k_key_f9))
		return true;
	else if (event.check_key_event(k_key_f10))
	{
		set_show_combat_movement_shading(!get_show_combat_movement_shading());
		if (get_show_combat_movement_shading() && m_battlefield->get_movement_shading_creature() != NULL)
			m_battlefield->show_movement_shading(m_battlefield->get_movement_shading_creature());
		else
			m_battlefield->hide_movement_shading();
		return true;
	}
	else if (event.code == k_key_up || event.code == k_key_down || event.code == k_keypad_8 || event.code == k_keypad_2)
		return true;
	else if (event.code == k_hot_key_combat_grid_toggle.c_str()[0])
	{
		set_show_combat_grid(!get_show_combat_grid());
		m_battlefield_window->show_combat_grid(get_show_combat_grid());
	}
	return t_window::key_down(event);
}

static t_external_string const k_text_communications_failure("multiplayer_msg_communications_failure");

void t_combat_window::show_communications_failure()
{
	ok_dialog(k_text_communications_failure, false);
}

// Retail bug: k_message_skip_creature_id is not among the messages, so process_action_messages
// never sees one. If a summoned creature finds no room, the two computers number the creatures
// differently from then on, and get different random numbers.
bool t_combat_window::process_message(t_counted_ptr<t_network_message> message)
{
	t_network_message_type type = message->get_type();

	switch (type)
	{
		case k_message_chat:
			if (type == k_message_chat && m_chat_window == NULL)
				get_dialog_sound(k_dialog_sound_cyclops_melee)->play(get_sound_volume());
			return false;
		case k_message_player_left:
			net_drop_player(message);
			return false;
		case k_message_no_retreat:
			m_declined_retreat = true;
			return false;
		case k_message_action_started:
		case k_message_first_action_received:
		case k_message_begin_move:
		case k_message_begin_ranged_attack:
		case k_message_move_to_attack:
		case k_message_cast_spell:
		case k_message_wait:
		case k_message_defend:
		case k_message_auto_combat_on:
		case k_message_auto_combat_off:
		case k_message_retreat:
		case k_message_request_surrender:
			m_pending_messages.push_back(message);
			return true;
	}
	return false;
}

void t_combat_window::message_processed()
{
	if (m_battlefield == NULL)
		return;
	if (m_battlefield->get_state() == k_combat_state_turn_start)
		process_start_messages();
	if (m_battlefield != NULL && m_battlefield->get_state() == k_combat_state_remote_turn)
		process_action_messages();
}

void t_combat_window::process_start_messages()
{
	try
	{
		t_counted_ptr<t_combat_window> self = this;

		while (is_open() && m_battlefield->get_state() == k_combat_state_turn_start && m_pending_messages.size() != 0)
		{
			t_counted_ptr<t_network_message> message = m_pending_messages.front();

			message->reset_for_read();
			switch (message->get_type())
			{
				case k_message_action_started:
					m_pending_messages.pop_front();
					net_action_started(message);
					break;
				case k_message_first_action_received:
					m_pending_messages.pop_front();
					net_first_action_received(message);
					break;
				case k_message_auto_combat_off:
					m_pending_messages.pop_front();
					net_auto_combat_off(message);
					break;
				default:
					return;
			}
		}
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
		show_communications_failure();
	}
}

// Carries out what the player at the other machine did, message by message, while it is that
// player's turn: moves, attacks, spells, waiting, defending, auto combat, retreat and the
// request to surrender. It stops before a message that starts an action or ends auto combat,
// which the start of a turn reads, and puts a request to surrender back while dialogs have to
// wait. It never runs inside itself, and an unknown message or one that cannot be read shows
// the text about failed communications.
void t_combat_window::process_action_messages()
{
	try
	{
		t_counted_ptr<t_combat_window> self = this;
		static bool is_running = false;

		if (is_running)
			return;

		t_flag_guard guard(is_running);

		while (true)
		{
			if (!is_open())
				return;
			if (m_battlefield->get_state() != k_combat_state_remote_turn)
				return;
			if (m_pending_messages.size() == 0)
				return;

			t_counted_ptr<t_network_message> message = m_pending_messages.front();

			message->reset_for_read();

			t_network_message_type type = message->get_type();

			if (type == k_message_action_started || type == k_message_auto_combat_off)
				return;
			if (m_battlefield->has_creature_dialog())
				m_battlefield->close_creature_dialog();
			m_pending_messages.pop_front();
			switch (type)
			{
				case k_message_begin_move:
					net_begin_move(message);
					break;
				case k_message_begin_ranged_attack:
					net_begin_ranged_attack(message);
					break;
				case k_message_move_to_attack:
					net_move_to_attack(message);
					break;
				case k_message_cast_spell:
					net_cast_spell(message);
					break;
				case k_message_wait:
					m_battlefield->wait_action();
					break;
				case k_message_defend:
					m_battlefield->defend();
					break;
				case k_message_auto_combat_on:
					m_battlefield->set_auto_combat(false, true);
					break;
				case k_message_retreat:
					net_retreat(message);
					break;
				case k_message_request_surrender:
					if (m_battlefield->is_dialog_delay())
					{
						m_pending_messages.push_front(message);
						return;
					}
					net_surrender_requested(message);
					break;
				case k_message_skip_creature_id:
					m_battlefield->get_new_battlefield_id();
					break;
				case k_message_first_action_received:
					net_first_action_received(message);
					break;
				default:
					show_communications_failure();
					break;
			}
		}
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
		show_communications_failure();
	}
}

// While the other computer decides whether its army retreats.
void t_combat_window::process_retreat_messages()
{
	try
	{
		t_counted_ptr<t_combat_window> self = this;

		if (!is_open())
			return;
		if (m_battlefield->get_state() != k_combat_state_computer_turn)
			return;
		if (m_pending_messages.size() == 0)
			return;

		t_counted_ptr<t_network_message> message = m_pending_messages.front();

		message->reset_for_read();
		switch (message->get_type())
		{
			case k_message_retreat:
				m_pending_messages.pop_front();
				net_retreat(message);
				break;
			case k_message_request_surrender:
				m_pending_messages.pop_front();
				net_surrender_requested(message);
				break;
			default:
				return;
		}
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
		show_communications_failure();
	}
}

static t_external_string const k_text_remote_opponent_dropped("remote_combat_opponent_dropped.combat");
static t_external_string const k_text_networked_opponent_dropped("networked_combat_opponent_dropped.combat");

void t_combat_window::net_drop_player(t_network_message* message)
{
	u32                  player_id = get<u32>(*message);
	t_counted_ptr<t_combat_window> self = this;

	if (player_id != m_remote_opponent_player_id)
		return;
	if (is_remote_combat())
	{
		ok_dialog(k_text_remote_opponent_dropped, false);
		close();
		return;
	}
	if (is_networked_combat())
	{
		bool is_defending = !is_remote_combat();

		ok_dialog(k_text_networked_opponent_dropped, false);
		m_is_networked_combat = false;
		m_battlefield->lost_remote_player(is_defending);
	}
}

// t_battlefield counts the actions from 1. The first one waits for an answer of its own.
static u32 const k_first_action_id = 1;

void t_combat_window::net_send_action_started(u32 action_id)
{
	if (!m_is_networked_combat)
		return;
	try
	{
		t_counted_ptr<t_network_message> message = new t_network_message(k_message_action_started);

		put(*message, action_id);
		if (action_id != k_first_action_id && is_local(m_battlefield->get_acting_creature()->get_controller()))
			put<i32>(*message, m_battlefield->get_random().get_seed());
		if (!get_network_manager()->send(get_remote_opponent_player_id(), message))
			show_communications_failure();
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
		show_communications_failure();
	}
}

void t_combat_window::net_action_started(t_network_message* message)
{
	u32 action_id = get<u32>(*message);

	if (action_id == k_first_action_id)
		net_send_first_action_received();
	else if (!is_local(m_battlefield->get_acting_creature()->get_controller()))
	{
		i32 seed = get<i32>(*message);

		m_battlefield->set_random_seed(seed);
	}
	m_battlefield->remote_action_started(action_id);
}

void t_combat_window::net_send_first_action_received()
{
	if (!m_is_networked_combat)
		return;
	try
	{
		t_counted_ptr<t_network_message> message = new t_network_message(k_message_first_action_received);

		if (!get_network_manager()->send(get_remote_opponent_player_id(), message))
			show_communications_failure();
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
		show_communications_failure();
	}
}

void t_combat_window::net_first_action_received(t_network_message* message)
{
	m_battlefield->remote_action_started(k_first_action_id);
}

void t_combat_window::net_send_begin_move(t_map_point_2d const& position)
{
	if (!m_is_networked_combat)
		return;
	try
	{
		t_counted_ptr<t_network_message> message = new t_network_message(k_message_begin_move);
		bool                             is_sent;

		put(*message, position);
		is_sent = get_network_manager()->send(get_remote_opponent_player_id(), message);
		if (!is_sent)
			show_communications_failure();
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
		show_communications_failure();
	}
}

void t_combat_window::net_begin_move(t_network_message* message)
{
	t_map_point_2d position;

	position = get<t_map_point_2d>(*message);
	m_battlefield->begin_move(position);
}

void t_combat_window::net_send_begin_ranged_attack(t_combat_target const& target)
{
	if (!m_is_networked_combat)
		return;
	try
	{
		t_counted_ptr<t_network_message> message = new t_network_message(k_message_begin_ranged_attack);
		bool                             is_sent;

		if (!target.write(*message))
			show_communications_failure();
		is_sent = get_network_manager()->send(get_remote_opponent_player_id(), message);
		if (!is_sent)
			show_communications_failure();
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
		show_communications_failure();
	}
}

void t_combat_window::net_begin_ranged_attack(t_network_message* message)
{
	t_combat_target target;

	if (target.read(*message, *m_battlefield))
	{
		if (!m_battlefield->begin_ranged_attack(target))
			show_communications_failure();
	}
	else
		show_communications_failure();
}

void t_combat_window::net_send_move_to_attack(t_combat_target const& target, t_map_point_2d const& position, bool returns)
{
	if (!m_is_networked_combat)
		return;
	try
	{
		t_counted_ptr<t_network_message> message = new t_network_message(k_message_move_to_attack);

		if (!target.write(*message))
			show_communications_failure();
		*message << position;
		put(*message, returns);
		if (!get_network_manager()->send(get_remote_opponent_player_id(), message))
			show_communications_failure();
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
		show_communications_failure();
	}
}

void t_combat_window::net_move_to_attack(t_network_message* message)
{
	t_combat_target target;

	if (!target.read(*message, *m_battlefield))
	{
		show_communications_failure();
		return;
	}

	t_map_point_2d position;
	bool           returns;

	*message >> position;
	returns = get<bool>(*message);
	m_battlefield->move_to_attack(target.get_object(), position, returns);
}

void t_combat_window::net_send_auto_combat()
{
	if (!m_is_networked_combat)
		return;
	try
	{
		t_counted_ptr<t_network_message> message;

		if (m_auto_combat_button->is_pressed())
			message = new t_network_message(k_message_auto_combat_on);
		else
			message = new t_network_message(k_message_auto_combat_off);
		if (!get_network_manager()->send(get_remote_opponent_player_id(), message))
			show_communications_failure();
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
		show_communications_failure();
	}
}

void t_combat_window::net_auto_combat_off(t_network_message* message)
{
	m_battlefield->set_auto_combat(false, false);
}

void t_combat_window::net_cast_spell(t_network_message* message)
{
	t_spell         spell = t_spell(get<u16>(*message));
	bool            from_artifact = get<bool>(*message);
	t_artifact_slot slot;
	i32             backpack_index;

	if (from_artifact)
	{
		slot = t_artifact_slot(get<i8>(*message));
		backpack_index = get<i32>(*message);
	}

	u16             count = get<u16>(*message);
	std::list<t_combat_target> targets;

	while (count != 0)
	{
		t_combat_target target;

		if (!target.read(*message, *m_battlefield))
		{
			show_communications_failure();
			return;
		}
		targets.push_back(target);
		count--;
	}

	t_counted_ptr<t_combat_spell> combat_spell = create_combat_spell(*m_battlefield, spell);

	if (combat_spell != NULL)
	{
		if (from_artifact)
			combat_spell->set_artifact(slot, backpack_index);
		m_battlefield->set_spell(combat_spell);
		combat_spell->begin_remote_casting(targets);
	}
	else
		show_communications_failure();
}

void t_combat_window::net_send_retreat()
{
	if (!m_is_networked_combat)
		return;
	try
	{
		t_counted_ptr<t_network_message> message = new t_network_message(k_message_retreat);

		if (!get_network_manager()->send(get_remote_opponent_player_id(), message))
			show_communications_failure();
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
		show_communications_failure();
	}
}

void t_combat_window::net_retreat(t_network_message* message)
{
	bool opponent_is_defender = !m_is_remote_combat;

	if (opponent_is_defender)
		force_combat_termination(k_combat_result_defender_retreated);
	else
		force_combat_termination(k_combat_result_attacker_retreated);
}

bool t_combat_window::net_request_surrender()
{
	try
	{
		t_surrender_request_listener     listener(m_remote_opponent_player_id);
		t_counted_ptr<t_network_message> message = new t_network_message(k_message_request_surrender);

		if (!get_network_manager()->send(get_remote_opponent_player_id(), message))
		{
			show_communications_failure();
			return true;
		}

		bool          is_defender = m_is_remote_combat || !m_is_networked_combat;
		t_hero const* hero;
		t_skill       skill;

		if (m_battlefield->can_force_surrender(is_defender, hero, skill))
			return true;
		listener.wait_for_answer();
		if (listener.is_accepted())
			return true;
		ok_dialog(k_text_surrender_refused);
		return false;
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
		show_communications_failure();
	}
	return true;
}

// Retail bug: the other player may leave the game while the question stands here. For the defender
// the window is closed then, as in retreat_click. For the attacker the computer plays on for the
// one who left, and "yes" means the side whose turn it is by then: that can be the attacker
// himself, who then surrenders and pays.
void t_combat_window::net_surrender_requested(t_network_message* message)
{
	bool is_defender = !m_is_remote_combat;
	bool was_forced;
	bool is_accepted = request_surrender(*m_battlefield, is_defender, was_forced);

	if (!was_forced)
	{
		t_counted_ptr<t_network_message> answer = new t_network_message(k_message_surrender_answer);

		put(*answer, is_accepted);
		if (!get_network_manager()->send(message->get_sender_id(), answer))
			show_communications_failure();
	}
	if (is_accepted)
		m_battlefield->surrender();
}

void t_combat_window::net_send_skip_creature_id()
{
	try
	{
		if (m_is_networked_combat)
		{
			t_counted_ptr<t_network_message> message = new t_network_message(k_message_skip_creature_id);

			if (!get_network_manager()->send(get_remote_opponent_player_id(), message))
				show_communications_failure();
		}
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
		show_communications_failure();
	}
}

void t_combat_window::add_termination_listener(t_combat_termination_listener* listener)
{
	m_termination_listeners.push_back(listener);
}

void t_combat_window::remove_termination_listener(t_combat_termination_listener* listener)
{
	t_termination_listener_list::iterator it = m_termination_listeners.begin();
	t_termination_listener_list::iterator next;

	while (it != m_termination_listeners.end())
	{
		next = it;
		++next;
		if (*it == listener)
			m_termination_listeners.erase(it);
		it = next;
	}
}
