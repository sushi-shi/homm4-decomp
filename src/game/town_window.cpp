// The window of a town.
#include "precompiled.h"

#include <assert.h>

#include "town_window.h"

#include "abbreviate_number.h"
#include "abstract_resource_cache.h"
#include "adjusted_animation_cache.h"
#include "adjusted_bitmap_cache.h"
#include "adv_shipyard.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "animated_window.h"
#include "army.h"
#include "army_dialog_base.h"
#include "basic_dialog.h"
#include "bitmap_group.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "bitmap_layer_window.h"
#include "blacksmith_window.h"
#include "blended_bitmap_window.h"
#include "building_traits.h"
#include "button.h"
#include "button_cache.h"
#include "buy_building_window.h"
#include "castle_window.h"
#include "chat_window.h"
#include "cheat_commands.h"
#include "creature_array.h"
#include "creature_array_window.h"
#include "creature_rings.h"
#include "creature_traits.h"
#include "default_heroes.h"
#include "dialog_caravan_arrivals.h"
#include "dialog_caravan_creation.h"
#include "dialog_caravan_initial.h"
#include "dialog_caravan_view.h"
#include "dialog_cheat.h"
#include "dialog_choose_lord.h"
#include "dialog_creature_portal.h"
#include "dialog_mana_vortex.h"
#include "elements_of.h"
#include "enum_operators.h"
#include "external_string.h"
#include "font.h"
#include "foreign_creature_array_window_controls.h"
#include "format_string.h"
#include "game_application.h"
#include "handler.h"
#include "hero.h"
#include "hero_class_properties.h"
#include "hero_keyword_replacer.h"
#include "hire_hero_dialog.h"
#include "idle_processor.h"
#include "interface_help.h"
#include "key_code.h"
#include "key_event.h"
#include "mage_guild_window.h"
#include "main_window.h"
#include "material_array.h"
#include "music.h"
#include "network_manager.h"
#include "network_message.h"
#include "options.h"
#include "player.h"
#include "portrait_size.h"
#include "progress_bar_dialog.h"
#include "progress_handler.h"
#include "recruit_dialog.h"
#include "replace_keywords.h"
#include "scale_bitmap.h"
#include "scaled_animation_cache.h"
#include "screen_resolution.h"
#include "scroll_menu.h"
#include "scrollbar.h"
#include "seminary_window.h"
#include "simple_dialog.h"
#include "skeleton_transformer_window.h"
#include "skill_properties.h"
#include "sound.h"
#include "sound_cache.h"
#include "sound_configurations.h"
#include "standard_fonts.h"
#include "terrain.h"
#include "text_window.h"
#include "tile_size.h"
#include "toggle_button.h"
#include "town.h"
#include "town_drawing.h"
#include "town_list_window.h"
#include "town_prison_window.h"
#include "town_type.h"
#include "windows_game.h"

#include <algorithm>
#include <list>
#include <string.h>
#include <string>
#include <vector>

DATA_AT(0x00ad09f0)
t_button_cache g_divide_button("button.split");
DATA_AT(0x00ad09e0)
t_button_cache g_divide_single_button("button.split_single");
DATA_AT(0x00ad09d0)
extern t_button_cache const k_move_garrison_down_button("button.move_garrison_down");
DATA_AT(0x00ad09c0)
extern t_button_cache const k_move_up_button("button.move_up");
DATA_AT(0x00ad09a8)
extern t_external_string const k_buy_creatures_not_owner("town.buy_creatures_not_owner");
DATA_AT(0x00ad0990)
extern t_external_string const k_buy_building_not_owner("town.buy_building_not_owner");
DATA_AT(0x00ad0988)
t_bitmap_group_cache g_interface_800("town.0800");
DATA_AT(0x00ad0980)
t_bitmap_group_cache g_interface_1024("town.1024");
DATA_AT(0x00ad0978)
t_bitmap_group_cache g_interface_1280("town.1280");

namespace
{
	DATA_AT(0x00ad0960)
	t_external_string const k_hot_key_purchase_building("purchase_building.hot_keys");
	DATA_AT(0x00ad0948)
	t_external_string const k_hot_key_hire_hero("hire_hero.hot_keys");
	DATA_AT(0x00ad0930)
	t_external_string const k_hot_key_recruit_creature("recruit_creature.hot_keys");
	DATA_AT(0x00ad0918)
	t_external_string const k_hot_key_mage_guild("mage_guild.hot_keys");
	DATA_AT(0x00ad0900)
	t_external_string const k_hot_key_split_creatures("split_creatures.hot_keys");
	DATA_AT(0x00ad08e8)
	t_external_string const k_hot_key_lordship("lordship.hot_keys");
	DATA_AT(0x00ad08d0)
	t_external_string const k_hot_key_view_caravan("view_caravan_town.hot_keys");
	DATA_AT(0x00ad08b8)
	t_external_string const k_hot_key_marketplace("marketplace.hot_keys");

	DATA_AT(0x00ad08b0)
	t_counted_ptr<t_dialog_cheat> g_cheats_window;
	DATA_AT(0x00ad08a8)
	t_sound_cache g_current_music; // Dead in retail (never read): what played before the music of the town

	int const k_highlight_brightness = 384; // in parts of 256
	int const k_mage_guild_count = 5;

	// Begins the music of the town.
	VA(0x008aad20, 0x38b)
	void set_town_music(t_town_type type)
	{
		DATA_AT(0x00ad0870)
		static t_sound_cache const k_music[k_town_type_count] = {
			t_sound_cache("town.life"),  t_sound_cache("town.order"),  t_sound_cache("town.death"),
			t_sound_cache("town.chaos"), t_sound_cache("town.nature"), t_sound_cache("town.might"),
		};

		g_current_music = get_music_playing();
		assert(type >= 0 && type < k_town_type_count);
		play_music(k_music[type]);
	}

	// What lies behind the buildings, for each kind of town on each terrain.
	class t_backdrop_caches
	{
	public:
		t_backdrop_caches(double scale);

		t_bitmap_group_cache* operator[](t_town_type town)
		{
			return m_caches[town];
		}
		double get_scale() const
		{
			return m_scale;
		}

	private:
		double               m_scale;
		t_bitmap_group_cache m_caches[k_town_type_count][k_terrain_count];
	}; // SIZE(t_backdrop_caches, 0x398)

	// The image with the buildings of a town, which remembers where the layers stood
	// before it was made smaller.
	class t_layout_cache_data : public t_bitmap_group_cache_data
	{
	public:
		t_layout_cache_data(std::string const& name, double scale)
			: t_bitmap_group_cache_data(name)
		{
			m_scale = scale;
		}

		t_screen_point get_unscaled_origin(std::string const& name) const;

	private:
		struct t_layer_origin
		{
			std::string    name;
			t_screen_point origin;
		}; // SIZE(t_layer_origin, 0x18)

		struct t_find_origin
		{
			bool operator()(t_layer_origin const& layer, std::string const& name)
			{
				return stricmp(layer.name.c_str(), name.c_str()) < 0;
			}
		};

		virtual t_bitmap_group* do_read(std::streambuf& stream, t_progress_handler* handler);

		std::vector<t_layer_origin> m_origins; // sorted by name
		double                      m_scale;
	}; // SIZE(t_layout_cache_data, 0x60)

	class t_layout_cache : public t_bitmap_group_cache
	{
	public:
		t_layout_cache()
		{
		}
		t_layout_cache(std::string const& name, double scale)
		{
			m_layout_data = new t_layout_cache_data(name, scale);
			set(m_layout_data);
		}

		t_screen_point get_unscaled_origin(std::string const& name) const
		{
			return m_layout_data->get_unscaled_origin(name);
		}

	private:
		t_layout_cache_data* m_layout_data;
	}; // SIZE(t_layout_cache, 0xc)

	// The buildings of all kinds of towns, and the brighter ones for the building under the mouse.
	class t_layout_array
	{
	public:
		t_layout_array(double scale);

		t_layout_cache get_cache(t_town_type type) const
		{
			return m_caches[type];
		}
		VA(0x008b6b50, 0x25)
		t_cached_ptr<t_bitmap_group> get_highlight(t_town_type type) const
		{
			return m_highlights[type].get();
		}
		double get_scale() const
		{
			return m_scale;
		}

	private:
		t_layout_cache          m_caches[k_town_type_count];
		t_adjusted_bitmap_cache m_highlights[k_town_type_count];
		double                  m_scale;
	}; // SIZE(t_layout_array, 0x80)

	// The buildings that move.
	class t_town_animation_array
	{
	public:
		t_town_animation_array(double scale);

		t_scaled_animation_cache get_cache(t_town_type type, t_town_building building) const
		{
			return m_caches[type][building];
		}
		t_adjusted_animation_cache get_highlight(t_town_type type, t_town_building building) const
		{
			return m_highlights[type][building];
		}
		double get_scale() const
		{
			return m_scale;
		}

	private:
		double                     m_scale;
		t_scaled_animation_cache   m_caches[k_town_type_count][k_town_building_count];
		t_adjusted_animation_cache m_highlights[k_town_type_count][k_town_building_count];
	}; // SIZE(t_town_animation_array, 0x1838)

	// Lets buildings appear and vanish.
	class t_animator : public t_idle_processor
	{
	public:
		t_animator(t_town_window* window);

		virtual void on_idle();

	private:
		t_town_window* m_window;
	}; // SIZE(t_animator, 0x20)

	// Finds the army of the player that stands at the town, if possible the one
	// that was in it before.
	class t_visiting_army_selector
	{
	public:
		t_army* choose_visiting_army(t_town* town);

	private:
		void choose_visiting_army_helper(t_adv_map_point const& trigger_point, t_adv_map_point const& point, bool& stop);

		t_adventure_map* m_map;
		t_town*          m_town;
		t_army*          m_army;
	};
}

// The pictures of the towns are made for the widest screen.
double const get_scale_factor()
{
	return get_main_window_rect().width() / 1280.0;
}

VA(0x008ab0d0, 0x270)
t_backdrop_caches::t_backdrop_caches(double scale)
{
	std::string    name;
	t_town_type    town;
	t_terrain_type terrain;

	m_scale = scale;
	for (town = t_town_type(0); town < k_town_type_count; enum_incr(town))
	{
		for (terrain = k_terrain_grass; terrain <= k_terrain_subterranean; enum_incr(terrain))
		{
			name = "town.";
			name += k_town_keyword[town];
			name += ".";
			name += k_terrain_keyword[terrain];
			m_caches[town][terrain] = t_bitmap_group_cache(name, scale);
		}
		while (terrain < k_terrain_count)
		{
			m_caches[town][terrain] = m_caches[town][k_terrain_grass];
			enum_incr(terrain);
		}
		m_caches[town][k_terrain_water] = m_caches[town][k_terrain_sand];
		m_caches[town][k_terrain_river] = m_caches[town][k_terrain_sand];
		m_caches[town][k_terrain_lava] = m_caches[town][k_terrain_volcanic];
		m_caches[town][k_terrain_ice] = m_caches[town][k_terrain_snow];
	}
}

VA(0x008ab340, 0x276)
t_layout_array::t_layout_array(double scale)
{
	std::string name;
	t_town_type town;

	m_scale = scale;
	for (town = t_town_type(0); town < k_town_type_count; enum_incr(town))
	{
		name = "town.";
		name += k_town_keyword[town];
		name += ".layout";
		m_caches[town] = t_layout_cache(name, scale);
		m_highlights[town] = t_adjusted_bitmap_cache(m_caches[town], k_highlight_brightness);
	}
}

VA(0x008ab800, 0x2ef)
t_town_animation_array::t_town_animation_array(double scale)
{
	std::string     name;
	std::string     prefix;
	t_town_type     town;
	t_town_building building;

	m_scale = scale;
	for (town = t_town_type(0); town < k_town_type_count; enum_incr(town))
	{
		prefix = "town.";
		prefix += k_town_keyword[town];
		prefix += ".";
		for (building = t_town_building(0); building < k_town_building_count; enum_incr(building))
		{
			if (!is_legal(town, building) && building != k_building_grail)
				continue;
			name = prefix;
			name += get_traits(town, building).layer_name;
			m_caches[town][building] = t_scaled_animation_cache(name, scale);
			m_highlights[town][building] = t_adjusted_animation_cache(m_caches[town][building], k_highlight_brightness);
		}
	}
}

// The name has to be there: a missing one gets the place of the next layer.
VA(0x008abb90, 0xad)
t_screen_point t_layout_cache_data::get_unscaled_origin(std::string const& name) const
{
	std::vector<t_layer_origin>::const_iterator origin = std::lower_bound(m_origins.begin(), m_origins.end(), name,
	                                                                      t_find_origin());

	if (origin == m_origins.end())
		return t_screen_point(0, 0);
	return origin->origin;
}

