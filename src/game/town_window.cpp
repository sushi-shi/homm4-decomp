// The window of a town.
#include "precompiled.h"

#include "town_window.h"

#include "abstract_resource_cache.h"
#include "adjusted_animation_cache.h"
#include "adjusted_bitmap_cache.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "animated_window.h"
#include "army.h"
#include "army_dialog_base.h"
#include "bitmap_group_24.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "bitmap_layer_window.h"
#include "blended_bitmap_window.h"
#include "building_traits.h"
#include "button.h"
#include "button_cache.h"
#include "buy_building_window.h"
#include "creature_array.h"
#include "creature_array_window.h"
#include "creature_traits.h"
#include "dialog_cheat.h"
#include "dialog_creature_portal.h"
#include "external_string.h"
#include "font.h"
#include "foreign_creature_array_window_controls.h"
#include "format_string.h"
#include "handler.h"
#include "idle_processor.h"
#include "interface_help.h"
#include "key_event.h"
#include "keyword_replacer.h"
#include "music.h"
#include "network_manager.h"
#include "options.h"
#include "player.h"
#include "progress_bar_dialog.h"
#include "progress_handler.h"
#include "recruit_dialog.h"
#include "scale_bitmap.h"
#include "scaled_animation_cache.h"
#include "scroll_menu.h"
#include "scrollbar.h"
#include "simple_dialog.h"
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
#include "town_type.h"
#include "va.h"
#include "windows_game.h"

#include <algorithm>
#include <list>
#include <string.h>
#include <string>
#include <vector>

extern t_external_string const k_text_marketplace;

DATA(0x00ad09f0)
t_button_cache g_divide_button("button.split");
DATA(0x00ad09e0)
t_button_cache g_divide_single_button("button.split_single");
DATA(0x00ad09d0)
extern t_button_cache const k_move_garrison_down_button("button.move_garrison_down");
DATA(0x00ad09c0)
extern t_button_cache const k_move_up_button("button.move_up");
DATA(0x00ad09a8)
extern t_external_string const k_buy_creatures_not_owner("town.buy_creatures_not_owner");
DATA(0x00ad0990)
extern t_external_string const k_buy_building_not_owner("town.buy_building_not_owner");
DATA(0x00ad0988)
t_bitmap_group_cache g_interface_800("town.0800");
DATA(0x00ad0980)
t_bitmap_group_cache g_interface_1024("town.1024");
DATA(0x00ad0978)
t_bitmap_group_cache g_interface_1280("town.1280");
DATA(0x00ad0960)
static t_external_string const k_hotkeys_purchase_building("purchase_building.hot_keys");
DATA(0x00ad0948)
static t_external_string const k_hotkeys_hire_hero("hire_hero.hot_keys");
DATA(0x00ad0930)
static t_external_string const k_hotkeys_recruit_creature("recruit_creature.hot_keys");
DATA(0x00ad0918)
static t_external_string const k_hotkeys_mage_guild("mage_guild.hot_keys");
DATA(0x00ad0900)
static t_external_string const k_hotkeys_split_creatures("split_creatures.hot_keys");
DATA(0x00ad08e8)
static t_external_string const k_hotkeys_lordship("lordship.hot_keys");
DATA(0x00ad08d0)
static t_external_string const k_hotkeys_view_caravan("view_caravan_town.hot_keys");
DATA(0x00ad08b8)
static t_external_string const k_hotkeys_marketplace("marketplace.hot_keys");
DATA(0x00ad08b0)
static t_counted_ptr<t_dialog_cheat> g_cheat_dialog;
DATA(0x00ad08a8)
static t_sound_cache g_old_music; // that played before the town was opened

namespace
{
	double const k_scale_per_pixel = 1.0 / 1280; // the pictures of the towns are made for the widest screen
	int const    k_highlight_brightness = 384;   // in parts of 256

	// Remembers the music that plays and begins that of the town.
	VA(0x008aad20, 0x38b)
	void set_town_music(t_town_type type)
	{
		DATA(0x00ad0870)
		static t_sound_cache const k_music[k_town_type_count] = {
			t_sound_cache("town.life"),  t_sound_cache("town.order"),  t_sound_cache("town.death"),
			t_sound_cache("town.chaos"), t_sound_cache("town.nature"), t_sound_cache("town.might"),
		};

		g_old_music = get_music_playing();
		play_music(k_music[type]);
	}

	// What lies behind the buildings, for each kind of town on each terrain.
	class t_backdrop_caches
	{
	public:
		t_backdrop_caches(double scale);

		t_bitmap_group_cache& get(t_town_type town, t_terrain_type terrain)
		{
			return m_caches[town][terrain];
		}
		double get_scale() const
		{
			return m_scale;
		}

	private:
		double               m_scale;
		t_bitmap_group_cache m_caches[k_town_type_count][k_terrain_count];
	};

	// The image with the buildings of a town, which remembers where the layers stood before it was made smaller.
	class t_layout_cache_data : public t_conversion_cache_data<t_bitmap_group_24, t_bitmap_group>
	{
	public:
		t_layout_cache_data(std::string const& name, double scale)
			: t_conversion_cache_data<t_bitmap_group_24, t_bitmap_group>(name)
		{
			m_scale = scale;
		}

		t_screen_point get_unscaled_origin(std::string const& name) const;

	private:
		struct t_layer_origin
		{
			bool operator<(std::string const& other_name) const
			{
				return _strcmpi(name.c_str(), other_name.c_str()) < 0;
			}

			std::string    name;
			t_screen_point origin;
		};

		virtual t_bitmap_group* do_read(std::streambuf& stream, t_progress_handler* handler);

		std::vector<t_layer_origin> m_origins; // sorted by name
		double                      m_scale;
	};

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
	};

	// The buildings of all kinds of towns, and the brighter ones for the building under the mouse.
	class t_layout_array
	{
	public:
		t_layout_array(double scale);

		t_layout_cache get_cache(t_town_type type) const
		{
			return m_caches[type];
		}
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
	};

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
	};

	// Lets buildings appear and vanish.
	class t_animator : public t_idle_processor
	{
	public:
		t_animator(t_town_window* window)
			: t_idle_processor(0, 50), m_window(window)
		{
		}

		virtual void on_idle();

	private:
		t_town_window* m_window;
	};

	// Finds the army of the player that stands at the town, if possible the one that was in it before.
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