VA(0x008abc40, 0x20b)
t_bitmap_group* t_layout_cache_data::do_read(std::streambuf& stream, t_progress_handler* handler)
{
	t_bitmap_group*   result = NULL;
	t_bitmap_group_24 group;

	if (group.read(stream, handler))
	{
		// Evidence: the function calls get_main_window_rect and does nothing with the result.
		t_screen_rect window_rect = get_main_window_rect(); // Dead in retail (never read)

		if (m_origins.size() == 0)
		{
			t_bitmap_group_24::iterator layer = group.begin();
			t_layer_origin              origin;

			while (layer != group.end())
			{
				origin.name = layer->get_name();
				origin.origin = layer->get_rect().top_left();
				m_origins.push_back(origin);
				layer++;
			}
		}
		if (m_scale == 1.0)
			result = new t_bitmap_group(group);
		else
		{
			result = new t_bitmap_group;
			scale_group(group, *result, m_scale);
		}
	}
	return result;
}

t_animator::t_animator(t_town_window* window)
	: t_idle_processor(0, 50), m_window(window)
{
}

VA(0x008abe50, 0x8)
void t_animator::on_idle()
{
	m_window->do_fade();
}

VA(0x008abe60, 0xb6)
t_army* t_visiting_army_selector::choose_visiting_army(t_town* town)
{
	m_map = town->get_map();
	m_town = town;
	m_army = NULL;
	if (!same_team(m_town->get_owner(), &m_map->get_local_player()))
		return NULL;

	t_adv_map_point point;

	town->scan_adjacent_spaces(bound_handler(*this, &t_visiting_army_selector::choose_visiting_army_helper), point);
	return m_army;
}

VA(0x008abf20, 0x175)
void t_visiting_army_selector::choose_visiting_army_helper(t_adv_map_point const& trigger_point,
                                                           t_adv_map_point const& point, bool& stop)
{
	t_adventure_tile const& tile = m_map->get_adv_tile(trigger_point);
	int const*              trigger = tile.triggers_begin(trigger_point.on_bridge);
	int const*              end = tile.triggers_end(trigger_point.on_bridge);

	for (; trigger != end; trigger++)
	{
		t_army* army = dynamic_cast<t_army*>(&m_map->get_adv_object(*trigger));

		if (army == NULL)
			continue;
		if (army->is_boat())
			continue;
		if (army->get_owner_number() != m_map->get_local_player_number())
			continue;
		if (!same_team(&m_map->get_local_player(), army->get_owner()))
			continue;
		m_army = army;
		if (m_town->get_last_visiting_army().get() == army)
		{
			stop = true;
			return;
		}
	}
}

// The images for the size of the main window, which are made when a town is first shown with it.
static t_layout_array& get_layout_array()
{
	DATA_AT(0x00ad0858)
	static std::vector<t_layout_array> layout_arrays;
	double                             scale = get_scale_factor();
	int                                i;

	for (i = 0; i < layout_arrays.size(); i++)
	{
		if (scale == layout_arrays[i].get_scale())
			break;
	}
	if (i == layout_arrays.size())
		layout_arrays.push_back(t_layout_array(scale));
	return layout_arrays[i];
}

VA(0x008b4050, 0x174)
inline t_layout_cache get_layout_cache(t_town_type type)
{
	return get_layout_array().get_cache(type);
}

VA(0x008b69d0, 0x174)
inline t_cached_ptr<t_bitmap_group> get_highlight(t_town_type type)
{
	return get_layout_array().get_highlight(type);
}

VA(0x008b6230, 0x164)
static t_bitmap_group_cache& get_backdrop(t_town_type type, t_terrain_type terrain, double scale)
{
	DATA_AT(0x00ad0840)
	static std::vector<t_backdrop_caches> arrays;
	int                                   i;

	for (i = 0; i < arrays.size(); i++)
	{
		if (scale == arrays[i].get_scale())
			break;
	}
	if (i == arrays.size())
		arrays.push_back(t_backdrop_caches(scale));
	return arrays[i][type][terrain];
}

VA(0x008b4350, 0x185)
static t_town_animation_array& get_animation_array()
{
	DATA_AT(0x00ad0830)
	static std::list<t_town_animation_array>    animation_arrays;
	double                                      scale = get_scale_factor();
	std::list<t_town_animation_array>::iterator array;

	for (array = animation_arrays.begin(); array != animation_arrays.end(); array++)
	{
		if (array->get_scale() == scale)
			break;
	}
	if (array == animation_arrays.end())
	{
		animation_arrays.push_front(t_town_animation_array(scale));
		array = animation_arrays.begin();
	}
	return *array;
}

VA(0x008b42c0, 0x2a)
inline t_scaled_animation_cache get_animation(t_town_type type, t_town_building building)
{
	return get_animation_array().get_cache(type, building);
}

VA(0x008b45c0, 0x2a)
inline t_adjusted_animation_cache get_highlight_animation(t_town_type type, t_town_building building)
{
	return get_animation_array().get_highlight(type, building);
}

VA(0x008ac0c0, 0xf64)
t_town_window::t_town_window(t_town* town, t_army* army, t_adventure_frame* frame)
	: t_window(k_opaque, frame), t_adventure_frame_listener(frame), m_town(NULL)
{
	t_progress_bar_dialog*      dialog;
	t_progress_handler*         handler;
	t_bitmap_group_cache const* interface_cache;
	t_bitmap_layer const*       layer;
	// Evidence: the debug build stores the window in a local.
	t_bitmap_layer_window*      border;
	// Chosen for the match, not proven: the debug build has 4 bytes here that nothing
	// reads; the name is ours.
	int                         i;

	close_active_sounds();
	m_temporary_army = new t_army;
	if (!army)
	{
		t_visiting_army_selector selector;

		army = selector.choose_visiting_army(town);
	}

	t_town_type type = town->get_type();

	set_town_music(type);
	m_army = army;
	dialog = new t_progress_bar_dialog(frame, "");
	handler = dialog->get_handler();
	t_game_application::set_cursor_visible(false);
	switch (frame->get_width())
	{
	case k_high_resolution_width:
		interface_cache = &g_interface_1280;
		break;
	case k_medium_resolution_width:
		interface_cache = &g_interface_1024;
		break;
	case k_low_resolution_width:
		interface_cache = &g_interface_800;
		break;
	}
	handler->increment_maximum(interface_cache->get_load_cost());
	handler->increment_maximum(get_load_time(town));
	m_interface_bitmaps = interface_cache->get(handler);

	// Evidence: the debug build constructs a point here that nothing reads.
	t_screen_point position;

	layer = m_interface_bitmaps->find("background");

	t_screen_point origin = layer->get_rect().top_left();

	m_interface_window = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);
	layer = m_interface_bitmaps->find("border");
	border = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);
	create_buttons();
	m_material_display.init(m_interface_bitmaps, &town->get_map()->get_local_player(), origin, m_interface_window);

	t_screen_rect rect;
	t_screen_rect frame_rect;

	rect = m_interface_bitmaps->find("town_name")->get_rect();
	m_town_name_window = new t_text_window(get_font(rect.height()), rect, this, "", t_pixel_24(0, 0, 0));
	m_town_name_window->set_justification(k_justify_center);
	m_town_name_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	t_scrollbar* scrollbar;

	rect = m_interface_bitmaps->find("scrollbar")->get_rect() - origin;
	scrollbar = new t_scrollbar(rect.top_left(), rect.height(), m_interface_window, 0, 0, true);
	rect = m_interface_bitmaps->find("town_list")->get_rect() - origin;
	m_town_list = new t_town_list_window(rect, m_interface_window, false);
	m_town_list->set_select_handler(bound_handler(*this, &t_town_window::set_town));
	m_town_list->set_map(*town->get_map());

	t_player& player = town->get_map()->get_local_player();

	m_town_list->set_town_list(player.get_towns(), player.get_team());
	m_town_list->attach(scrollbar);
	frame_rect = g_small_town_list_bitmaps.get()->find("frame")->get_rect();
	scrollbar->set_page_size(rect.height() / frame_rect.height());
	create_creature_detail();
	set_detail_mode(true);
	rect = m_interface_bitmaps->get_rect();
	init(rect);
	set_visible(false);
	set_new_town(town, handler);
	m_town_list->select_town(town);
	set_visible(true);
	m_animator = new t_animator(this);
	t_game_application::set_cursor_visible(true);
	dialog->close();
	get_network_manager()->add_message_processor(this);
	enter_town();
}

VA(0x008ad470, 0x55a)
t_town_window::~t_town_window()
{
	get_network_manager()->remove_message_processor(this);
	delete m_animator;
	if (g_cheats_window != NULL)
	{
		if (g_cheats_window->is_open())
			g_cheats_window->close();
		g_cheats_window = NULL;
	}
}

// The fixed buttons of the town screen. The two buttons that switch the creature detail between
// numbers and skill icons are made only if the layout has them. Enter closes the screen, the up
// and down arrow keys move troops between visiting army and garrison, and the lord's portrait
// is itself the button that opens the choice of a lord.
VA(0x008ad9d0, 0xe84)
void t_town_window::create_buttons()
{
	t_screen_point         position;
	t_handler_1<t_button*> handler;
	t_screen_point         origin = get_interface_origin();
	t_help_block const&    shared_help = get_help_block("shared");
	t_help_block const&    help = get_help_block("town_screen");
	t_bitmap_layer const*  layer;
	t_button*              button;

	layer = m_interface_bitmaps->find("ok_button");
	position = layer->get_rect().top_left();
	button = new t_button(g_ok_button.get(), position - origin, m_interface_window, "");
	button->set_click_handler(bound_handler(*this, &t_town_window::close_click));
	button->add_hotkey(t_key_event(k_key_enter));
	set_help(button, shared_help, "ok");

	button = create_button(m_interface_bitmaps, "menu_button", m_interface_window, origin);
	button->set_click_handler(bound_handler(*this, &t_town_window::town_menu));
	set_help(button, help, "main_menu");

	button = create_button(m_interface_bitmaps, "creature_stats_button", m_interface_window, origin);
	if (button != NULL)
	{
		button->set_click_handler(bound_handler(*this, &t_town_window::show_text_detail));
		set_help(button, help, "stats_button");
	}
	button = create_button(m_interface_bitmaps, "creature_skills_button", m_interface_window, origin);
	if (button != NULL)
	{
		button->set_click_handler(bound_handler(*this, &t_town_window::show_icon_detail));
		set_help(button, help, "skills_button");
	}

	position = m_interface_bitmaps->find("move_up_released")->get_rect().top_left() - origin;
	m_move_up_button = new t_button(k_move_up_button.get(), position, m_interface_window, "");
	handler = bound_handler(*this, &t_town_window::move_up_click);
	m_move_up_button->set_click_handler(handler);
	m_move_up_button->add_hotkey(t_key_event(k_key_up));
	set_help(m_move_up_button, shared_help, "move_adjacent_to_garrison");

	position = m_interface_bitmaps->find("move_down_released")->get_rect().top_left() - origin;
	m_move_down_button = new t_button(k_move_garrison_down_button.get(), position, m_interface_window, "");
	handler = bound_handler(*this, &t_town_window::move_down_click);
	m_move_down_button->set_click_handler(handler);
	m_move_down_button->add_hotkey(t_key_event(k_key_down));
	set_help(m_move_down_button, shared_help, "move_garrison_to_adjacent");

	layer = m_interface_bitmaps->find("lord_portrait");
	position = layer->get_rect().top_left();
	m_lord_button = new t_button(position, this);
	m_lord_button->set_click_handler(
		discard_argument<t_button*>(bound_handler(*this, &t_town_window::choose_lord)));
	m_lord_button->add_hotkey(t_key_event(k_hot_key_lordship.c_str()[0]));
	m_lord_portrait = new t_bitmap_layer_window(NULL, t_screen_point(0, 0), m_lord_button);
	m_lord_button->set_released_image(m_lord_portrait);
	set_help(m_lord_button, help, "governer");

	layer = m_interface_bitmaps->find("lord_border");
	m_lord_border = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);
	create_dwelling_icons();
}

// The height is not used.
VA(0x008ae890, 0x4be)
void t_town_window::create_building_image(t_town_building building, int height)
{
	t_town_type              type = m_town->get_type();
	t_building_traits const& traits = get_traits(type, building);

	if (traits.layer_name == NULL)
		return;

	std::string shadow_name(traits.layer_name);

	shadow_name += " shadow";

	t_bitmap_layer const* layer = m_layout->find(traits.layer_name);
	t_bitmap_layer const* highlight = m_highlight_bitmaps->find(traits.layer_name);
	t_bitmap_layer const* shadow = m_layout->find(shadow_name);

	if (layer == NULL)
	{
		fatal_error(format_string("Could not find layer %s", traits.layer_name));
		return;
	}

	t_screen_rect rect = layer->get_rect();

	if (highlight != NULL)
		rect = get_extent(rect, highlight->get_rect());

	t_screen_point position = rect.top_left();
	// Evidence: the function computes this point and does nothing with it.
	t_screen_point origin = to_client(m_backdrop_window->get_screen_rect().top_left()); // Dead in retail (never read)
	t_button*      button = new t_button(position, m_backdrop_window);

	button->set_visible(false);
	m_building_buttons[building] = button;
	m_building_images[building] = new t_blended_bitmap_window(layer, -position, button, true, k_opaque_alpha);
	button->set_released_image(m_building_images[building]);
	button->set_help_balloon_text(traits.name);
	if (shadow != NULL)
	{
		m_building_shadows[building] = new t_blended_bitmap_window(shadow, t_screen_point(0, 0), m_backdrop_window, true, k_opaque_alpha);
		m_building_shadows[building]->set_visible(false);
		m_building_shadows[building]->move_to_back();
	}
	if (highlight != NULL)
	{
		m_building_highlights[building] = new t_bitmap_layer_window(highlight, -position, button);
		button->set_highlighted_image(m_building_highlights[building]);
	}
}

// Evidence: the Mac version counts the mage guilds from 0 to 4 and the libraries from 0 to 1,
// the other loops from their first building to the last. Only then both compilers copy the calls
// that the game has copied.
VA(0x008aed50, 0x89e)
void t_town_window::create_building_windows()
{
	t_town_type type = m_town->get_type();
	int         height = m_layout->get_rect().bottom;
	int         i;

	for (i = 0; i < k_town_building_count; i++)
	{
		if (m_building_buttons[i] == NULL)
			continue;
		m_building_buttons[i]->close();
		if (m_building_shadows[i] != NULL)
			m_building_shadows[i]->close();
		m_building_animations[i] = NULL;
		m_building_buttons[i] = NULL;
		m_building_shadows[i] = NULL;
	}

	t_town_drawing_order const& order = get_drawing_order(type);

	for (i = 0; i < order.count; i++)
		create_building_image(order.buildings[i], height);

	t_handler_1<t_button*> handler;

	for (i = 0; i < k_town_building_count; i++)
	{
		if (m_building_buttons[i] != NULL)
		{
			m_building_buttons[i]->set_click_handler(add_2nd_argument(
				bound_handler(*this, &t_town_window::describe_building), static_cast<t_town_building>(i)));
			m_building_buttons[i]->set_right_click_handler(add_2nd_argument(
				bound_handler(*this, &t_town_window::describe_building), static_cast<t_town_building>(i)));
		}
	}
	for (i = k_building_village_hall; i <= k_building_city_hall; i++)
	{
		if (m_building_buttons[i] != NULL)
			m_building_buttons[i]->set_click_handler(bound_handler(*this, &t_town_window::buy_building));
	}
	m_building_buttons[k_building_tavern]->set_click_handler(bound_handler(*this, &t_town_window::hire_hero));
	if (m_building_buttons[k_building_shipyard] != NULL)
	{
		handler = bound_handler(*this, &t_town_window::build_ship);
		m_building_buttons[k_building_shipyard]->set_click_handler(handler);
	}
	for (i = 0; i < k_mage_guild_count; i++)
	{
		if (m_building_buttons[k_building_mage_guild_1 + i] != NULL)
			m_building_buttons[k_building_mage_guild_1 + i]->set_click_handler(bound_handler(*this, &t_town_window::mage_guild));
	}
	for (i = 0; i < k_library_count; i++)
	{
		if (m_building_buttons[k_building_library_1 + i] != NULL)
			m_building_buttons[k_building_library_1 + i]->set_click_handler(bound_handler(*this, &t_town_window::mage_guild));
	}
	for (i = k_building_dwelling_1; i <= k_building_dwelling_8; i++)
	{
		if (m_building_buttons[i] != NULL)
		{
			t_creature_type creature = get_traits(type, static_cast<t_town_building>(i)).creature;

			m_building_buttons[i]->set_click_handler(
				add_2nd_argument(bound_handler(*this, &t_town_window::buy_creatures), creature));
		}
	}
	if (m_building_buttons[k_building_blacksmith] != NULL)
		m_building_buttons[k_building_blacksmith]->set_click_handler(bound_handler(*this, &t_town_window::blacksmith));
	if (m_building_buttons[k_building_creature_portal] != NULL)
		m_building_buttons[k_building_creature_portal]->set_click_handler(
			bound_handler(*this, &t_town_window::creature_portal_click));
	for (i = k_building_fort; i <= k_building_castle; i++)
	{
		if (m_building_buttons[i] != NULL)
			m_building_buttons[i]->set_click_handler(bound_handler(*this, &t_town_window::castle));
	}
	if (m_building_buttons[k_building_prison] != NULL)
		m_building_buttons[k_building_prison]->set_click_handler(bound_handler(*this, &t_town_window::prison));
	if (m_building_buttons[k_building_skeleton_transformer] != NULL)
		m_building_buttons[k_building_skeleton_transformer]->set_click_handler(
			bound_handler(*this, &t_town_window::skeleton_transformer));
	if (m_building_buttons[k_building_seminary] != NULL)
		m_building_buttons[k_building_seminary]->set_click_handler(bound_handler(*this, &t_town_window::seminary));
	if (m_building_buttons[k_building_university] != NULL)
		m_building_buttons[k_building_university]->set_click_handler(bound_handler(*this, &t_town_window::university));
	if (m_building_buttons[k_building_treasury] != NULL)
		m_building_buttons[k_building_treasury]->set_click_handler(
			bound_handler(*this, &t_town_window::describe_treasury));
	if (m_building_buttons[k_building_mana_vortex] != NULL)
		m_building_buttons[k_building_mana_vortex]->set_click_handler(bound_handler(*this, &t_town_window::mana_vortex));
	if (m_building_buttons[k_building_caravan] != NULL)
		m_building_buttons[k_building_caravan]->set_click_handler(
			discard_argument<t_button*>(bound_handler(*this, &t_town_window::display_caravan_window)));
}

VA(0x008af5f0, 0x153)
void t_town_window::create_buildings()
{
	int i;

	m_visible_buildings = m_town->get_buildings();
	m_appearing_buildings.clear();
	m_vanishing_buildings.clear();
	for (i = 0; i < k_town_building_count; i++)
	{
		if (m_visible_buildings[i])
			m_visible_buildings &= ~get_replaced_buildings(static_cast<t_town_building>(i));
	}
	for (i = 0; i < k_town_building_count; i++)
	{
		t_button* button = m_building_buttons[i];

		if (button == NULL)
			continue;
		if (m_visible_buildings[i])
			fade_in(static_cast<t_town_building>(i), true);
		else
		{
			t_blended_bitmap_window* shadow = m_building_shadows[i];

			button->set_visible(false);
			if (shadow != NULL)
				shadow->set_visible(false);
		}
	}
}

VA(0x008af750, 0x80f)
void t_town_window::create_creature_detail()
{
	t_screen_point        origin = get_interface_origin();
	t_screen_point        text_origin;
	t_screen_point        icon_origin;
	t_bitmap_layer const* layer;

	layer = m_interface_bitmaps->find("statistics_scroll");
	if (layer == NULL)
		m_text_detail = NULL;
	else
	{
		m_text_detail = new t_bitmap_layer_window(layer, -origin, m_interface_window);
		text_origin = layer->get_rect().top_left();

		t_help_block const&    help = get_help_block("shared");
		t_bitmap_layer_window* icon;

		layer = m_interface_bitmaps->find("health_icon");
		icon = new t_bitmap_layer_window(layer, -text_origin, m_text_detail);
		set_help(icon, help, "hit_points");
		layer = m_interface_bitmaps->find("damage_icon");
		icon = new t_bitmap_layer_window(layer, -text_origin, m_text_detail);
		set_help(icon, help, "damage");
		layer = m_interface_bitmaps->find("move_icon");
		icon = new t_bitmap_layer_window(layer, -text_origin, m_text_detail);
		set_help(icon, help, "movement");
		layer = m_interface_bitmaps->find("mana_icon");
		icon = new t_bitmap_layer_window(layer, -text_origin, m_text_detail);
		set_help(icon, help, "spell_points");
	}
	layer = m_interface_bitmaps->find("skill_icon_background");
	if (layer == NULL)
		m_icon_detail = NULL;
	else
	{
		m_icon_detail = new t_bitmap_layer_window(layer, -origin, m_interface_window);
		icon_origin = layer->get_rect().top_left();
	}
	m_creature_detail.create(m_interface_bitmaps, m_text_detail, text_origin, m_icon_detail, icon_origin);
}

void t_town_window::set_detail_mode(bool shows_text)
{
	m_shows_text_detail = shows_text;
	if (m_text_detail != NULL)
		m_text_detail->set_visible(shows_text);
	if (m_icon_detail != NULL)
		m_icon_detail->set_visible(!shows_text);
}

VA(0x008aff60, 0x30)
void t_town_window::show_icon_detail(t_button* button)
{
	set_detail_mode(false);
}

VA(0x008aff90, 0x30)
void t_town_window::show_text_detail(t_button* button)
{
	set_detail_mode(true);
}

VA(0x008affc0, 0x1c1)
void t_town_window::close_garrison_window()
{
	t_army* army = m_frame->create_army(m_town, m_army, m_temporary_army);

	m_visiting_armies[m_town] = army;
	m_town->set_visiting_army(army);
	m_army = NULL;
	if (m_garrison_window != NULL)
	{
		m_garrison_window->close();
		m_garrison_window = NULL;
	}
	if (m_visiting_army_window != NULL)
	{
		m_visiting_army_window->close();
		m_visiting_army_window = NULL;
	}
	if (m_divide_button)
	{
		m_divide_button->close();
		m_divide_button = NULL;
	}
	if (m_single_border)
	{
		m_single_border->close();
		m_single_border = NULL;
	}
}

t_screen_point t_town_window::get_interface_origin() const
{
	return to_client(m_interface_window->get_screen_rect().top_left());
}