VA(0x008ab0d0, 0x270)
t_backdrop_caches::t_backdrop_caches(double scale)
{
	std::string name;
	int         town;
	int         terrain;

	m_scale = scale;
	for (town = 0; town < k_town_type_count; town++)
	{
		for (terrain = k_terrain_grass; terrain <= k_terrain_subterranean; terrain++)
		{
			name = "town.";
			name += k_town_keyword[town];
			name += ".";
			name += k_terrain_keyword[terrain];
			m_caches[town][terrain] = t_bitmap_group_cache(name, scale);
		}
		std::fill_n(&m_caches[town][k_terrain_river], k_terrain_count - k_terrain_river, m_caches[town][k_terrain_grass]);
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
	int         town;

	m_scale = scale;
	for (town = 0; town < k_town_type_count; town++)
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
	std::string name;
	std::string prefix;
	int         town;
	int         building;

	m_scale = scale;
	for (town = 0; town < k_town_type_count; town++)
	{
		prefix = "town.";
		prefix += k_town_keyword[town];
		prefix += ".";
		for (building = 0; building < k_town_building_count; building++)
		{
			t_town_type     type = static_cast<t_town_type>(town);
			t_town_building town_building = static_cast<t_town_building>(building);

			if (!is_legal(type, town_building) && building != k_building_grail)
				continue;
			name = prefix;
			name += get_traits(type, town_building).layer_name;
			m_caches[town][building] = t_scaled_animation_cache(name, scale);
			m_highlights[town][building] = t_adjusted_animation_cache(m_caches[town][building], k_highlight_brightness);
		}
	}
}

VA(0x008abb90, 0xad)
t_screen_point t_layout_cache_data::get_unscaled_origin(std::string const& name) const
{
	std::vector<t_layer_origin>::const_iterator origin = std::lower_bound(m_origins.begin(), m_origins.end(), name);

	if (origin == m_origins.end())
		return t_screen_point(0, 0);
	return origin->origin;
}

VA(0x008abc40, 0x20b)
t_bitmap_group* t_layout_cache_data::do_read(std::streambuf& stream, t_progress_handler* handler)
{
	t_bitmap_group*   result = 0;
	t_bitmap_group_24 group;

	if (group.read(stream, handler))
	{
		// Evidence: the function calls get_main_window_rect and does nothing with the result.
		t_screen_rect window_rect = get_main_window_rect();

		if (m_origins.size() == 0)
		{
			t_bitmap_group_24::iterator layer = group.begin();
			t_layer_origin              origin;

			for (; layer != group.end(); layer++)
			{
				origin.name = layer->get_name();
				origin.origin = layer->get_rect().top_left();
				m_origins.push_back(origin);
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
	m_army = 0;
	if (!same_team(town->get_owner(), &m_map->get_local_player()))
		return 0;

	t_adv_map_point point;

	town->scan_adjacent_spaces(bound_handler(*this, &t_visiting_army_selector::choose_visiting_army_helper), point);
	return m_army;
}

VA(0x008abf20, 0x175)
void t_visiting_army_selector::choose_visiting_army_helper(t_adv_map_point const& trigger_point,
                                                           t_adv_map_point const& point, bool& stop)
{
	t_adventure_tile const& tile = m_map->get_adv_tile(trigger_point);
	int const*              object = tile.triggers_begin(trigger_point.on_bridge);
	int const*              end = tile.triggers_end(trigger_point.on_bridge);

	for (; object != end; object++)
	{
		t_army* army = dynamic_cast<t_army*>(&m_map->get_adv_object(*object));

		if (army == 0)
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

inline void t_town_window::set_detail_mode(bool shows_text)
{
	m_shows_text_detail = shows_text;
	if (m_text_detail != 0)
		m_text_detail->set_visible(shows_text);
	if (m_icon_detail != 0)
		m_icon_detail->set_visible(!shows_text);
}

inline void t_town_window::update_creature_windows()
{
	if (m_garrison_window != 0)
		m_garrison_window->update(false);
	if (m_army_window != 0)
		m_army_window->update(false);
}

inline t_screen_point t_town_window::get_background_origin() const
{
	return to_client(m_background->get_screen_rect().top_left());
}

inline bool t_town_window::local_player_owns_town() const
{
	return m_town->get_map()->get_local_player_number() == m_town->get_owner_number();
}

inline int t_town_window::get_recruitment_discount() const
{
	int result = m_town->get_garrison().get_recruitment_discount();

	if (m_army != 0)
	{
		int army_discount = m_army->get_creatures().get_recruitment_discount();

		if (result < army_discount)
			result = army_discount;
	}
	return result;
}

VA(0x008ac0c0, 0xf64)
t_town_window::t_town_window(t_town* town, t_army* army, t_adventure_frame* frame)
	: t_window(k_opaque, frame), t_adventure_frame_listener(frame), m_town(0)
{
	t_progress_bar_dialog*      dialog;
	t_progress_handler*         handler;
	t_bitmap_group_cache const* interface_cache;
	t_bitmap_layer const*       layer;

	close_active_sounds();
	m_temporary_army = new t_army;
	if (army == 0)
	{
		t_visiting_army_selector selector;

		army = selector.choose_visiting_army(town);
	}
	set_town_music(town->get_type());
	m_army = army;
	dialog = new t_progress_bar_dialog(frame, "");
	handler = dialog->get_handler();
	t_game_application::set_cursor_visible(false);
	switch (frame->get_width())
	{
	case 1280:
		interface_cache = &g_interface_1280;
		break;
	case 1024:
		interface_cache = &g_interface_1024;
		break;
	case 800:
		interface_cache = &g_interface_800;
		break;
	}
	handler->increment_maximum(interface_cache->get_load_cost());
	handler->increment_maximum(get_load_time(town));
	m_bitmaps = interface_cache->get(handler);

	layer = m_bitmaps->find("background");

	t_screen_point origin = layer->get_rect().top_left();

	m_background = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this, true);
	layer = m_bitmaps->find("border");
	new t_bitmap_layer_window(layer, t_screen_point(0, 0), this, true);
	create_buttons();
	m_material_display.init(m_bitmaps, &town->get_map()->get_local_player(), origin, m_background);

	t_screen_rect rect;

	rect = m_bitmaps->find("town_name")->get_rect();
	m_name_window = new t_text_window(get_font(rect.height()), rect, this, "", t_pixel_24(0, 0, 0), false, false);
	m_name_window->set_justification(k_justify_center);
	m_name_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	t_scrollbar* scrollbar;

	rect = m_bitmaps->find("scrollbar")->get_rect() - origin;
	scrollbar = new t_scrollbar(rect.top_left(), rect.height(), m_background, 0, 0, true);
	rect = m_bitmaps->find("town_list")->get_rect() - origin;
	m_town_list = new t_town_list_window(rect, m_background, false);
	m_town_list->set_select_handler(bound_handler(*this, &t_town_window::set_town));
	m_town_list->set_map(*town->get_map());

	t_player& player = town->get_map()->get_local_player();

	m_town_list->set_town_list(player.get_towns(), player.get_team());
	m_town_list->attach(scrollbar);

	t_screen_rect frame_rect = g_small_town_list_bitmaps.get()->find("frame")->get_rect();

	scrollbar->set_page_size(rect.height() / frame_rect.height());
	create_creature_detail();
	set_detail_mode(true);
	rect = m_bitmaps->get_rect();
	init(rect);
	set_visible(false);
	set_new_town(town, handler);
	m_town_list->select_town(town);
	set_visible(true);
	m_animator = new t_animator(this);
	t_game_application::set_cursor_visible(true);
	dialog->close(true);
	get_network_manager()->add_message_processor(this);
	m_town->visit_town(m_town);
	if (m_army)
		m_army->visit_town(m_town);
	update_nobility_display();
	check_for_grail();
	m_town->check_bonus_buildings(m_army, this, true);
	update_creature_windows();
	update_nobility_display();
}

VA(0x008ad470, 0x55a)
t_town_window::~t_town_window()
{
	get_network_manager()->remove_message_processor(this);
	delete m_animator;
	if (g_cheat_dialog != 0)
	{
		if (g_cheat_dialog->is_open())
			g_cheat_dialog->close(true);
		g_cheat_dialog = 0;
	}
}

VA(0x008ad9d0, 0xe84)
void t_town_window::create_buttons()
{
	t_handler_1<t_button*> handler;
	t_screen_point         origin = get_background_origin();
	t_help_block const&    shared_help = get_help_block("shared");
	t_help_block const&    help = get_help_block("town_screen");
	t_bitmap_layer const*  layer;
	t_screen_rect          rect;
	t_screen_point         position;
	t_button*              button;

	layer = m_bitmaps->find("ok_button");
	rect = layer->get_rect();
	button = new t_button(g_ok_button.get(), rect.top_left() - origin, m_background, "");
	button->set_click_handler(bound_handler(*this, &t_town_window::close_click));
	button->add_hotkey(t_key_event(k_key_enter, 0));
	set_help(button, shared_help, "ok");

	button = create_button(m_bitmaps, "menu_button", m_background, origin);
	button->set_click_handler(bound_handler(*this, &t_town_window::town_menu));
	set_help(button, help, "main_menu");

	button = create_button(m_bitmaps, "creature_stats_button", m_background, origin);
	if (button != 0)
	{
		button->set_click_handler(bound_handler(*this, &t_town_window::show_text_detail));
		set_help(button, help, "stats_button");
	}
	button = create_button(m_bitmaps, "creature_skills_button", m_background, origin);
	if (button != 0)
	{
		button->set_click_handler(bound_handler(*this, &t_town_window::show_icon_detail));
		set_help(button, help, "skills_button");
	}

	position = m_bitmaps->find("move_up_released")->get_rect().top_left() - origin;
	m_move_up_button = new t_button(k_move_up_button.get(), position, m_background, "");
	handler = bound_handler(*this, &t_town_window::move_up_click);
	m_move_up_button->set_click_handler(handler);
	m_move_up_button->add_hotkey(t_key_event(k_key_up, 0));
	set_help(m_move_up_button, shared_help, "move_adjacent_to_garrison");

	position = m_bitmaps->find("move_down_released")->get_rect().top_left() - origin;
	m_move_down_button = new t_button(k_move_garrison_down_button.get(), position, m_background, "");
	handler = bound_handler(*this, &t_town_window::move_down_click);
	m_move_down_button->set_click_handler(handler);
	m_move_down_button->add_hotkey(t_key_event(k_key_down, 0));
	set_help(m_move_down_button, shared_help, "move_garrison_to_adjacent");

	layer = m_bitmaps->find("lord_portrait");
	rect = layer->get_rect();
	m_lord_button = new t_button(rect.top_left(), this);
	m_lord_button->set_click_handler(
		discard_argument<t_button*>(bound_handler(*this, &t_town_window::choose_lord).get()));
	m_lord_button->add_hotkey(t_key_event(k_hotkeys_lordship.c_str()[0], 0));
	m_lord_portrait = new t_bitmap_layer_window(0, t_screen_point(0, 0), m_lord_button, true);
	m_lord_button->set_released_image(m_lord_portrait);
	set_help(m_lord_button, help, "governer");

	layer = m_bitmaps->find("lord_border");
	m_lord_border = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this, true);
	create_dwelling_icons();
}

VA(0x008ae890, 0x4be)
void t_town_window::create_building_image(t_town_building building, int index)
{
	t_building_traits const& traits = get_traits(m_town->get_type(), building);

	if (traits.layer_name == 0)
		return;

	std::string shadow_name(traits.layer_name);

	shadow_name += " shadow";

	t_bitmap_layer const* layer = m_layout->find(traits.layer_name);
	t_bitmap_layer const* highlight = m_highlight_bitmaps->find(traits.layer_name);
	t_bitmap_layer const* shadow = m_layout->find(shadow_name);

	if (layer == 0)
	{
		fatal_error(format_string("Could not find layer %s", traits.layer_name));
		return;
	}

	t_screen_rect rect = layer->get_rect();

	if (highlight != 0)
		rect = get_extent(rect, highlight->get_rect());

	// Evidence: the function computes this point and does nothing with it.
	t_screen_point           origin = to_client(m_backdrop_window->get_screen_rect().top_left());
	t_button*                button = new t_button(rect.top_left(), m_backdrop_window);
	t_blended_bitmap_window* image;

	button->set_visible(false);
	m_building_buttons[building] = button;
	image = new t_blended_bitmap_window(layer, -rect.top_left(), button, true, 15);
	m_building_images[building] = image;
	button->set_released_image(image);
	button->set_help_balloon_text(traits.name);
	if (shadow != 0)
	{
		m_shadows[building] = new t_blended_bitmap_window(shadow, t_screen_point(0, 0), m_backdrop_window, true, 15);
		m_shadows[building]->set_visible(false);
		m_shadows[building]->move_to_back();
	}
	if (highlight != 0)
	{
		m_highlights[building] = new t_bitmap_layer_window(highlight, -rect.top_left(), button, true);
		button->set_highlighted_image(m_highlights[building]);
	}
}

VA(0x008aed50, 0x89e)
void t_town_window::create_building_windows()
{
	t_town_type type = m_town->get_type();
	int         height = m_layout->get_rect().bottom;
	int         i;

	for (i = 0; i < k_town_building_count; i++)
	{
		if (m_building_buttons[i] != 0)
		{
			m_building_buttons[i]->close(true);
			if (m_shadows[i] != 0)
				m_shadows[i]->close(true);
			m_animations[i] = 0;
			m_building_buttons[i] = 0;
			m_shadows[i] = 0;
		}
	}

	t_town_drawing_order const& order = get_drawing_order(type);

	for (i = 0; i < order.count; i++)
		create_building_image(order.buildings[i], height);

	t_handler_1<t_button*> handler;

	for (i = 0; i < k_town_building_count; i++)
	{
		if (m_building_buttons[i] != 0)
		{
			t_town_building building = static_cast<t_town_building>(i);

			m_building_buttons[i]->set_click_handler(
				add_2nd_argument(bound_handler(*this, &t_town_window::describe_building), building));
			m_building_buttons[i]->set_right_click_handler(
				add_2nd_argument(bound_handler(*this, &t_town_window::describe_building), building));
		}
	}
	for (i = k_building_village_hall; i <= k_building_city_hall; i++)
	{
		if (m_building_buttons[i] != 0)
			m_building_buttons[i]->set_click_handler(bound_handler(*this, &t_town_window::buy_building));
	}
	m_building_buttons[k_building_tavern]->set_click_handler(bound_handler(*this, &t_town_window::hire_hero));
	if (m_building_buttons[k_building_shipyard] != 0)
	{
		handler = bound_handler(*this, &t_town_window::build_ship);
		m_building_buttons[k_building_shipyard]->set_click_handler(handler);
	}
	for (i = k_building_mage_guild_1; i <= k_building_mage_guild_5; i++)
	{
		if (m_building_buttons[i] != 0)
			m_building_buttons[i]->set_click_handler(bound_handler(*this, &t_town_window::mage_guild));
	}
	for (i = k_building_library_1; i <= k_building_library_2; i++)
	{
		if (m_building_buttons[i] != 0)
			m_building_buttons[i]->set_click_handler(bound_handler(*this, &t_town_window::mage_guild));
	}
	for (i = k_building_dwelling_1; i <= k_building_dwelling_8; i++)
	{
		if (m_building_buttons[i] != 0)
		{
			t_creature_type creature = get_traits(type, static_cast<t_town_building>(i)).creature;

			m_building_buttons[i]->set_click_handler(
				add_2nd_argument(bound_handler(*this, &t_town_window::buy_creatures), creature));
		}
	}
	if (m_building_buttons[k_building_blacksmith] != 0)
		m_building_buttons[k_building_blacksmith]->set_click_handler(bound_handler(*this, &t_town_window::blacksmith));
	if (m_building_buttons[k_building_creature_portal] != 0)
	{
		m_building_buttons[k_building_creature_portal]->set_click_handler(
			bound_handler(*this, &t_town_window::creature_portal_click));
	}
	for (i = k_building_fort; i <= k_building_castle; i++)
	{
		if (m_building_buttons[i] != 0)
			m_building_buttons[i]->set_click_handler(bound_handler(*this, &t_town_window::castle));
	}
	if (m_building_buttons[k_building_prison] != 0)
		m_building_buttons[k_building_prison]->set_click_handler(bound_handler(*this, &t_town_window::prison));
	if (m_building_buttons[k_building_skeleton_transformer] != 0)
	{
		m_building_buttons[k_building_skeleton_transformer]->set_click_handler(
			bound_handler(*this, &t_town_window::skeleton_transformer));
	}
	if (m_building_buttons[k_building_seminary] != 0)
		m_building_buttons[k_building_seminary]->set_click_handler(bound_handler(*this, &t_town_window::seminary));
	if (m_building_buttons[k_building_university] != 0)
		m_building_buttons[k_building_university]->set_click_handler(bound_handler(*this, &t_town_window::university));
	if (m_building_buttons[k_building_treasury] != 0)
	{
		m_building_buttons[k_building_treasury]->set_click_handler(
			bound_handler(*this, &t_town_window::describe_treasury));
	}
	if (m_building_buttons[k_building_mana_vortex] != 0)
		m_building_buttons[k_building_mana_vortex]->set_click_handler(bound_handler(*this, &t_town_window::mana_vortex));
	if (m_building_buttons[k_building_caravan] != 0)
	{
		m_building_buttons[k_building_caravan]->set_click_handler(
			discard_argument<t_button*>(bound_handler(*this, &t_town_window::display_caravan_window).get()));
	}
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
		if (m_visible_buildings.test(i))
			m_visible_buildings &= ~get_replaced_buildings(static_cast<t_town_building>(i));
	}
	for (i = 0; i < k_town_building_count; i++)
	{
		t_button* button = m_building_buttons[i];

		if (button == 0)
			continue;
		if (m_visible_buildings.test(i))
			fade_in(static_cast<t_town_building>(i), true);
		else
		{
			t_blended_bitmap_window* shadow = m_shadows[i];

			button->set_visible(false);
			if (shadow != 0)
				shadow->set_visible(false);
		}
	}
}

VA(0x008af750, 0x80f)
void t_town_window::create_creature_detail()
{
	t_screen_point        origin = get_background_origin();
	t_screen_point        text_origin;
	t_screen_point        icon_origin;
	t_bitmap_layer const* layer;

	layer = m_bitmaps->find("statistics_scroll");
	if (layer == 0)
		m_text_detail = 0;
	else
	{
		m_text_detail = new t_bitmap_layer_window(layer, -origin, m_background, true);
		text_origin = layer->get_rect().top_left();

		t_help_block const&    help = get_help_block("shared");
		t_bitmap_layer_window* icon;

		layer = m_bitmaps->find("health_icon");
		icon = new t_bitmap_layer_window(layer, -text_origin, m_text_detail, true);
		set_help(icon, help, "hit_points");
		layer = m_bitmaps->find("damage_icon");
		icon = new t_bitmap_layer_window(layer, -text_origin, m_text_detail, true);
		set_help(icon, help, "damage");
		layer = m_bitmaps->find("move_icon");
		icon = new t_bitmap_layer_window(layer, -text_origin, m_text_detail, true);
		set_help(icon, help, "movement");
		layer = m_bitmaps->find("mana_icon");
		icon = new t_bitmap_layer_window(layer, -text_origin, m_text_detail, true);
		set_help(icon, help, "spell_points");
	}
	layer = m_bitmaps->find("skill_icon_background");
	if (layer == 0)
		m_icon_detail = 0;
	else
	{
		m_icon_detail = new t_bitmap_layer_window(layer, -origin, m_background, true);
		icon_origin = layer->get_rect().top_left();
	}
	m_creature_detail.create(m_bitmaps, m_text_detail, text_origin, m_icon_detail, icon_origin);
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
	m_army = 0;
	if (m_garrison_window != 0)
	{
		m_garrison_window->close(true);
		m_garrison_window = 0;
	}
	if (m_army_window != 0)
	{
		m_army_window->close(true);
		m_army_window = 0;
	}
	if (m_divide_button != 0)
	{
		m_divide_button->close(true);
		m_divide_button = 0;
	}
	if (m_border != 0)
	{
		m_border->close(true);
		m_border = 0;
	}
}

VA(0x008b0210, 0xc3e)
void t_town_window::create_garrison_window()
{
	t_screen_rect                     rect;
	t_handler                         handler;
	t_adventure_map*                  map = m_town->get_map();
	t_screen_point                    origin = get_background_origin();
	t_bitmap_layer const*             display_layer = m_bitmaps->find("army_display");
	int                               player_number = map->get_local_player_number();
	bool                              is_foreign = m_town->get_owner_number() != player_number || !m_frame->can_act();
	t_creature_array_window::t_layout layout;

	setup_temp_army();
	if (m_army == 0)
	{
		layout = t_creature_array_window::k_layout_single;

		t_bitmap_layer const* layer = m_bitmaps->find("single_border");

		m_border = new t_bitmap_layer_window(layer, -origin, m_background, true);
		rect = m_bitmaps->find("single_split_button")->get_rect() - origin;
		m_divide_button = new t_toggle_button(g_divide_single_button.get(), rect.top_left(), m_background, false, "");
	}
	else
	{
		layout = t_creature_array_window::k_layout_upper;
		if (m_army->get_owner_number() != player_number)
			is_foreign = true;
		rect = m_bitmaps->find("split_button")->get_rect() - origin;
		m_divide_button = new t_toggle_button(g_divide_button.get(), rect.top_left(), m_background, false, "");
	}

	t_help_block const& help = get_help_block("town_screen");

	set_help(m_divide_button, help, "split");
	m_divide_button->set_click_handler(bound_handler(*this, &t_town_window::divide_clicked));
	m_divide_button->add_hotkey(t_key_event(k_hotkeys_split_creatures.c_str()[0], 0));
	rect = display_layer->get_rect() - origin;
	handler = bound_handler(*this, &t_town_window::set_dwelling_icons);
	m_garrison_window = new t_creature_array_window(rect.top_left(), &m_town->get_garrison(), layout, 0, m_background,
	                                                m_frame, true, true);
	m_garrison_window->set_select_handler(bound_handler(m_creature_detail, &t_creature_detail_display::select_creature));
	m_garrison_window->select_first();
	m_garrison_window->set_change_handler(handler);
	m_garrison_window->set_double_click_handler(bound_handler(*this, &t_town_window::creature_double_click));
	if (is_foreign)
		setup_foreign_creature_array_window_controls(*map, m_garrison_window);
	else
		clear_foreign_creature_array_window_controls(m_garrison_window);

	t_screen_rect  garrison_rect = m_background->to_client(m_garrison_window->get_screen_rect());
	t_screen_point position;

	position.x = garrison_rect.left;
	position.y = garrison_rect.top + m_garrison_window->get_frame_height();
	m_move_up_button->set_visible(m_army != 0);
	m_move_down_button->set_visible(m_army != 0);
	if (m_army == 0)
	{
		int offset = (rect.bottom - position.y) / 2;

		rect.top += offset;
		rect.bottom += offset;
		m_garrison_window->move(rect, true);
		return;
	}
	m_army_window = new t_creature_array_window(position, &m_army->get_creatures(), t_creature_array_window::k_layout_lower,
	                                            0, m_background, m_frame, true, true);
	m_army_window->move_before(m_garrison_window);
	m_army_window->set_select_handler(bound_handler(m_creature_detail, &t_creature_detail_display::select_creature));
	m_army_window->set_change_handler(handler);
	m_army_window->set_double_click_handler(bound_handler(*this, &t_town_window::creature_double_click));
	if (is_foreign)
	{
		setup_foreign_creature_array_window_controls(*map, m_army_window);
		m_move_up_button->enable(m_army->get_owner_number() == player_number && m_frame->can_act());
		m_move_down_button->enable(m_town->get_owner_number() == player_number && m_frame->can_act());
	}
	else
	{
		clear_foreign_creature_array_window_controls(m_army_window);
		m_move_up_button->enable(true);
		m_move_down_button->enable(true);
	}
	m_garrison_window->link_selection(m_army_window);
	if (m_garrison_window->get_selected_slot() < 0)
	{
		m_army_window->select_first();
		m_army_is_selected = true;
	}
	else
		m_army_is_selected = false;
}

VA(0x008b0e50, 0x35)
void t_town_window::close_click(t_button* button)
{
	cancel_drag();
	create_army();
	m_town->update_state();
	m_frame->update_materials();
	close(true);
}

VA(0x008b0e90, 0xe5)
void t_town_window::creature_double_click(t_creature_array_window* window, int slot)
{
	t_army* army = m_army;

	if (army == 0 && m_garrison_window->get_army() == 0)
		return;

	t_army_dialog_town* dialog = new t_army_dialog_town(m_town, m_army, m_frame, window->get_army(), m_town, slot);

	dialog->run_modal(false);
	update_creature_windows();
}

VA(0x008b0f80, 0x62)
void t_town_window::move_down_click(t_button* button)
{
	t_army* army = m_army;
	bool    is_foreign = army->get_owner_number() != m_frame->get_map()->get_local_player_number();

	if (m_army_window != 0)
		m_army_window->merge(m_garrison_window, true, !is_foreign, !is_foreign);
}

VA(0x008b0ff0, 0x55)
void t_town_window::move_up_click(t_button* button)
{
	bool is_foreign = m_town->get_owner_number() != m_frame->get_map()->get_local_player_number();

	if (m_army_window != 0)
		m_garrison_window->merge(m_army_window, true, !is_foreign, !is_foreign);
}

DATA(0x00ad0818)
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
	t_material_array const&                 funds = m_town->get_map()->get_local_player().get_funds();
	t_creature_type                         creature = m_town->get_portal_creature();
	int                                     discount = get_recruitment_discount();

	if (!m_frame->can_act())
	{
		ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
		return;
	}
	if (!local_player_owns_town())
	{
		ok_dialog(k_buy_creatures_not_owner, true, "", false);
		return;
	}
	if (!check_garrison_space(m_town, creature))
		return;
	dialog = new t_dialog_creature_portal(this, m_frame, m_town, funds, discount);
	if (dialog->run_modal(false) == 0)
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
	m_garrison_window->update(false);
	m_material_display.update();
	set_dwelling_icons();
	m_garrison_window->select_creature(m_town->get_garrison().find(creature));
}

VA(0x008b1790, 0x265)
void t_town_window::build_all()
{
	int i;

	if (!m_frame->can_act())
	{
		ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
		return;
	}
	if (!local_player_owns_town())
	{
		ok_dialog(k_buy_building_not_owner, true, "", false);
		return;
	}
	m_town->create_building(k_building_grail);
	fade_in(k_building_grail, true);
	while (true)
	{
		for (i = 0; i < k_town_building_count; i++)
		{
			if (m_town->can_build(static_cast<t_town_building>(i)))
				break;
		}
		if (i == k_town_building_count)
			break;
		m_town->create_building(static_cast<t_town_building>(i));
		fade_in(static_cast<t_town_building>(i), true);
	}
	m_town_list->update();
	set_dwelling_icons();
	if (m_army != 0)
		m_army->get_creatures().learn_spells(m_town);
	m_town->check_bonus_buildings(m_army, this, true);
	update_creature_windows();
	update_nobility_display();
}

VA(0x008b1a00, 0x8)
void t_town_window::menu_buy_building()
{
	buy_building(0);
}

VA(0x008b1a10, 0x126)
void t_town_window::divide_clicked(t_button* button)
{
	if (button->is_pressed())
	{
		m_garrison_window->set_divide_mode(bound_handler(*this, &t_town_window::cancel_divide_mode));
		if (m_army_window != 0)
			m_army_window->set_divide_mode(bound_handler(*this, &t_town_window::cancel_divide_mode));
	}
	else
		cancel_divide_mode();
}

VA(0x008b1b40, 0x2c)
void t_town_window::cancel_divide_mode()
{
	m_divide_button->set_pressed(false);
	m_garrison_window->cancel_divide_mode();
	if (m_army_window != 0)
		m_army_window->cancel_divide_mode();
}

DATA(0x00ad0800)
static t_external_string const k_menu_purchase_building("town_purchase_building.misc");
DATA(0x00ad07e8)
static t_external_string const k_menu_hire_creature("town_hire_creature.misc");
DATA(0x00ad07d0)
static t_external_string const k_menu_hire_hero("town_hire_hero.misc");
DATA(0x00ad07b8)
static t_external_string const k_menu_mage_guild("town_mage_guild.misc");
DATA(0x00ad07a0)
static t_external_string const k_menu_use_blacksmith("town_use_blacksmith.misc");
DATA(0x00ad0788)
static t_external_string const k_menu_prison("town_prison.misc");
DATA(0x00ad0770)
static t_external_string const k_menu_skeleton_transformer("town_skeleton_transformer.misc");
DATA(0x00ad0758)
static t_external_string const k_menu_seminary("town_seminary.misc");
DATA(0x00ad0740)
static t_external_string const k_menu_university("town_university.misc");
DATA(0x00ad0728)
static t_external_string const k_menu_build_ship("town_build_ship.misc");
DATA(0x00ad0710)
static t_external_string const k_menu_choose_lord("town_choose_lord.misc");
DATA(0x00ad06f8)
static t_external_string const k_menu_create_caravan("town_create_caravan.misc");
DATA(0x00ad06e0)
static t_external_string const k_menu_view_caravans("town_view_caravans.misc");
DATA(0x00ad06c8)
static t_external_string const k_menu_handle_arriving_caravans("town_handle_arriving_caravans.misc");
DATA(0x00ad06b0)
static t_external_string const k_menu_build_all_buildings("town_build_all_buildings_cheat");

VA(0x008b2b60, 0x10d6)
void t_town_window::town_menu(t_button* button)
{
	t_scroll_menu* menu = new t_scroll_menu(this);
	t_handler      handler;
	std::string    text;

	handler = bound_handler(*this, &t_town_window::menu_buy_building);
	menu->add_item(k_menu_purchase_building, handler, "");
	handler = add_argument<t_button*>(bound_handler(*this, &t_town_window::castle), 0);
	menu->add_item(k_menu_hire_creature, handler, "");
	if (m_town->has(k_building_tavern))
	{
		handler = add_argument<t_button*>(bound_handler(*this, &t_town_window::hire_hero), 0);
		menu->add_item(k_menu_hire_hero, handler, "");
	}
	if (m_town->has(k_building_mage_guild_1))
	{
		handler = add_argument<t_button*>(bound_handler(*this, &t_town_window::mage_guild), 0);
		menu->add_item(k_menu_mage_guild, handler, "");
	}
	if (m_town->has(k_building_blacksmith))
	{
		text = replace_keywords(k_menu_use_blacksmith, "%blacksmith",
		                        get_traits(m_town->get_type(), k_building_blacksmith).name);
		handler = add_argument<t_button*>(bound_handler(*this, &t_town_window::blacksmith), 0);
		menu->add_item(text, handler, "");
	}
	if (m_town->has(k_building_prison))
	{
		handler = add_argument<t_button*>(bound_handler(*this, &t_town_window::prison), 0);
		menu->add_item(k_menu_prison, handler, "");
	}
	if (m_town->has(k_building_skeleton_transformer))
	{
		handler = add_argument<t_button*>(bound_handler(*this, &t_town_window::skeleton_transformer), 0);
		menu->add_item(k_menu_skeleton_transformer, handler, "");
	}
	if (m_town->has(k_building_seminary))
	{
		handler = add_argument<t_button*>(bound_handler(*this, &t_town_window::seminary), 0);
		menu->add_item(k_menu_seminary, handler, "");
	}
	if (m_town->has(k_building_university))
	{
		handler = add_argument<t_button*>(bound_handler(*this, &t_town_window::university), 0);
		menu->add_item(k_menu_university, handler, "");
	}
	if (m_town->has(k_building_shipyard))
	{
		handler = add_argument<t_button*>(bound_handler(*this, &t_town_window::build_ship), 0);
		menu->add_item(k_menu_build_ship, handler, "");
	}
	if (m_town->has(k_building_caravan))
	{
		handler = bound_handler(*this, &t_town_window::caravan_create);
		menu->add_item(k_menu_create_caravan, handler, "");
		handler = bound_handler(*this, &t_town_window::caravan_view);
		menu->add_item(k_menu_view_caravans, handler, "");
		handler = bound_handler(*this, &t_town_window::caravan_handle_arrivals);
		menu->add_item(k_menu_handle_arriving_caravans, handler, "");
	}
	handler = bound_handler(*this, &t_town_window::choose_lord);
	menu->add_item(k_menu_choose_lord, handler, "");

	t_adventure_map* map = m_town->get_map();

	if (map->get_local_player_number() == map->get_current_player_number())
	{
		handler = bound_handler(*this, &t_town_window::marketplace);
		menu->add_item(k_text_marketplace, handler, "");
	}
	if (show_cheat_menus())
	{
		handler = bound_handler(*this, &t_town_window::build_all);
		menu->add_item(k_menu_build_all_buildings, handler, "");
	}

	t_screen_rect rect = button->get_screen_rect();

	menu->open(to_client(rect.top_left()));
}

VA(0x008b3c40, 0x1b)
void t_town_window::marketplace()
{
	m_frame->marketplace();
	m_material_display.update();
}

// The images for the size of the main window, which are made when a town is first shown with it.
inline t_layout_array& get_layout_array()
{
	DATA(0x00ad0858)
	static std::vector<t_layout_array> layout_arrays;
	double                             scale = get_main_window_rect().width() * k_scale_per_pixel;
	int                                i;

	for (i = 0; i < layout_arrays.size(); i++)
	{
		if (layout_arrays[i].get_scale() == scale)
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

inline t_cached_ptr<t_bitmap_group> get_highlight(t_town_type type)
{
	return get_layout_array().get_highlight(type);
}

VA(0x008b4350, 0x185)
static t_town_animation_array& get_animation_array()
{
	DATA(0x00ad0830)
	static std::list<t_town_animation_array>    animation_arrays;
	double                                      scale = get_main_window_rect().width() * k_scale_per_pixel;
	std::list<t_town_animation_array>::iterator array;

	for (array = animation_arrays.begin(); array != animation_arrays.end(); ++array)
	{
		if (array->get_scale() == scale)
			break;
	}
	if (array == animation_arrays.end())
	{
		animation_arrays.push_front(t_town_animation_array(scale));
		return animation_arrays.front();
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

// Shows the animation in the button of a building, instead of old_window if the animation does not lie within it. Returns
// the window of the building.
VA(0x008b4640, 0x433)
static t_window* create_animation_window(t_abstract_cache<t_animation>* cache, t_button* button,
                                         t_bitmap_layer_window* old_window, t_screen_point origin)
{
	t_cached_ptr<t_animation> animation = cache->get();
	t_bitmap_layer const&     first_layer = (*animation)[0];
	t_bitmap_layer const*     frame = animation->get_frame(0);
	t_screen_rect             animation_rect = animation->get_rect();
	t_screen_rect             rect;
	t_window*                 window = old_window;

	rect = animation_rect - first_layer.get_rect().top_left();
	rect = old_window->to_screen(rect);
	rect = button->to_client(rect);
	if (frame->get_height() > 0)
	{
		t_bitmap_layer const* background = &(*animation)[1];

		window = new t_window(rect, t_window::k_invisible, button);
		origin = -animation_rect.top_left();
		old_window->set_visible(false);
		new t_bitmap_layer_window(background, origin, window, true);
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
			origin = -animation_rect.top_left();
			origin = origin - extent.top_left() + rect.top_left();
			old_window->set_visible(false);
			new t_bitmap_layer_window(old_window->get_bitmap(), origin, window, true);
		}
	}
	new t_animated_window(animation, origin, 100, window);
	return window;
}

VA(0x008b3c60, 0x36a)
bool t_town_window::add_animation(t_town_building building)
{
	if (m_animations[building] != 0)
		return false;

	t_scaled_animation_cache  cache;
	t_town_type               type = m_town->get_type();
	t_layout_cache            layout = get_layout_cache(type);
	t_screen_point            origin = layout.get_unscaled_origin(get_traits(type, building).layer_name);
	t_cached_ptr<t_animation> animation;

	cache = get_animation(type, building);
	if (!cache.is_valid())
		return false;
	cache.set_origin(origin);
	animation = cache.get();
	if (animation == 0)
		return false;

	t_button*      button = m_building_buttons[building];
	t_screen_point position = m_backdrop_window->to_client(m_building_images[building]->get_screen_rect().top_left());
	t_window*      window;

	window = create_animation_window(&cache, button, m_building_images[building], -position);
	m_animations[building] = window;
	if (window != m_building_images[building])
		button->set_released_image(window);
	window = create_animation_window(&get_highlight_animation(type, building), button, m_highlights[building], -position);
	m_highlight_animations[building] = window;
	if (window != m_highlights[building])
		button->set_highlighted_image(window);
	return true;
}

VA(0x008b4a80, 0x207)
void t_town_window::buy_building(t_button* button)
{
	t_counted_ptr<t_buy_building_window> window = new t_buy_building_window(m_town, this, m_frame);
	int                                  result = window->run_modal(false);

	if (result == k_building_none)
		return;

	t_town_building building = static_cast<t_town_building>(result);

	get_adventure_sound(k_adventure_sound_town_build)->play(get_sound_volume(), false, false);
	m_town->buy_building(building);
	if (m_army != 0)
		m_army->get_creatures().learn_spells(m_town);
	fade_in(building, false);
	m_material_display.update();
	m_town_list->update();
	set_dwelling_icons();
	m_town->check_bonus_buildings(m_army, this, true);
	m_garrison_window->update(false);
	if (m_army_window != 0)
		m_army_window->update(false);
	update_nobility_display();
}

VA(0x008b4c90, 0x29f)
void t_town_window::fade_in(t_town_building building, bool at_once)
{
	t_town_building i;

	m_visible_buildings.set(building);
	if (at_once)
		m_building_images[building]->set_alpha(15);
	else
		m_building_images[building]->set_alpha(0);
	m_building_buttons[building]->set_visible(true);
	if (m_shadows[building] != 0)
	{
		if (at_once)
			m_shadows[building]->set_alpha(15);
		else
			m_shadows[building]->set_alpha(0);
		m_shadows[building]->set_visible(true);
	}
	m_appearing_buildings.insert(building);
	for (i = k_building_village_hall; i < k_town_building_count; i = static_cast<t_town_building>(i + 1))
	{
		if (!get_replaced_buildings(building).test(i))
			continue;
		if (!m_visible_buildings.test(i))
			continue;

		t_blended_bitmap_window* shadow = m_shadows[i];

		if (at_once)
		{
			m_building_buttons[i]->set_visible(false);
			if (shadow != 0)
				shadow->set_visible(false);
		}
		else
			m_vanishing_buildings.insert(i);
		m_visible_buildings.reset(i);
		if (m_appearing_buildings.count(i) != 0)
		{
			m_appearing_buildings.erase(i);
			m_building_buttons[i]->set_visible(false);
			if (shadow != 0)
				shadow->set_visible(false);
		}
	}
}

VA(0x008b4f30, 0x194)
void t_town_window::do_fade()
{
	bool                                animation_added = false; // one in each step, because it takes time
	std::set<t_town_building>::iterator iterator;

	for (iterator = m_appearing_buildings.begin(); iterator != m_appearing_buildings.end();)
	{
		t_town_building          building = *iterator++;
		t_blended_bitmap_window* image = m_building_images[building];

		if (image->get_alpha() < 15)
		{
			image->set_alpha(image->get_alpha() + 1);
			if (m_shadows[building] != 0)
				m_shadows[building]->set_alpha(m_shadows[building]->get_alpha() + 1);
		}
		if (image->get_alpha() == 15 && !animation_added)
		{
			animation_added = add_animation(building);
			m_appearing_buildings.erase(building);
		}
	}
	iterator = m_vanishing_buildings.begin();
	while (iterator != m_vanishing_buildings.end())
	{
		t_town_building          building = *iterator++;
		t_blended_bitmap_window* image = m_building_images[building];
		t_blended_bitmap_window* shadow;

		image->set_alpha(image->get_alpha() - 1);
		shadow = m_shadows[building];
		if (shadow != 0)
			shadow->set_alpha(shadow->get_alpha() - 1);
		// Retail bug: the building is gone after the first step, because the test is the wrong way round.
		if (image->get_alpha() > 0)
		{
			m_vanishing_buildings.erase(building);
			m_building_buttons[building]->set_visible(false);
			if (shadow != 0)
				shadow->set_visible(false);
		}
	}
}

VA(0x008b50d0, 0x39d)
void t_town_window::buy_creatures(t_button* button, t_creature_type type)
{
	t_counted_ptr<t_recruit_dialog> dialog;
	t_material_array const&         funds = m_town->get_map()->get_local_player().get_funds();
	int                             available = m_town->get_population(type);

	if (!m_frame->can_act())
	{
		ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
		return;
	}
	if (!local_player_owns_town())
	{
		ok_dialog(k_buy_creatures_not_owner, true, "", false);
		return;
	}
	if (check_garrison_space(m_town, type))
	{
		int discount = get_recruitment_discount();
		int cost = ((100 - discount) * get_traits(type).cost[k_gold] + 50) / 100;

		dialog = new t_recruit_dialog(this, m_frame, type, available, funds, cost);
		if (dialog->run_modal(false) == 0)
			return;
		m_town->hire_creatures(type, dialog->get_amount(), cost);
		m_garrison_window->update(false);
		m_town->check_bonus_buildings(m_army, this, true);
		m_garrison_window->update(false);
		m_material_display.update();
		set_dwelling_icons();
		m_garrison_window->select_creature(m_town->get_garrison().find(type));
	}
}