// Builds the rows of troops at the bottom of the town screen. Without a visiting army the
// garrison stands alone, moved down to the middle of the room for both rows, and the two move
// buttons are hidden; with one the garrison is the upper row and the army the lower, their
// selections are linked, and the army's first stack is selected if the garrison has none to
// select. The rows are locked when the town or the army is not the local player's or the player
// may not act now: then moving up needs the army to be the player's own, and moving down the
// town.
VA(0x008b0210, 0xc3e)
void t_town_window::create_garrison_window()
{
	t_screen_rect                     rect;
	t_handler                         handler;
	t_adventure_map*                  map = m_town->get_map();
	t_screen_point                    origin = get_interface_origin();
	t_bitmap_layer const*             display_layer = m_interface_bitmaps->find("army_display");
	int                               player_number = map->get_local_player_number();
	bool                              is_foreign = m_town->get_owner_number() != player_number || !m_frame->can_act();
	t_creature_array_window::t_layout layout;

	setup_temp_army();
	if (m_army == NULL)
	{
		layout = t_creature_array_window::k_layout_single;

		t_bitmap_layer const* layer = m_interface_bitmaps->find("single_border");

		m_single_border = new t_bitmap_layer_window(layer, -origin, m_interface_window);
		rect = m_interface_bitmaps->find("single_split_button")->get_rect() - origin;
		m_divide_button = new t_toggle_button(g_divide_single_button.get(), rect.top_left(), m_interface_window, false, "");
	}
	else
	{
		layout = t_creature_array_window::k_layout_upper;
		if (m_army->get_owner_number() != player_number)
			is_foreign = true;
		rect = m_interface_bitmaps->find("split_button")->get_rect() - origin;
		m_divide_button = new t_toggle_button(g_divide_button.get(), rect.top_left(), m_interface_window, false, "");
	}

	t_help_block const& help = get_help_block("town_screen");

	set_help(m_divide_button, help, "split");
	m_divide_button->set_click_handler(bound_handler(*this, &t_town_window::divide_clicked));
	m_divide_button->add_hotkey(t_key_event(k_hot_key_split_creatures.c_str()[0]));
	rect = display_layer->get_rect() - origin;
	handler = bound_handler(*this, &t_town_window::set_dwelling_icons);
	m_garrison_window = new t_creature_array_window(rect.top_left(), &m_town->get_garrison(), layout, 0, m_interface_window,
	                                                m_frame, true);
	m_garrison_window->set_select_handler(bound_handler(m_creature_detail, &t_creature_detail_display::select_creature));
	m_garrison_window->select_first();
	m_garrison_window->set_change_handler(handler);
	m_garrison_window->set_double_click_handler(bound_handler(*this, &t_town_window::creature_double_click));
	if (is_foreign)
		setup_foreign_creature_array_window_controls(*map, m_garrison_window);
	else
		clear_foreign_creature_array_window_controls(m_garrison_window);

	t_screen_rect  garrison_rect = m_interface_window->to_client(m_garrison_window->get_screen_rect());
	t_screen_point position;

	position.x = garrison_rect.left;
	position.y = garrison_rect.top + m_garrison_window->get_frame_height();
	m_move_up_button->set_visible(m_army != NULL);
	m_move_down_button->set_visible(m_army != NULL);
	if (m_army == NULL)
	{
		rect += t_screen_point(0, (rect.bottom - position.y) / 2);
		m_garrison_window->move(rect);
		return;
	}
	m_visiting_army_window = new t_creature_array_window(position, &m_army->get_creatures(), t_creature_array_window::k_layout_lower,
	                                            0, m_interface_window, m_frame, true);
	m_visiting_army_window->move_before(m_garrison_window);
	m_visiting_army_window->set_select_handler(bound_handler(m_creature_detail, &t_creature_detail_display::select_creature));
	m_visiting_army_window->set_change_handler(handler);
	m_visiting_army_window->set_double_click_handler(bound_handler(*this, &t_town_window::creature_double_click));
	if (is_foreign)
	{
		setup_foreign_creature_array_window_controls(*map, m_visiting_army_window);
		m_move_up_button->enable(m_army->get_owner_number() == player_number && m_frame->can_act());
		m_move_down_button->enable(m_town->get_owner_number() == player_number && m_frame->can_act());
	}
	else
	{
		clear_foreign_creature_array_window_controls(m_visiting_army_window);
		m_move_up_button->enable(true);
		m_move_down_button->enable(true);
	}
	m_garrison_window->link_selection(m_visiting_army_window);
	if (m_garrison_window->get_selected_slot() < 0)
	{
		m_visiting_army_window->select_first();
		m_is_army_selected = true;
	}
	else
		m_is_army_selected = false;
}

VA(0x008b0e50, 0x35)
void t_town_window::close_click(t_button* button)
{
	cancel_drag();
	create_army();
	m_town->update_state();
	m_frame->update_funds();
	close();
}

VA(0x008b0e90, 0xe5)
void t_town_window::creature_double_click(t_creature_array_window* window, int slot)
{
	if (m_army.get() != NULL || m_garrison_window->get_army() != NULL)
	{
		t_army_dialog_town* dialog = new t_army_dialog_town(m_town, m_army, m_frame, window->get_army(), m_town, slot);

		dialog->run_modal();
		update_creature_windows();
	}
}

// Retail bug: without an army beside the town the button is hidden, but a hidden button still hears
// its key. So the arrow down ends the program in a town whose owner has eight armies elsewhere.
VA(0x008b0f80, 0x62)
void t_town_window::move_down_click(t_button* button)
{
	assert(m_garrison_window != NULL);

	t_army* army = m_army;
	bool    is_foreign = army->get_owner_number() != m_frame->get_map()->get_local_player_number();

	if (m_visiting_army_window != NULL)
		m_visiting_army_window->merge(m_garrison_window, true, !is_foreign, !is_foreign);
}

VA(0x008b0ff0, 0x55)
void t_town_window::move_up_click(t_button* button)
{
	assert(m_garrison_window != NULL);

	bool is_foreign = m_town->get_owner_number() != m_frame->get_map()->get_local_player_number();

	if (m_visiting_army_window != NULL)
		m_garrison_window->merge(m_visiting_army_window, true, !is_foreign, !is_foreign);
}

DATA_AT(0x00ad0818)
static t_external_string const k_text_no_room("no_room.town");

VA(0x008b1160, 0x249)
bool check_garrison_space(t_town* town, t_creature_type creature)
{
	if (town->get_garrison().can_add(creature))
		return true;

	std::string text;

	text = replace_keywords(k_text_no_room, "%creatures", get_traits(creature).plural_name);
	ok_dialog(text, false);
	return false;
}

VA(0x008b13b0, 0x3df)
void t_town_window::creature_portal_click(t_button* button)
{
	t_counted_ptr<t_dialog_creature_portal> dialog;
	t_player&                               player = m_town->get_map()->get_local_player();
	t_material_array const&                 funds = player.get_funds();
	t_creature_type                         creature = m_town->get_portal_creature();
	int                                     discount = get_recruitment_discount();

	if (!m_frame->can_act())
	{
		ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
		return;
	}
	if (!local_player_owns_town())
	{
		ok_dialog(k_buy_creatures_not_owner);
		return;
	}
	if (!check_garrison_space(m_town, creature))
		return;
	dialog = new t_dialog_creature_portal(this, m_frame, m_town, funds, discount);
	if (dialog->run_modal() == t_dialog_creature_portal::k_result_cancel)
	{
		set_dwelling_icons();
		return;
	}
	creature = dialog->get_creature_type();
	if (!check_garrison_space(m_town, creature))
		return;

	int cost = ((100 - discount) * get_traits(creature).cost[k_gold] + 50) / 100;

	m_town->use_portal(dialog->get_amount(), cost);
	m_town->check_bonus_buildings(m_army, this, true);
	m_garrison_window->update();
	m_material_display.update();
	set_dwelling_icons();
	m_garrison_window->select_creature(m_town->get_garrison().find(creature));
}

VA(0x008b1790, 0x265)
void t_town_window::build_all()
{
	t_town_building i;

	if (!m_frame->can_act())
	{
		ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
		return;
	}
	if (!local_player_owns_town())
	{
		ok_dialog(k_buy_building_not_owner);
		return;
	}
	m_town->create_building(k_building_grail);
	fade_in(k_building_grail, true);
	while (true)
	{
		for (i = k_building_village_hall; i < k_town_building_count; enum_incr(i))
		{
			if (m_town->can_build(i))
				break;
		}
		if (i == k_town_building_count)
			break;
		m_town->create_building(i);
		fade_in(i, true);
	}
	m_town_list->update();
	set_dwelling_icons();
	if (m_army != NULL)
		m_army->get_creatures().learn_spells(m_town);
	m_town->check_bonus_buildings(m_army, this, true);
	if (m_garrison_window)
		m_garrison_window->update();
	if (m_visiting_army_window)
		m_visiting_army_window->update();
	update_nobility_display();
}

VA(0x008b1a00, 0x8)
void t_town_window::menu_buy_building()
{
	buy_building(NULL);
}

VA(0x008b1a10, 0x126)
void t_town_window::divide_clicked(t_button* button)
{
	if (button->is_pressed())
	{
		m_garrison_window->set_divide_mode(bound_handler(*this, &t_town_window::cancel_divide_mode));
		if (m_visiting_army_window != NULL)
			m_visiting_army_window->set_divide_mode(bound_handler(*this, &t_town_window::cancel_divide_mode));
	}
	else
		cancel_divide_mode();
}

VA(0x008b1b40, 0x2c)
void t_town_window::cancel_divide_mode()
{
	m_divide_button->set_pressed(false);
	m_garrison_window->cancel_divide_mode();
	if (m_visiting_army_window != NULL)
		m_visiting_army_window->cancel_divide_mode();
}

DATA_AT(0x00ad0800)
static t_external_string const k_text_purchase_building("town_purchase_building.misc");
DATA_AT(0x00ad07e8)
static t_external_string const k_text_hire_creature("town_hire_creature.misc");
DATA_AT(0x00ad07d0)
static t_external_string const k_text_hire_hero("town_hire_hero.misc");
DATA_AT(0x00ad07b8)
static t_external_string const k_text_mage_guild("town_mage_guild.misc");
DATA_AT(0x00ad07a0)
static t_external_string const k_text_use_blacksmith("town_use_blacksmith.misc");
DATA_AT(0x00ad0788)
static t_external_string const k_text_prison("town_prison.misc");
DATA_AT(0x00ad0770)
static t_external_string const k_text_skeleton_transformer("town_skeleton_transformer.misc");
DATA_AT(0x00ad0758)
static t_external_string const k_text_seminary("town_seminary.misc");
DATA_AT(0x00ad0740)
static t_external_string const k_text_university("town_university.misc");
DATA_AT(0x00ad0728)
static t_external_string const k_text_build_ship("town_build_ship.misc");
DATA_AT(0x00ad0710)
static t_external_string const k_text_choose_lord("town_choose_lord.misc");
DATA_AT(0x00ad06f8)
static t_external_string const k_text_create_caravan("town_create_caravan.misc");
DATA_AT(0x00ad06e0)
static t_external_string const k_text_view_caravans("town_view_caravans.misc");
DATA_AT(0x00ad06c8)
static t_external_string const k_text_handle_arriving_caravans("town_handle_arriving_caravans.misc");
DATA_AT(0x00ad06b0)
static t_external_string const k_text_build_all_buildings("town_build_all_buildings_cheat");

// Opens the town's menu at the button. Buying a building, hiring creatures and choosing a lord
// are always there; tavern, mage guild, blacksmith (under the name this kind of town gives it),
// prison, transformer, seminary, university and shipyard add their item only once built, and a
// caravan adds three. The marketplace is offered only while it is the local player's turn, and
// the item that builds everything only when the cheat menus are shown.
VA(0x008b2b60, 0x10d6)
void t_town_window::town_menu(t_button* button)
{
	t_scroll_menu* menu = new t_scroll_menu(this);
	t_handler      handler;
	std::string    text;

	handler = bound_handler(*this, &t_town_window::menu_buy_building);
	menu->add_item(k_text_purchase_building, handler);
	handler = add_argument<t_button*>(bound_handler(*this, &t_town_window::castle), NULL);
	menu->add_item(k_text_hire_creature, handler);
	if (m_town->has(k_building_tavern))
	{
		handler = add_argument<t_button*>(bound_handler(*this, &t_town_window::hire_hero), NULL);
		menu->add_item(k_text_hire_hero, handler);
	}
	if (m_town->has(k_building_mage_guild_1))
	{
		handler = add_argument<t_button*>(bound_handler(*this, &t_town_window::mage_guild), NULL);
		menu->add_item(k_text_mage_guild, handler);
	}
	if (m_town->has(k_building_blacksmith))
	{
		text = replace_keywords(k_text_use_blacksmith, "%blacksmith",
		                        get_traits(m_town->get_type(), k_building_blacksmith).name);
		handler = add_argument<t_button*>(bound_handler(*this, &t_town_window::blacksmith), NULL);
		menu->add_item(text, handler);
	}
	if (m_town->has(k_building_prison))
	{
		handler = add_argument<t_button*>(bound_handler(*this, &t_town_window::prison), NULL);
		menu->add_item(k_text_prison, handler);
	}
	if (m_town->has(k_building_skeleton_transformer))
	{
		handler = add_argument<t_button*>(bound_handler(*this, &t_town_window::skeleton_transformer), NULL);
		menu->add_item(k_text_skeleton_transformer, handler);
	}
	if (m_town->has(k_building_seminary))
	{
		handler = add_argument<t_button*>(bound_handler(*this, &t_town_window::seminary), NULL);
		menu->add_item(k_text_seminary, handler);
	}
	if (m_town->has(k_building_university))
	{
		handler = add_argument<t_button*>(bound_handler(*this, &t_town_window::university), NULL);
		menu->add_item(k_text_university, handler);
	}
	if (m_town->has(k_building_shipyard))
	{
		handler = add_argument<t_button*>(bound_handler(*this, &t_town_window::build_ship), NULL);
		menu->add_item(k_text_build_ship, handler);
	}
	if (m_town->has(k_building_caravan))
	{
		handler = bound_handler(*this, &t_town_window::caravan_create);
		menu->add_item(k_text_create_caravan, handler);
		handler = bound_handler(*this, &t_town_window::caravan_view);
		menu->add_item(k_text_view_caravans, handler);
		handler = bound_handler(*this, &t_town_window::caravan_handle_arrivals);
		menu->add_item(k_text_handle_arriving_caravans, handler);
	}
	handler = bound_handler(*this, &t_town_window::choose_lord);
	menu->add_item(k_text_choose_lord, handler);

	t_adventure_map* map = m_town->get_map();

	if (map->get_local_player_number() == map->get_current_player_number())
	{
		handler = bound_handler(*this, &t_town_window::marketplace);
		menu->add_item(k_text_marketplace, handler);
	}
	if (show_cheat_menus())
	{
		handler = bound_handler(*this, &t_town_window::build_all);
		menu->add_item(k_text_build_all_buildings, handler);
	}
	menu->open(to_client(button->get_screen_rect()).top_left());
}

VA(0x008b3c40, 0x1b)
void t_town_window::marketplace()
{
	m_frame->marketplace();
	update_materials();
}

// Shows the animation in the button of a building, instead of old_window if the animation does not
// lie within it. Returns the window of the building.
//
// Evidence: the debug build stores each of the three new windows and has no room for a variable for
// the second layer beside `layer`; so written, its size and all its distances are ours. It cannot
// show whether `layer` or `first_layer` comes first (both are operator-> or operator* and then a
// call with 0); the code of the Chinese edition does: `layer`.
VA(0x008b4640, 0x433)
static t_window* create_animation_window(t_abstract_cache<t_animation>* cache, t_button* button,
                                         t_bitmap_layer_window* old_window, t_screen_point origin)
{
	t_cached_ptr<t_animation> animation = cache->get();
	t_bitmap_layer const*     layer = animation->get_frame(0);
	// Evidence: the debug build constructs it; nothing reads it.
	t_screen_point            offset;
	t_bitmap_layer const&     first_layer = (*animation)[0];
	t_screen_rect             animation_rect = animation->get_rect();
	t_window*                 window = old_window;
	t_bitmap_layer_window*    layer_window; // the parent keeps each of them
	t_screen_rect             rect;

	rect = animation_rect - first_layer.get_rect().top_left();
	rect = old_window->to_screen(rect);
	rect = button->to_client(rect);
	if (layer->get_height() > 0)
	{
		layer = animation->begin()[1].get();
		window = new t_window(rect, t_window::k_invisible, button);
		origin = -animation_rect.top_left();
		old_window->set_visible(false);
		layer_window = new t_bitmap_layer_window(layer, origin, window);
	}
	else
	{
		t_screen_rect old_rect = old_window->get_screen_rect();

		old_rect = button->to_client(old_rect);
		if (!old_rect.contains(rect))
		{
			// Retail bug: the window gets the size of the animation alone, not that of both.
			t_screen_rect extent = get_extent(old_rect, rect);

			window = new t_window(rect, t_window::k_invisible, button);
			origin = -animation_rect.top_left() - extent.top_left() + rect.top_left();
			old_window->set_visible(false);
			layer_window = new t_bitmap_layer_window(old_window->get_bitmap(), origin, window);
		}
	}

	t_animated_window* animated_window = new t_animated_window(animation, origin, k_normal_animation_speed, window); // the parent keeps it

	return window;
}

VA(0x008b3c60, 0x36a)
bool t_town_window::add_animation(t_town_building building)
{
	if (m_building_animations[building] != NULL)
		return false;

	t_scaled_animation_cache  cache;
	t_town_type               type = m_town->get_type();
	t_layout_cache            layout = get_layout_cache(type);
	t_building_traits const&  traits = get_traits(type, building);
	t_screen_point            origin = layout.get_unscaled_origin(traits.layer_name);
	t_cached_ptr<t_animation> animation;

	cache = get_animation(type, building);
	if (!cache.is_valid())
		return false;
	cache.set_origin(origin);
	animation = cache.get();
	if (animation == NULL)
		return false;

	t_button*                button = m_building_buttons[building];
	t_blended_bitmap_window* image = m_building_images[building];
	t_screen_point           position = image->get_screen_rect().top_left();
	t_window*                window;

	position = m_backdrop_window->to_client(position);
	window = create_animation_window(&cache, button, m_building_images[building], -position);
	m_building_animations[building] = window;
	if (window != m_building_images[building])
		button->set_released_image(window);
	window = create_animation_window(&get_highlight_animation(type, building), button, m_building_highlights[building], -position);
	m_highlight_animations[building] = window;
	if (window != m_building_highlights[building])
		button->set_highlighted_image(window);
	return true;
}

VA(0x008b4a80, 0x207)
void t_town_window::buy_building(t_button* button)
{
	t_counted_ptr<t_buy_building_window> window = new t_buy_building_window(m_town, this, m_frame);
	t_town_building                      building = static_cast<t_town_building>(window->run_modal());

	if (building == k_building_none)
		return;
	get_adventure_sound(k_adventure_sound_town_build)->play(get_sound_volume());
	m_town->buy_building(building);
	if (m_army != NULL)
		m_army->get_creatures().learn_spells(m_town);
	fade_in(building, false);
	m_material_display.update();
	m_town_list->update();
	set_dwelling_icons();
	m_town->check_bonus_buildings(m_army, this, true);
	m_garrison_window->update();
	if (m_visiting_army_window != NULL)
		m_visiting_army_window->update();
	update_nobility_display();
}

VA(0x008b4c90, 0x29f)
void t_town_window::fade_in(t_town_building building, bool at_once)
{
	t_town_building i;

	m_visible_buildings.set(building);
	if (at_once)
		m_building_images[building]->set_alpha(k_opaque_alpha);
	else
		m_building_images[building]->set_alpha(0);
	m_building_buttons[building]->set_visible(true);
	if (m_building_shadows[building] != NULL)
	{
		if (at_once)
			m_building_shadows[building]->set_alpha(k_opaque_alpha);
		else
			m_building_shadows[building]->set_alpha(0);
		m_building_shadows[building]->set_visible(true);
	}
	m_appearing_buildings.insert(building);
	for (i = k_building_village_hall; i < k_town_building_count; enum_incr(i))
	{
		if (get_replaced_buildings(building).test(i) && m_visible_buildings[i])
		{
			t_blended_bitmap_window* shadow = m_building_shadows[i];

			if (at_once)
			{
				m_building_buttons[i]->set_visible(false);
				if (shadow != NULL)
					shadow->set_visible(false);
			}
			else
				m_vanishing_buildings.insert(i);
			m_visible_buildings.reset(i);
			if (!m_appearing_buildings.count(i))
				continue;
			m_appearing_buildings.erase(i);
			m_building_buttons[i]->set_visible(false);
			if (shadow != NULL)
				shadow->set_visible(false);
		}
	}
}

VA(0x008b4f30, 0x194)
void t_town_window::do_fade()
{
	bool                                animation_added = false; // one in each step, because it takes time
	std::set<t_town_building>::iterator iterator = m_appearing_buildings.begin();
	t_town_building                     building;

	while (iterator != m_appearing_buildings.end())
	{
		building = *iterator++;

		t_blended_bitmap_window* image = m_building_images[building];

		if (image->get_alpha() < k_opaque_alpha)
		{
			t_blended_bitmap_window* shadow;

			image->set_alpha(image->get_alpha() + 1);
			shadow = m_building_shadows[building];
			if (shadow != NULL)
				shadow->set_alpha(shadow->get_alpha() + 1);
		}
		if (image->get_alpha() == k_opaque_alpha && !animation_added)
		{
			animation_added = add_animation(building);
			m_appearing_buildings.erase(building);
		}
	}
	iterator = m_vanishing_buildings.begin();
	while (iterator != m_vanishing_buildings.end())
	{
		building = *iterator++;

		t_blended_bitmap_window* image = m_building_images[building];
		t_blended_bitmap_window* shadow;

		image->set_alpha(image->get_alpha() - 1);
		shadow = m_building_shadows[building];
		if (shadow != NULL)
			shadow->set_alpha(shadow->get_alpha() - 1);
		// Retail bug: the building is gone after the first step, because the test
		// is the wrong way round.
		if (image->get_alpha() > 0)
		{
			m_vanishing_buildings.erase(building);
			m_building_buttons[building]->set_visible(false);
			if (shadow != NULL)
				shadow->set_visible(false);
		}
	}
}

int t_town_window::get_recruitment_discount() const
{
	int result = m_town->get_garrison().get_recruitment_discount();

	if (m_army != NULL)
	{
		int army_discount = m_army->get_creatures().get_recruitment_discount();

		if (result < army_discount)
			result = army_discount;
	}
	return result;
}

VA(0x008b50d0, 0x39d)
void t_town_window::buy_creatures(t_button* button, t_creature_type type)
{
	t_counted_ptr<t_recruit_dialog> dialog;
	t_player&                       player = m_town->get_map()->get_local_player();
	t_material_array const&         funds = player.get_funds();
	int                             available = m_town->get_population(type);
	int                             cost = 0;

	if (!m_frame->can_act())
	{
		ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
		return;
	}
	if (!local_player_owns_town())
	{
		ok_dialog(k_buy_creatures_not_owner);
		return;
	}
	if (check_garrison_space(m_town, type) == false)
		return;

	int discount = get_recruitment_discount();

	cost = (get_traits(type).cost[k_gold] * (100 - discount) + 50) / 100;

	dialog = new t_recruit_dialog(this, m_frame, type, available, funds, cost);
	if (dialog->run_modal() == t_recruit_dialog::k_result_cancel)
		return;
	m_town->hire_creatures(type, dialog->get_amount(), cost);
	m_garrison_window->update();
	m_town->check_bonus_buildings(m_army, this, true);
	m_garrison_window->update();
	m_material_display.update();
	set_dwelling_icons();
	m_garrison_window->select_creature(m_town->get_garrison().find(type));
}

DATA_AT(0x00ad0698)
static t_external_string const k_text_tavern_empty("town_tavern_empty.misc");
DATA_AT(0x00ad0680)
static t_external_string const k_text_tavern_tomorrow("town_tavern_tomorrow.misc");
DATA_AT(0x00ad0668)
static t_external_string const k_buy_heroes_not_owner("town.buy_heroes_not_owner");

VA(0x008b57a0, 0x6f3)
void t_town_window::hire_hero(t_button* button)
{
	if (!m_frame->can_act())
	{
		ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
		return;
	}
	if (!local_player_owns_town())
	{
		ok_dialog(k_buy_heroes_not_owner);
		return;
	}
	if (m_town->get_tavern_delay() > 0)
	{
		std::string text;

		if (m_town->get_tavern_delay() == 1)
			text = k_text_tavern_tomorrow;
		else
			text = k_text_tavern_empty;
		text = replace_keywords(text, "%days", format_string("%i", m_town->get_tavern_delay()));
		ok_dialog(text, true, "", true);
		return;
	}

	t_counted_ptr<t_hire_hero_dialog> dialog;
	t_adventure_map*                  map = m_town->get_map();
	t_player*                         player = m_town->get_owner();
	int                               gold = player->get_funds()[k_gold];
	int                               costs[k_hero_class_basic_count];

	get_hero_hiring_cost(m_town->get_type(), costs);
	if (!m_town->get_garrison().can_add_hero())
		gold = 0;
	dialog = new t_hire_hero_dialog(costs, gold, *map, this, m_frame);
	dialog->set_cursor(get_cursor(false));
	if (dialog->run_modal() == t_hire_hero_dialog::k_result_cancel)
		return;

	t_default_hero hero = dialog->get_data();
	t_hero*        new_hero = map->create_hero(hero, get_alignment(hero.hero_class));

	player->spend(k_gold, costs[hero.hero_class]);
	new_hero->learn_spells(m_town);
	m_town->get_garrison().add(new_hero, t_creature_array::k_any_slot);
	m_garrison_window->select_creature(m_town->get_garrison().find(new_hero));
	m_garrison_window->update();
	m_material_display.update();
	set_dwelling_icons();
	m_town->set_tavern_delay(k_days_in_week);
	m_town->check_bonus_buildings(m_army.get(), this, true);
	m_garrison_window->update();
	update_nobility_display();
}

VA(0x008b5eb0, 0x158)
void t_town_window::setup_temp_army()
{
	if (m_army != NULL)
		return;
	if (!m_town->get_map()->get_local_player().can_create_army())
		return;

	t_adv_map_point point;

	m_temporary_army->get_creatures().clear();
	m_temporary_army->set_owner(m_town->get_map()->get_local_player_number());
	if (!m_town->find_adjacent_space(point, *m_temporary_army)
	    && !m_town->find_nearby_space(point, *m_temporary_army))
		return;
	m_army = m_temporary_army;
}

VA(0x008b6010, 0x96)
void t_town_window::create_army()
{
	t_army* army = m_frame->create_army(m_town, m_army.get(), m_temporary_army.get());

	if (army != NULL)
		m_army = army;
	m_town->set_visiting_army(army);
}

VA(0x008b60b0, 0x83)
bool t_town_window::menu_click(int item)
{
	if (!is_visible())
		return false;
	if (!m_frame->get_map()->is_network())
	{
		switch (item)
		{
			case k_cheat_free_materials:
				m_town->get_map()->add_free_materials();
				m_material_display.update();
				return true;
			case k_cheat_build_all_buildings:
				build_all();
				return true;
		}
	}
	return t_window::menu_click(item);
}

// What the images cost that a change to the town has to read.
VA(0x008b6140, 0xed)
int t_town_window::get_load_time(t_town* town)
{
	t_town_type    old_type = k_town_type_count;
	t_terrain_type old_terrain = k_terrain_count;
	t_town_type    type = town->get_type();
	t_terrain_type terrain = town->get_terrain();
	int            result = 0;

	if (m_town != NULL)
	{
		old_type = m_town->get_type();
		old_terrain = m_town->get_terrain();
	}
	if (old_type != type)
		result += get_layout_cache(type).get_load_cost();
	if (old_type != type || old_terrain != terrain)
		result += get_backdrop(type, terrain, get_scale_factor()).get_load_cost();
	return result;
}

VA(0x008b6410, 0x9c)
void t_town_window::enter_town()
{
	m_town->visit_town(m_town);
	if (m_army.get() != NULL)
		m_army->visit_town(m_town);
	update_nobility_display();
	check_for_grail();
	m_town->check_bonus_buildings(m_army.get(), this, true);
	update_creature_windows();
	update_nobility_display();
}

// Shows a town in the window: the first one, or another in place of the present one. On a
// change the old garrison rows are closed and the old town brought up to date, and the visiting
// army is the one remembered for the new town or else one found standing next to it. Only what
// differs is loaded again: layout, highlights and building windows when the kind of town
// changes, the backdrop when the kind or the terrain does, and the music only with the kind.
// The first layer of the backdrop is the picture itself, set with its bottom on that of
// "town_image"; the others lie on top of it.
VA(0x008b64b0, 0x51c)
void t_town_window::set_new_town(t_town* town, t_progress_handler* handler)
{
	t_town_type    old_type = k_town_type_count;
	t_terrain_type old_terrain = k_terrain_count;
	t_town_type    type = town->get_type();
	t_terrain_type terrain = town->get_terrain();

	if (m_town != NULL)
	{
		old_type = m_town->get_type();
		old_terrain = m_town->get_terrain();
		close_garrison_window();
		m_town->update_state();

		std::map<t_town*, t_counted_ptr<t_army> >::iterator i = m_visiting_armies.find(town);

		if (i != m_visiting_armies.end())
			m_army = i->second;
		if (m_army == NULL)
		{
			t_visiting_army_selector selector;

			m_army = selector.choose_visiting_army(town);
		}
		m_frame->select_town(town, false);
	}
	if (m_town == NULL || town->get_type() != m_town->get_type())
		set_town_music(town->get_type());
	m_town = town;
	m_town_name_window->set_text(town->get_name());
	create_garrison_window();
	set_dwelling_icons();
	if (old_type != type)
	{
		m_layout = get_layout_cache(type).get(handler);
		m_highlight_bitmaps = get_highlight(type);
	}
	if (old_type != type || old_terrain != terrain)
	{
		m_backdrop = get_backdrop(type, terrain, get_scale_factor()).get(handler);

		t_bitmap_group::iterator layer_ptr = m_backdrop->begin();
		t_bitmap_layer*          layer = (*layer_ptr).get();
		t_bitmap_layer*          town_image;
		t_screen_point           origin;

		layer_ptr++;
		town_image = m_interface_bitmaps->find("town_image");
		origin.y = town_image->get_rect().bottom - layer->get_height();
		origin.x = 0;

		if (m_backdrop_window != NULL)
			m_backdrop_window->set_bitmap(layer, false);
		else
		{
			m_backdrop_window = new t_bitmap_layer_window(layer, origin, this);
			m_backdrop_window->move_to_back();
		}
		if (old_type != type)
			create_building_windows();

		t_window_list::iterator window = m_backdrop_layers.begin();

		while (window != m_backdrop_layers.end())
		{
			(*window)->close();
			window++;
		}
		m_backdrop_layers.clear();
		while (layer_ptr != m_backdrop->end())
		{
			t_window* layer_window =
				new t_bitmap_layer_window((*layer_ptr).get(), t_screen_point(0, 0), m_backdrop_window);

			m_backdrop_layers.push_back(layer_window);
			layer_ptr++;
		}
	}
	create_buildings();
}

VA(0x008b6b80, 0x203)
void t_town_window::set_town(t_town* town)
{
	if (town == m_town)
		return;

	t_progress_bar_dialog* dialog = new t_progress_bar_dialog(this, "");
	t_progress_handler*    handler = dialog->get_handler();

	t_game_application::set_cursor_visible(false);
	handler->increment_maximum(get_load_time(town));
	set_new_town(town, handler);
	t_game_application::set_cursor_visible(true);
	dialog->close();
	enter_town();
}

VA(0x008b6d90, 0x77a)
void t_town_window::create_dwelling_icons()
{
	t_screen_point  origin = get_interface_origin();
	t_screen_rect   text_rect;
	t_screen_point  portrait_origin;
	t_screen_point  position;
	t_bitmap_layer* inset_layer;
	t_bitmap_layer* text_layer;
	t_bitmap_layer* layer;
	int             i;

	m_creature_rings = g_creature_rings.get();
	portrait_origin = m_creature_rings->find("portrait")->get_rect().top_left();
	inset_layer = m_creature_rings->find("inset");
	text_layer = m_creature_rings->find("inset_text");
	text_rect = text_layer->get_rect() - inset_layer->get_rect().top_left();
	for (i = 0; i < k_dwelling_icon_count; i++)
	{
		layer = m_interface_bitmaps->find(format_string("dwelling_%i", i + 1));
		if (layer == NULL)
			continue;

		t_dwelling_icon& icon = m_dwelling_icons[i];

		position = layer->get_rect().top_left() - origin;
		icon.button = new t_button(position, m_interface_window);
		icon.portrait
			= new t_bitmap_layer_cache_window(t_cached_ptr<t_bitmap_layer>(), t_screen_point(0, 0), icon.button, true);
		icon.button->set_released_image(icon.portrait);
	}
	layer = m_interface_bitmaps->find("creature_portrait_rings");
	if (layer != NULL)
	{
		// The parent keeps it.
		//
		// Evidence: the debug build keeps the new window in a variable, 9 bytes,
		// and nothing reads it.
		t_bitmap_layer_window* rings = new t_bitmap_layer_window(layer, -origin, m_interface_window);
	}
	for (i = 0; i < k_dwelling_icon_count; i++)
	{
		t_dwelling_icon& icon = m_dwelling_icons[i];

		if (icon.portrait == NULL)
			continue;
		position = m_interface_window->to_client(icon.button->get_screen_rect().top_left());
		icon.inset = new t_bitmap_layer_window(inset_layer, position - portrait_origin, m_interface_window);
		icon.inset->set_visible(false);
		icon.text = new t_text_window(get_font(text_rect.height()), text_rect, icon.inset, "", t_pixel_24(0, 0, 0));
		icon.text->set_justification(k_justify_center);
		icon.text->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	}
}

DATA_AT(0x00ad0650)
static t_external_string const k_text_purchase_creature("purchase_creature.town");

VA(0x008b79f0, 0x2c2)
static void add_creature_icon(t_town_window::t_dwelling_icon& icon, t_creature_type type, int growth, int population)
{
	if (icon.portrait == NULL)
		return;
	icon.creature = type;
	icon.portrait->set_bitmap(get_creature_portrait(icon.creature, k_small_portrait_size), false);

	std::string text;

	text = format_string("%i", (growth + k_population_scale / 2) / k_population_scale);
	text = replace_keywords(k_text_purchase_creature, "%creature_name", get_creature_name(icon.creature, 2, false, false),
	                        "%growth", text);
	icon.portrait->set_help_balloon_text(text);
	icon.inset->set_visible(true);
	icon.text->set_text(abbreviate_number(population, *icon.text->get_font(), icon.text->get_width()));
}

VA(0x008b7620, 0x3d0)
void t_town_window::set_dwelling_icons()
{
	int             next_icon = 0;
	t_town_type     type = m_town->get_type();
	std::string     text;
	t_town_building building;
	int             i;

	for (i = 0; i < k_dwelling_icon_count; i++)
	{
		t_dwelling_icon& icon = m_dwelling_icons[i];

		if (icon.portrait == NULL)
			continue;
		icon.button->set_visible(false);
		icon.inset->set_visible(false);
	}
	for (building = k_building_dwelling_1; building <= k_building_dwelling_8; enum_incr(building))
	{
		if (!m_town->has(building))
			continue;

		t_building_traits const& traits = get_traits(type, building);
		t_dwelling_icon&         icon = m_dwelling_icons[next_icon++];

		if (icon.portrait == NULL)
			continue;
		add_creature_icon(icon, traits.creature, m_town->get_growth(building), m_town->get_population(traits.creature));
		icon.button->set_click_handler(
			add_2nd_argument(bound_handler(*this, &t_town_window::buy_creatures), traits.creature));
		icon.button->set_right_click_handler(
			add_2nd_argument(bound_handler(*this, &t_town_window::display_growth_breakdown_window), building));
		icon.button->set_visible(true);
	}
	if (!m_town->has(k_building_creature_portal))
		return;

	t_dwelling_icon& icon = m_dwelling_icons[k_dwelling_icon_count - 1];

	if (icon.portrait == NULL)
		return;
	add_creature_icon(icon, m_town->get_portal_creature(), m_town->get_growth(k_building_creature_portal),
	                  m_town->get_portal_population());
	icon.button->set_click_handler(bound_handler(*this, &t_town_window::creature_portal_click));
	icon.button->set_right_click_handler(add_2nd_argument(
		bound_handler(*this, &t_town_window::display_growth_breakdown_window), k_building_creature_portal));
	icon.button->set_visible(true);
}

DATA_AT(0x00ad0638)
static t_external_string const k_no_mage_guild("no_mage_guild.misc");

VA(0x008b7dd0, 0x179)
void t_town_window::mage_guild(t_button* button)
{
	if (m_town->has(k_building_mage_guild_1))
	{
		t_mage_guild_window* window = new t_mage_guild_window(m_town, m_army.get(), this, m_frame);

		window->run_modal();
	}
	else
		ok_dialog(k_no_mage_guild, true, "", true);
}

DATA_AT(0x00ad0620)
static t_external_string const k_text_no_armies_for_blacksmith("no_armies_for_blacksmith.text");

VA(0x008b8060, 0x197)
void t_town_window::blacksmith(t_button* button)
{
	if (m_garrison_window->get_army()->empty() && (m_visiting_army_window == NULL || m_visiting_army_window->get_army()->empty()))
	{
		ok_dialog(k_text_no_armies_for_blacksmith, false);
		return;
	}

	t_blacksmith_window* window = new t_blacksmith_window(m_town, m_army.get(), m_frame, this);

	window->run_modal();
	update_creature_windows();
	m_material_display.update();
}

DATA_AT(0x00ad0608)
static t_external_string const k_castle_no_dwellings("town.castle_no_dwellings");

VA(0x008b8310, 0x229)
void t_town_window::castle(t_button* button)
{
	bool            has_dwelling = m_town->has(k_building_creature_portal);
	t_town_building building;

	for (building = k_building_dwelling_1; building <= k_building_dwelling_8; enum_incr(building))
	{
		if (m_town->has(building))
		{
			has_dwelling = true;
			break;
		}
	}
	if (has_dwelling)
	{
		t_counted_ptr<t_castle_window> window;

		window = new t_castle_window(m_town, this, get_recruitment_discount());
		window->run_modal();
		m_town->check_bonus_buildings(m_army.get(), this, true);
		update_creature_windows();
		set_dwelling_icons();
		m_material_display.update();
	}
	else
		ok_dialog(k_castle_no_dwellings, true, "", true);
}

VA(0x008b8540, 0x14)
void t_town_window::display_growth_breakdown_window(t_button* button, t_town_building building)
{
	m_town->display_growth_breakdown_window(building, this);
}

// Retail bug: unlike the other buttons of the town it does not ask can_act(). In the turn of
// another player of a network game it seems to work, and with the next map all is as before.
VA(0x008b8560, 0xcc)
void t_town_window::skeleton_transformer(t_button* button)
{
	t_counted_ptr<t_skeleton_transformer_window> window
		= new t_skeleton_transformer_window(this, m_town, m_army.get());

	window->run_modal();
	update_creature_windows();
}

VA(0x008b8630, 0x47)
void t_town_window::on_close()
{
	stop_listening();
	if (g_cheats_window != NULL && g_cheats_window->is_open())
		g_cheats_window->close();
	g_cheats_window = NULL;
}

// Retail bug: a freed hero goes into the garrison, and nothing draws the garrison anew. The hero
// is seen there only after the next change of the garrison or when the town is opened again.
VA(0x008b8680, 0x11f)
void t_town_window::prison(t_button* button)
{
	if (m_frame->can_act() && same_team(m_town->get_owner(), &m_town->get_map()->get_local_player()))
		m_town->free_prisoners();

	t_counted_ptr<t_town_prison_window> window = new t_town_prison_window(m_town, m_frame, this);

	window->run_modal();
}

VA(0x008b87a0, 0x10b)
void t_town_window::seminary(t_button* button)
{
	t_building_traits const& traits = get_traits(m_town->get_type(), k_building_seminary);
	t_seminary_window*       window = new t_seminary_window(m_town, m_army, *m_town, traits.name,
	                                                        m_town->get_school_skills(), this, m_frame);

	window->run_modal();
	m_material_display.update();
	m_town->learn_spells(m_town);
	if (m_army.get() != NULL)
		m_army->learn_spells(m_town);
	update_nobility_display();
}

VA(0x008b88b0, 0x10b)
void t_town_window::university(t_button* button)
{
	t_building_traits const& traits = get_traits(m_town->get_type(), k_building_university);
	t_seminary_window*       window = new t_seminary_window(m_town, m_army, *m_town, traits.name,
	                                                        m_town->get_school_skills(), this, m_frame);

	window->run_modal();
	m_material_display.update();
	m_town->learn_spells(m_town);
	if (m_army.get() != NULL)
		m_army->learn_spells(m_town);
	update_nobility_display();
}

DATA_AT(0x00ad05f0)
static t_external_string const k_text_no_place_for_boat("town_no_place_for_boat.misc");
DATA_AT(0x00ad05d8)
static t_external_string const k_text_no_money_for_boat("town_no_money_for_boat.misc");
DATA_AT(0x00ad05c0)
static t_external_string const k_text_buy_boat("town_buy_boat.misc");
DATA_AT(0x00ad05a8)
static t_external_string const k_text_ship_built("town_ship_built.misc");
DATA_AT(0x00ad0590)
static t_external_string const k_cannot_build_boat_in_enemy("town_cannot_build_boat_in_enemy.misc");

// Retail bug: the player whose turn it is pays and gets the ship, which can be an ally of the
// owner.
VA(0x008b8f10, 0x44c)
void t_town_window::build_ship(t_button* button)
{
	t_material_array              cost;
	std::string                   text;
	t_counted_ptr<t_basic_dialog> dialog;
	bool                          can_buy = false;
	t_adv_map_point               point;
	t_player&                     player = m_town->get_map()->get_current_player();

	dialog = new t_basic_dialog(NULL);
	cost[k_gold] = k_ship_gold_cost;
	cost[k_wood] = k_ship_wood_cost;
	if (!m_frame->can_act())
		text = m_frame->get_cannot_act_text();
	else if (!same_team(m_town->get_owner(), &player))
		text = k_cannot_build_boat_in_enemy;
	else if (!m_town->find_new_ship_position(point, false))
		text = k_text_no_place_for_boat;
	else
	{
		dialog->add_materials(cost, true);
		if (player.get_funds() < cost)
			text = k_text_no_money_for_boat;
		else
		{
			text = k_text_buy_boat;
			dialog->add_cancel_button();
			dialog->set_default_result(t_basic_dialog::k_result_cancel);
			can_buy = true;
		}
		text = replace_keywords(text, cost);
	}
	dialog->add_ok_button();
	dialog->set_text(text);
	dialog->open();
	if (dialog->run_modal() == t_basic_dialog::k_result_cancel)
		return;
	if (!can_buy)
		return;
	m_town->build_ship();
	player.spend(cost);
	m_material_display.update();
	ok_dialog(k_text_ship_built, false);
}

void t_town_window::update_creature_windows()
{
	if (m_garrison_window)
		m_garrison_window->update();
	if (m_visiting_army_window)
		m_visiting_army_window->update();
}

VA(0x008b9360, 0xda)
void t_town_window::describe_building(t_button* button, t_town_building building)
{
	t_building_traits const&      traits = get_traits(m_town->get_type(), building);
	t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(this);

	dialog->set_text(traits.help_text);
	dialog->add_ok_button();
	dialog->set_default_result(t_basic_dialog::k_result_ok);
	dialog->set_title(traits.name);
	dialog->open();
	dialog->run_modal();
}

DATA_AT(0x00ad0578)
static t_external_string const k_treasury_left_click("treasury_left_click.town");

VA(0x008b9550, 0x162)
void t_town_window::describe_treasury(t_button* button)
{
	t_building_traits const&      traits = get_traits(m_town->get_type(), k_building_treasury);
	t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(this);
	std::string                   text = replace_keywords(k_treasury_left_click, m_town->get_last_treasury_bonus(), k_gold);

	dialog->set_text(text);
	dialog->add_ok_button();
	dialog->set_default_result(t_basic_dialog::k_result_ok);
	dialog->add_material(k_gold, m_town->get_last_treasury_bonus(), true, false);
	dialog->set_title(traits.name);
	dialog->open();
	dialog->run_modal();
}

DATA_AT(0x00ad0560)
static t_external_string const k_town_mana_vortex_no_heroes("mana_vortex.no_heroes.town");
DATA_AT(0x00ad0548)
static t_external_string const k_town_mana_vortex_already_used_plural("mana_vortex.already_used_plural.town");
DATA_AT(0x00ad0530)
static t_external_string const k_town_mana_vortex_already_used_singular("mana_vortex.already_used_singular.town");
DATA_AT(0x00ad0518)
static t_external_string const k_town_mana_vortex_already_full_plural("mana_vortex.already_full_plural.town");
DATA_AT(0x00ad0500)
static t_external_string const k_town_mana_vortex_already_full_singular("mana_vortex.already_full_singular.town");
DATA_AT(0x00ad04e8)
static t_external_string const k_town_mana_vortex_initial("mana_vortex.initial.town");
DATA_AT(0x00ad04d0)
static t_external_string const k_town_mana_vortex_accepted("mana_vortex.accepted.town");
DATA_AT(0x00ad04b8)
static t_external_string const k_town_mana_vortex_not_owner("mana_vortex.not_owner.town");

// The mana vortex of the town was clicked. The reasons against it come in this order: it is
// used up for some more days, the player cannot act now, the town is not the local player's,
// neither the garrison nor the visiting army has anyone (then the building is only described),
// they have no hero, or every hero has twice the maximum of spell points or more. Otherwise
// the dialog offers the heroes below that mark, and if it is confirmed the vortex is used up.
VA(0x008b9f40, 0x917)
void t_town_window::mana_vortex(t_button* button)
{
	t_creature_array         garrison_creatures;
	t_creature_array         army_creatures;
	bool                     has_garrison_army = false;
	bool                     has_army = false;
	bool                     has_heroes = false;
	bool                     can_use = false;
	std::vector<t_hero*>     full_heroes;
	t_building_traits const& traits = get_traits(m_town->get_type(), k_building_mana_vortex);
	int                      i;

	if (m_town->get_mana_vortex_delay() > 0)
	{
		std::string text;

		if (m_town->get_mana_vortex_delay() == 1)
			text = k_town_mana_vortex_already_used_singular;
		else
			text = k_town_mana_vortex_already_used_plural;
		text = replace_keywords(text, "%days_remaining", format_string("%d", m_town->get_mana_vortex_delay()));
		ok_dialog(text);
		return;
	}
	if (!m_frame->can_act())
	{
		ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
		return;
	}
	if (!local_player_owns_town())
	{
		ok_dialog(k_town_mana_vortex_not_owner);
		return;
	}
	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (m_town->get_garrison()[i].get_number() > 0)
			has_garrison_army = true;

		t_hero* hero = m_town->get_garrison()[i].get_hero();

		if (hero == NULL)
			continue;
		has_heroes = true;
		if (hero->get_spell_points() >= hero->get_maximum_spell_points() * 2)
			full_heroes.push_back(hero);
		else
		{
			can_use = true;

			t_counted_ptr<t_creature_stack> stack = hero;

			garrison_creatures.swap(stack, i);
		}
	}
	if (m_army.get() != NULL)
	{
		for (i = 0; i < t_creature_array::k_size; i++)
		{
			if (m_army->get_creatures()[i].get_number() > 0)
				has_army = true;

			t_hero* hero = m_army->get_creatures()[i].get_hero();

			if (hero == NULL)
				continue;
			has_heroes = true;
			if (hero->get_spell_points() >= hero->get_maximum_spell_points() * 2)
				full_heroes.push_back(hero);
			else
			{
				can_use = true;

				t_counted_ptr<t_creature_stack> stack = hero;

				army_creatures.swap(stack, i);
			}
		}
	}
	if (!has_garrison_army && !has_army)
	{
		describe_building(button, k_building_mana_vortex);
		return;
	}
	if (!has_heroes)
	{
		ok_dialog(k_town_mana_vortex_no_heroes);
		return;
	}
	if (!can_use)
	{
		std::string text;

		if (full_heroes.size() == 1)
			text = k_town_mana_vortex_already_full_singular;
		else
			text = k_town_mana_vortex_already_full_plural;
		text = replace_keywords(text, full_heroes);
		ok_dialog(text);
		return;
	}

	t_counted_ptr<t_dialog_mana_vortex> window;

	window = new t_dialog_mana_vortex(this, m_frame);
	window->init_dialog(&garrison_creatures, m_army.get() != NULL ? &army_creatures : NULL, traits.name, k_town_mana_vortex_initial,
	                    k_town_mana_vortex_accepted);
	if (window->run_modal() != t_dialog_mana_vortex::k_result_cancel)
	{
		m_town->use_up_mana_vortex();
		update_creature_windows();
	}
}

DATA_AT(0x00ad04a0)
static t_external_string const k_grail_offer_title("grail_offer.title");
DATA_AT(0x00ad0488)
static t_external_string const k_grail_offer_text("grail_offer.text");
DATA_AT(0x00ad0470)
static t_external_string const k_grail_refused_title("grail_refused.title");
DATA_AT(0x00ad0458)
static t_external_string const k_grail_refused_text("grail_refused.text");
DATA_AT(0x00ad0440)
static t_external_string const k_grail_already_built_title("grail_already_built.title");
DATA_AT(0x00ad0428)
static t_external_string const k_grail_already_built_text("grail_already_built.text");

// Offers the player to build the grail that a creature in the town carries.
VA(0x008baec0, 0x763)
void t_town_window::check_for_grail()
{
	if (!m_frame->can_act() || m_town->get_owner_number() != m_town->get_map()->get_local_player_number())
		return;

	t_artifact const* artifact = NULL;
	t_creature_stack* holder = NULL;
	bool              in_backpack;
	int               slot;
	t_creature_array* armies[t_town::k_army_count];
	int               i;

	armies[t_town::k_garrison] = m_town;
	if (m_army.get() != NULL)
		armies[t_town::k_visiting_army] = &m_army->get_creatures();
	else
		armies[t_town::k_visiting_army] = NULL;
	for (i = 0; artifact == NULL && i < ELEMENTS_OF(armies); i++)
	{
		if (armies[i] == NULL || armies[i]->get_owner_number() != m_town->get_map()->get_local_player_number())
			continue;
		for (int j = 0; artifact == NULL && j < t_creature_array::k_size; j++)
		{
			t_creature_stack& stack = (*armies[i])[j];
			int               count = stack.get_backpack_count();
			int               k;

			for (k = 0; artifact == NULL && k < count; k++)
			{
				t_artifact const& backpack_artifact = stack.get_backpack_slot(k);

				if (backpack_artifact.has_effect(k_artifact_effect_grail))
				{
					artifact = &backpack_artifact;
					holder = &stack;
					in_backpack = true;
					slot = k;
				}
			}
			for (t_artifact_slot worn_slot = t_artifact_slot(0); artifact == NULL && worn_slot < k_artifact_slot_hero_count;
			     enum_incr(worn_slot))
			{
				t_artifact const& worn_artifact = stack.get_artifact(worn_slot);

				if (worn_artifact.has_effect(k_artifact_effect_grail))
				{
					artifact = &worn_artifact;
					holder = &stack;
					in_backpack = false;
					slot = worn_slot;
				}
			}
		}
	}
	if (artifact != NULL)
	{
		t_hero_keyword_replacer replacer;

		replacer.add_artifact(*artifact);
		replacer.add_keyword("%building_name", get_traits(m_town->get_type(), k_building_grail).name);

		bool was_asked = m_checked_for_grail.find(m_town) != m_checked_for_grail.end();

		m_checked_for_grail.insert(m_town);
		if (m_town->has(k_building_grail))
		{
			if (!was_asked)
				ok_dialog(replacer(k_grail_already_built_text), true, replacer(k_grail_already_built_title));
		}
		else if (!m_town->is_enabled(k_building_grail, false))
		{
			if (!was_asked)
				ok_dialog(replacer(k_grail_refused_text), true, replacer(k_grail_refused_title));
		}
		else
		{
			t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(this);

			dialog->set_title(replacer(k_grail_offer_title));
			dialog->set_text(replacer(k_grail_offer_text));
			dialog->add_ok_button();
			dialog->add_cancel_button();
			dialog->set_default_result(t_basic_dialog::k_result_cancel);
			dialog->open();
			if (dialog->run_modal() != t_basic_dialog::k_result_cancel)
			{
				m_town->create_building(k_building_grail);
				fade_in(k_building_grail, false);
				if (in_backpack)
					holder->remove_backpack(slot);
				else
				{
					t_hero* hero = holder->get_hero();

					assert(hero != NULL);
					if (hero != NULL)
						hero->remove(t_artifact_slot(slot));
				}
			}
		}
	}
}

DATA_AT(0x00ad0410)
static t_external_string const k_lord_portrait_help_balloon("town_lord_portrait_help_balloon.misc");

VA(0x008bb740, 0x2ff)
void t_town_window::update_nobility_display()
{
	t_hero* hero = m_town->get_best_nobility_hero();

	if (hero == NULL || hero->get_skill(k_skill_nobility) == k_mastery_none)
	{
		m_lord_border->set_visible(false);
		m_lord_button->set_visible(false);
		return;
	}
	m_lord_border->set_visible(true);

	t_cached_ptr<t_bitmap_layer> portrait = hero->get_portrait(k_small_portrait_size, false);

	m_lord_portrait->set_bitmap(portrait, false);

	t_hero_keyword_replacer replacer;

	replacer.add_hero(hero);
	replacer.add_keyword("%skill", get_name(t_skill(k_skill_nobility, hero->get_skill(k_skill_nobility))));
	replacer.add_keyword("%town_name", m_town->get_name());
	m_lord_button->set_help_balloon_text(replacer(k_lord_portrait_help_balloon));
	m_lord_button->set_visible(true);
}

DATA_AT(0x00ad03f8)
static t_external_string const k_no_lords("town.no_lords");
DATA_AT(0x00ad03e0)
static t_external_string const k_choose_lord_not_owner("town.choose_lord_not_owner");

// Retail bug: the growth of the creatures can be another one now, but the balloons of the dwellings
// keep the old number, because nothing calls set_dwelling_icons().
VA(0x008bbc60, 0x39a)
void t_town_window::choose_lord()
{
	if (!m_frame->can_act())
	{
		ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
		return;
	}
	if (m_town->get_owner_number() != m_town->get_map()->get_local_player_number())
	{
		ok_dialog(k_choose_lord_not_owner);
		return;
	}

	std::vector<t_hero*> heroes;
	t_creature_array*    armies[t_town::k_army_count];
	int                  i;

	armies[t_town::k_garrison] = m_town;
	if (m_army.get() != NULL)
		armies[t_town::k_visiting_army] = &m_army->get_creatures();
	else
		armies[t_town::k_visiting_army] = NULL;
	for (i = 0; i < ELEMENTS_OF(armies); i++)
	{
		if (armies[i] == NULL || armies[i]->get_owner_number() != m_town->get_owner_number())
			continue;
		for (int j = 0; j < t_creature_array::k_size; j++)
		{
			t_hero* hero = (*armies[i])[j].get_hero();

			if (hero != NULL && hero->get_skill_power(k_skill_nobility) > 0 && !hero->is_dead())
				heroes.push_back(hero);
		}
	}
	if (heroes.empty())
	{
		ok_dialog(k_no_lords, true, k_choose_lord_title);
		return;
	}

	t_counted_ptr<t_dialog_choose_lord> dialog = new t_dialog_choose_lord(heroes, m_town, this);

	if (dialog->run_modal() != t_dialog_choose_lord::k_result_cancel)
		update_nobility_display();
}

VA(0x008bc000, 0x11b)
t_counted_ptr<t_army> t_town_window::get_trading_army(t_town* town)
{
	if (town == m_town)
		return m_army;

	std::map<t_town*, t_counted_ptr<t_army> >::iterator i = m_visiting_armies.find(town);

	if (i != m_visiting_armies.end())
		return i->second;

	t_visiting_army_selector selector;
	t_counted_ptr<t_army>    army = selector.choose_visiting_army(town);

	return army;
}

VA(0x008bc120, 0x15a)
void t_town_window::set_trading_army(t_town* town, t_counted_ptr<t_army> army)
{
	if (town == m_town)
		m_army = army;
	else
	{
		std::map<t_town*, t_counted_ptr<t_army> >::iterator i = m_visiting_armies.lower_bound(town);

		if (i != m_visiting_armies.end() && i->first == town && i->second == army)
			return;

		std::map<t_town*, t_counted_ptr<t_army> >::value_type value(town, army);

		i = m_visiting_armies.insert(i, value);
		i->second = army;
	}
}

DATA_AT(0x00ad03c8)
static t_external_string const k_no_caravan_building("caravan.no_caravan_building");

VA(0x008bc390, 0x2e5)
void t_town_window::display_caravan_window()
{
	if (!m_town->has(k_building_caravan))
	{
		ok_dialog(k_no_caravan_building);
		return;
	}

	int result;

	{
		t_counted_ptr<t_dialog_caravan_initial> dialog;

		dialog = new t_dialog_caravan_initial(this, m_town);
		result = dialog->run_modal();
	}
	switch (result)
	{
		case t_dialog_caravan_initial::k_result_create:
			caravan_create();
			break;
		case t_dialog_caravan_initial::k_result_view:
			caravan_view();
			break;
		case t_dialog_caravan_initial::k_result_arrived:
			caravan_handle_arrivals();
			break;
	}
	m_material_display.update();
}

VA(0x008bc680, 0x17f)
void t_town_window::caravan_create()
{
	t_counted_ptr<t_dialog_caravan_creation> dialog;

	dialog = new t_dialog_caravan_creation(m_town->get_map(), this, m_frame, m_town);
	if (!dialog->init_dialog())
		return;
	dialog->run_modal();
	close_garrison_window();

	std::map<t_town*, t_counted_ptr<t_army> >::iterator i = m_visiting_armies.find(m_town);

	if (i != m_visiting_armies.end())
		m_army = i->second;
	create_garrison_window();
}

VA(0x008bc800, 0x16f)
void t_town_window::caravan_handle_arrivals()
{
	t_counted_ptr<t_dialog_caravan_arrivals> dialog = new t_dialog_caravan_arrivals(this, m_town, m_town->get_map());

	if (dialog->init_dialog(m_army.get()))
	{
		dialog->run_modal();
		enter_town();
	}
}

VA(0x008bc970, 0xc2)
void t_town_window::caravan_view()
{
	t_counted_ptr<t_dialog_caravan_view> dialog = new t_dialog_caravan_view(this, m_frame, *m_town->get_map());

	if (dialog->init_dialog(m_town))
		dialog->run_modal();
}

// Retail bug: the arrows to the left and right do not know which row the mouse has chosen. After a
// click on a creature of the visiting army they go on in the garrison.
VA(0x008bca40, 0x6a7)
bool t_town_window::key_down(t_key_event event)
{
	assert(m_town != NULL);
	if (event.check_key_event(g_chat_key))
	{
		t_counted_ptr<t_chat_processor> processor = m_frame->get_chat_processor();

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
		if (!m_frame->get_map()->is_network())
		{
			g_cheats_window = NULL;
			g_cheats_window = new t_dialog_cheat(this, m_frame->get_map());
		}
		return true;
	}
	if (event.check_key_event(k_hot_key_purchase_building.c_str()[0]))
	{
		menu_buy_building();
		return true;
	}
	if (event.check_key_event(k_hot_key_hire_hero.c_str()[0]))
	{
		if (m_town->has(k_building_tavern))
			hire_hero(NULL);
		return true;
	}
	if (event.check_key_event(k_hot_key_recruit_creature.c_str()[0]))
	{
		castle(NULL);
		return true;
	}
	if (event.check_key_event(k_hot_key_view_caravan.c_str()[0], k_shift_modifier))
	{
		display_caravan_window();
		return true;
	}
	if (event.check_key_event(k_hot_key_mage_guild.c_str()[0]))
	{
		mage_guild(NULL);
		return true;
	}
	if (event.check_key_event(k_hot_key_marketplace.c_str()[0]))
	{
		marketplace();
		return true;
	}
	if (event.check_key_event(' '))
	{
		if (!m_frame->can_act())
		{
			ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
			return true;
		}

		t_adventure_map* map = m_frame->get_map();
		int              player_number = map->get_local_player_number();

		if (m_visiting_army_window && m_visiting_army_window->get_army()
		    && m_visiting_army_window->get_army()->get_owner_number() == player_number
		    && m_town->get_owner_number() == player_number)
			m_visiting_army_window->swap(m_garrison_window);
		return true;
	}
	if (event.code == k_key_right || event.code == k_keypad_6)
	{
		if (g_game_keys[k_game_key_right])
		{
			if (m_visiting_army_window != NULL && m_is_army_selected)
			{
				if (m_visiting_army_window->select_next())
				{
					m_is_army_selected = false;
					m_garrison_window->select_first_valid(0, false);
				}
			}
			else if (m_garrison_window->select_next() && m_visiting_army_window != NULL)
			{
				m_is_army_selected = true;
				m_visiting_army_window->select_first_valid(0, false);
			}
		}
		return true;
	}
	if (event.code == k_key_left || event.code == k_keypad_4)
	{
		if (g_game_keys[k_game_key_left])
		{
			if (m_visiting_army_window != NULL && m_is_army_selected)
			{
				if (m_visiting_army_window->select_prev())
				{
					m_is_army_selected = false;
					m_garrison_window->select_first_valid(t_creature_array::k_size - 1, true);
				}
			}
			else if (m_garrison_window->select_prev() && m_visiting_army_window != NULL)
			{
				m_is_army_selected = true;
				m_visiting_army_window->select_first_valid(t_creature_array::k_size - 1, true);
			}
		}
		return true;
	}
	return t_window::key_down(event);
}

bool t_town_window::local_player_owns_town() const
{
	t_adventure_map* map = m_town->get_map();
	int              player_number = map->get_local_player_number();

	return player_number == m_town->get_owner_number();
}

VA(0x008bd0f0, 0xba)
void t_town_window::trigger_temporary_army_events()
{
	if (m_army.get() != NULL)
		m_army->trigger_events();

	std::map<t_town*, t_counted_ptr<t_army> >::iterator i;

	for (i = m_visiting_armies.begin(); i != m_visiting_armies.end(); i++)
	{
		if (m_town->get_map()->is_game_over())
			break;
		if (i->second.get() != NULL && !i->second->empty())
			i->second->trigger_events();
	}
}

VA(0x008bd1b0, 0xb)
void t_town_window::update_materials()
{
	m_material_display.update();
}

VA(0x008bd1c0, 0x112)
bool t_town_window::process_message(t_counted_ptr<t_network_message> message)
{
	if (message->get_type() == k_message_chat && m_chat_window == NULL)
		get_dialog_sound(k_dialog_sound_cyclops_melee)->play(get_sound_volume());
	return false;
}

VA(0x008bd2e0, 0x13)
void t_town_window::on_materials_changed()
{
	if (is_open())
		m_material_display.update();
}

// Closes the window with all dialogs over it.
VA(0x008bd300, 0xaf)
void t_town_window::close_with_dialogs()
{
	t_counted_ptr<t_town_window> reference(this);

	if (!is_open())
		return;
	if (!m_frame->close_modal_dialog())
		m_close_callback.start(0, bound_handler(*this, &t_town_window::close_with_dialogs));
}

VA(0x008bd3b0, 0x36)
void t_town_window::on_towns_changed()
{
	if (is_open())
	{
		m_town_list->update();
		if (m_town != NULL && m_town->get_information_level() < k_mastery_grandmaster)
			close_with_dialogs();
	}
}

VA(0x008bd3f0, 0x3e)
void t_town_window::close_dialog()
{
	if (is_open())
		close_click(NULL);
}
