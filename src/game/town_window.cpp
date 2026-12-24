#include "precompiled.h"
#include "town_window.h"
#include "abbreviate_number.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "army.h"
#include "basic_dialog.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "blacksmith_window.h"
#include "building_traits.h"
#include "button.h"
#include "castle_window.h"
#include "chat_window.h"
#include "cheat_commands.h"
#include "creature_rings.h"
#include "creature_traits.h"
#include "default_heroes.h"
#include "dialog_caravan_arrivals.h"
#include "dialog_caravan_creation.h"
#include "dialog_caravan_initial.h"
#include "dialog_caravan_view.h"
#include "dialog_cheat.h"
#include "dialog_choose_lord.h"
#include "dialog_mana_vortex.h"
#include "external_string.h"
#include "font.h"
#include "format_string.h"
#include "game_application.h"
#include "handler.h"
#include "hero.h"
#include "hero_class_properties.h"
#include "hero_keyword_replacer.h"
#include "hire_hero_dialog.h"
#include "key_code.h"
#include "keyword_replacer.h"
#include "mage_guild_window.h"
#include "material_array.h"
#include "network_message.h"
#include "player.h"
#include "progress_bar_dialog.h"
#include "progress_handler.h"
#include "seminary_window.h"
#include "simple_dialog.h"
#include "skeleton_transformer_window.h"
#include "skill_properties.h"
#include "sound.h"
#include "sound_configurations.h"
#include "standard_fonts.h"
#include "town.h"
#include "town_list_window.h"
#include "town_prison_window.h"
#include "windows_game.h"
#include "va.h"

// SEAM: what stands before hire_hero is of the first half of the file.
DATA(0x00ad0960)
static t_external_string const k_hotkey_purchase_building("purchase_building.hot_keys");
DATA(0x00ad0948)
static t_external_string const k_hotkey_hire_hero("hire_hero.hot_keys");
DATA(0x00ad0930)
static t_external_string const k_hotkey_recruit_creature("recruit_creature.hot_keys");
DATA(0x00ad0918)
static t_external_string const k_hotkey_mage_guild("mage_guild.hot_keys");
DATA(0x00ad08d0)
static t_external_string const k_hotkey_view_caravan("view_caravan_town.hot_keys");
DATA(0x00ad08b8)
static t_external_string const k_hotkey_marketplace("marketplace.hot_keys");

DATA(0x00ad08b0)
static t_counted_ptr<t_dialog_cheat> g_cheat;

namespace
{
	// The pictures behind the towns at one size of the screen.
	class t_backdrop_caches
	{
	public:
		t_backdrop_caches(double scale);

		t_bitmap_group_cache& get_cache(t_town_type type, t_terrain_type terrain)
		{
			return m_caches[type][terrain];
		}
		double get_scale() const
		{
			return m_scale;
		}

	private:
		double               m_scale;
		t_bitmap_group_cache m_caches[k_town_type_count][k_terrain_count];
	};

	class t_layout_cache_data;

	class t_layout_cache : public t_bitmap_group_cache
	{
	public:
		t_layout_cache();

	private:
		t_layout_cache_data* m_data;
	};

	class t_layout_array
	{
	public:
		t_layout_array(double scale);

		t_layout_cache               get_cache(t_town_type type) const;
		t_cached_ptr<t_bitmap_group> get_highlight(t_town_type type) const;
		double                       get_scale() const
		{
			return m_scale;
		}

	private:
		t_layout_cache       m_caches[k_town_type_count];
		t_bitmap_group_cache m_highlights[k_town_type_count];
		double               m_scale;
	};

	// Looks for an army of the player next to a town.
	class t_visiting_army_selector
	{
	public:
		t_army* choose_visiting_army(t_town* town);

	private:
		t_adventure_map* m_map;
		t_town*          m_town;
		t_army*          m_army;
	};

	void set_town_music(t_town_type type);
}

t_layout_cache get_layout_cache(t_town_type type);

inline double get_scale_factor()
{
	return get_main_window_rect().width() / 1280.0;
}

inline t_layout_array const& get_layout_array()
{
	static std::vector<t_layout_array> arrays;
	double                             scale = get_scale_factor();
	int                                i;

	for (i = 0; i < arrays.size(); i++)
	{
		if (scale == arrays[i].get_scale())
			break;
	}
	if (i == arrays.size())
		arrays.push_back(t_layout_array(scale));
	return arrays[i];
}

inline t_screen_point t_town_window::get_interface_origin() const
{
	return to_client(m_background->get_screen_rect().top_left());
}

inline int t_town_window::get_recruitment_discount() const
{
	int discount = m_town->get_garrison().get_recruitment_discount();

	if (m_army != 0)
	{
		int army_discount = m_army->get_creatures().get_recruitment_discount();

		if (discount < army_discount)
			discount = army_discount;
	}
	return discount;
}

inline bool t_town_window::local_player_owns_town() const
{
	return m_town->get_map()->get_local_player_number() == m_town->get_owner_number();
}

inline void t_town_window::update_creature_windows()
{
	if (m_garrison_window != 0)
		m_garrison_window->update(false);
	if (m_army_window != 0)
		m_army_window->update(false);
}

inline void t_town_window::marketplace()
{
	m_frame->marketplace();
	m_material_display.update();
}

inline void t_town_window::close_click(t_button* button)
{
	cancel_drag();
	create_army();
	m_town->update_state();
	m_frame->update_materials();
	close(true);
}

DATA(0x00ad0698)
static t_external_string const k_tavern_empty("town_tavern_empty.misc");
DATA(0x00ad0680)
static t_external_string const k_tavern_tomorrow("town_tavern_tomorrow.misc");
DATA(0x00ad0668)
static t_external_string const k_buy_heroes_not_owner("town.buy_heroes_not_owner");
// SEAM END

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
			text = k_tavern_tomorrow;
		else
			text = k_tavern_empty;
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
	dialog->set_cursor(get_cursor(false), true);
	if (dialog->run_modal(false) == 0)
		return;

	t_default_hero hero = dialog->get_hero();
	t_hero*        new_hero = map->create_hero(hero, get_alignment(hero.hero_class));

	player->spend(k_gold, costs[hero.hero_class]);
	new_hero->learn_spells(m_town);
	m_town->get_garrison().add(new_hero, -1);
	m_garrison_window->select_creature(m_town->get_garrison().find(new_hero));
	m_garrison_window->update(false);
	m_material_display.update();
	set_dwelling_icons();
	m_town->set_tavern_delay(7);
	m_town->check_bonus_buildings(m_army.get(), this, true);
	m_garrison_window->update(false);
	update_nobility_display();
}

VA(0x008b5eb0, 0x158)
void t_town_window::setup_temp_army()
{
	if (m_army == 0 && m_town->get_map()->get_local_player().can_create_army())
	{
		t_adv_map_point point;

		m_temporary_army->get_creatures().clear();
		m_temporary_army->set_owner(m_town->get_map()->get_local_player_number());
		if (m_town->find_adjacent_space(point, *m_temporary_army)
		    || m_town->find_nearby_space(point, *m_temporary_army))
			m_army = m_temporary_army;
	}
}

VA(0x008b6010, 0x96)
void t_town_window::create_army()
{
	t_army* army = m_frame->create_army(m_town, m_army.get(), m_temporary_army.get());

	if (army != 0)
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

static t_bitmap_group_cache& get_backdrop(t_town_type type, t_terrain_type terrain, double scale);

// What the images cost that a change to the town has to read.
VA(0x008b6140, 0xed)
int t_town_window::get_load_time(t_town* town)
{
	t_town_type    type = town->get_type();
	t_terrain_type terrain = town->get_terrain();
	t_town_type    old_type = k_town_type_count;
	t_terrain_type old_terrain = k_terrain_count;
	int            result = 0;

	if (m_town != 0)
	{
		old_type = m_town->get_type();
		old_terrain = m_town->get_terrain();
	}
	if (old_type != type)
		result = get_layout_cache(type).get_load_cost();
	if (old_type != type || old_terrain != terrain)
		result += get_backdrop(type, terrain, get_scale_factor()).get_load_cost();
	return result;
}

//TMP VA(0x008b6230, 0x164)
static t_bitmap_group_cache& get_backdrop(t_town_type type, t_terrain_type terrain, double scale)
{
	static std::vector<t_backdrop_caches> arrays;
	int                                   i;

	for (i = 0; i < arrays.size(); i++)
	{
		if (scale == arrays[i].get_scale())
			break;
	}
	if (i == arrays.size())
		arrays.push_back(t_backdrop_caches(scale));
	return arrays[i].get_cache(type, terrain);
}

VA(0x008b6410, 0x9c)
void t_town_window::enter_town()
{
	m_town->visit_town(m_town);
	if (m_army.get() != 0)
		m_army->visit_town(m_town);
	update_nobility_display();
	check_for_grail();
	m_town->check_bonus_buildings(m_army.get(), this, true);
	update_creature_windows();
	update_nobility_display();
}

t_cached_ptr<t_bitmap_group> get_highlight(t_town_type type);

VA(0x008b64b0, 0x51c)
void t_town_window::set_new_town(t_town* town, t_progress_handler* handler)
{
	t_town_type    old_type = k_town_type_count;
	t_terrain_type old_terrain = k_terrain_count;
	t_town_type    type = town->get_type();
	t_terrain_type terrain = town->get_terrain();

	if (m_town != 0)
	{
		old_type = m_town->get_type();
		old_terrain = m_town->get_terrain();
		close_garrison_window();
		m_town->update_state();

		std::map<t_town*, t_counted_ptr<t_army> >::iterator i = m_visiting_armies.find(town);

		if (i != m_visiting_armies.end())
			m_army = (*i).second;
		if (m_army == 0)
		{
			t_visiting_army_selector selector;

			m_army = selector.choose_visiting_army(town);
		}
		m_frame->select_town(town, false);
	}
	if (m_town == 0 || town->get_type() != m_town->get_type())
		set_town_music(town->get_type());
	m_town = town;
	m_name_window->set_text(town->get_name());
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
		t_bitmap_layer*          layer = (*layer_ptr++).get();
		t_screen_rect            rect = m_bitmaps->find("town_image")->get_rect();
		int                      top = rect.bottom - layer->get_rect().height();

		if (m_backdrop_window != 0)
			m_backdrop_window->set_bitmap(layer, false);
		else
		{
			m_backdrop_window = new t_bitmap_layer_window(layer, t_screen_point(0, top), this, true);
			m_backdrop_window->move_to_back();
		}
		if (old_type != type)
			create_building_windows();

		std::list<t_counted_ptr<t_bitmap_layer_window> >::iterator window;

		for (window = m_backdrop_layers.begin(); window != m_backdrop_layers.end(); window++)
			(*window)->close(true);
		m_backdrop_layers.clear();
		for (; layer_ptr != m_backdrop->end(); layer_ptr++)
			m_backdrop_layers.push_back(
				new t_bitmap_layer_window((*layer_ptr).get(), t_screen_point(0, 0), m_backdrop_window, true));
	}
	create_buildings();
}

VA(0x008b69d0, 0x174)
inline t_cached_ptr<t_bitmap_group> get_highlight(t_town_type type)
{
	return get_layout_array().get_highlight(type);
}

VA(0x008b6b50, 0x25)
t_cached_ptr<t_bitmap_group> t_layout_array::get_highlight(t_town_type type) const
{
	return m_highlights[type].get();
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
	dialog->close(true);
	enter_town();
}

VA(0x008b6d90, 0x77a)
void t_town_window::create_dwelling_icons()
{
	t_screen_point  origin = get_interface_origin();
	t_screen_rect   text_rect;
	t_screen_rect   portrait_rect;
	t_bitmap_layer* inset_layer;
	t_bitmap_layer* layer;
	int             i;

	m_creature_rings = g_creature_rings.get();
	portrait_rect = m_creature_rings->find("portrait")->get_rect();
	inset_layer = m_creature_rings->find("inset");
	layer = m_creature_rings->find("inset_text");
	text_rect = layer->get_rect() - inset_layer->get_rect().top_left();
	for (i = 0; i < k_dwelling_icon_count; i++)
	{
		layer = m_bitmaps->find(format_string("dwelling_%i", i + 1));
		if (layer == 0)
			continue;

		t_screen_point point = layer->get_rect().top_left() - origin;

		m_dwelling_icons[i].button = new t_button(point, m_background);
		m_dwelling_icons[i].portrait
			= new t_bitmap_layer_cache_window(t_cached_ptr<t_bitmap_layer>(), t_screen_point(0, 0), m_dwelling_icons[i].button, true);
		m_dwelling_icons[i].button->set_released_image(m_dwelling_icons[i].portrait);
	}
	layer = m_bitmaps->find("creature_portrait_rings");
	if (layer != 0)
		new t_bitmap_layer_window(layer, -origin, m_background, true);
	for (i = 0; i < k_dwelling_icon_count; i++)
	{
		t_dwelling_icon& icon = m_dwelling_icons[i];

		if (icon.portrait == 0)
			continue;

		t_screen_point point = m_background->to_client(icon.button->get_screen_rect().top_left());

		icon.inset = new t_bitmap_layer_window(inset_layer, point - portrait_rect.top_left(), m_background, true);
		icon.inset->set_visible(false);
		icon.text = new t_text_window(get_font(text_rect.height()), text_rect, icon.inset, "", t_pixel_24(0, 0, 0), false,
		                              false);
		icon.text->set_justification(k_justify_center);
		icon.text->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	}
}

DATA(0x00ad0650)
static t_external_string const k_purchase_creature("purchase_creature.town");

static void add_creature_icon(t_town_window::t_dwelling_icon& icon, t_creature_type type, int growth, int population);

VA(0x008b7620, 0x3d0)
void t_town_window::set_dwelling_icons()
{
	t_town_type      type = m_town->get_type();
	std::string      text;
	t_dwelling_icon* next_icon;
	int              i;

	for (i = 0; i < k_dwelling_icon_count; i++)
	{
		t_dwelling_icon& icon = m_dwelling_icons[i];

		if (icon.portrait == 0)
			continue;
		icon.button->set_visible(false);
		icon.inset->set_visible(false);
	}
	next_icon = m_dwelling_icons;
	for (i = k_building_dwelling_1; i <= k_building_dwelling_8; i++)
	{
		t_town_building building = t_town_building(i);

		if (!m_town->has(building))
			continue;

		t_building_traits const& traits = get_traits(type, building);
		t_dwelling_icon&         icon = *next_icon++;

		if (icon.portrait == 0)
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

	if (icon.portrait == 0)
		return;
	add_creature_icon(icon, m_town->get_portal_creature(), m_town->get_growth(k_building_creature_portal),
	                  m_town->get_portal_population());
	icon.button->set_click_handler(bound_handler(*this, &t_town_window::creature_portal_click));
	icon.button->set_right_click_handler(add_2nd_argument(
		bound_handler(*this, &t_town_window::display_growth_breakdown_window), k_building_creature_portal));
	icon.button->set_visible(true);
}

VA(0x008b79f0, 0x2c2)
static void add_creature_icon(t_town_window::t_dwelling_icon& icon, t_creature_type type, int growth, int population)
{
	if (icon.portrait == 0)
		return;
	icon.creature = type;
	icon.portrait->set_bitmap(get_creature_portrait(type, 52), false);

	std::string text;

	text = format_string("%i", (growth + k_population_scale / 2) / k_population_scale);
	text = replace_keywords(k_purchase_creature, "%creature_name", get_creature_name(icon.creature, 2, false, false),
	                        "%growth", text);
	icon.portrait->set_help_balloon_text(text);
	icon.inset->set_visible(true);
	icon.text->set_text(abbreviate_number(population, *icon.text->get_font(), icon.text->get_width()));
}

DATA(0x00ad0638)
static t_external_string const k_no_mage_guild("no_mage_guild.misc");

VA(0x008b7dd0, 0x179)
void t_town_window::mage_guild(t_button* button)
{
	if (m_town->has(k_building_mage_guild_1))
	{
		(new t_mage_guild_window(m_town, m_army.get(), this, m_frame))->run_modal(false);
	}
	else
		ok_dialog(k_no_mage_guild, true, "", true);
}

DATA(0x00ad0620)
static t_external_string const k_no_armies_for_blacksmith("no_armies_for_blacksmith.text");

VA(0x008b8060, 0x197)
void t_town_window::blacksmith(t_button* button)
{
	if (m_garrison_window->get_army()->empty() && (m_army_window == 0 || m_army_window->get_army()->empty()))
	{
		ok_dialog(k_no_armies_for_blacksmith, false);
		return;
	}

	t_blacksmith_window* window = new t_blacksmith_window(m_town, m_army.get(), m_frame, this);

	window->run_modal(false);
	update_creature_windows();
	m_material_display.update();
}

DATA(0x00ad0608)
static t_external_string const k_castle_no_dwellings("town.castle_no_dwellings");

VA(0x008b8310, 0x229)
void t_town_window::castle(t_button* button)
{
	bool has_dwelling = m_town->has(k_building_creature_portal);
	int  i;

	for (i = k_building_dwelling_1; i <= k_building_dwelling_8; i++)
	{
		if (m_town->has(t_town_building(i)))
		{
			has_dwelling = true;
			break;
		}
	}
	if (has_dwelling)
	{
		t_counted_ptr<t_castle_window> window;

		window = new t_castle_window(m_town, this, get_recruitment_discount());
		window->run_modal(false);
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

VA(0x008b8560, 0xcc)
void t_town_window::skeleton_transformer(t_button* button)
{
	t_counted_ptr<t_skeleton_transformer_window> window
		= new t_skeleton_transformer_window(this, m_town, m_army.get());

	window->run_modal(false);
	update_creature_windows();
}

VA(0x008b8630, 0x47)
void t_town_window::on_close()
{
	stop_listening();
	if (g_cheat != 0 && g_cheat->is_open())
		g_cheat->close(true);
	g_cheat = 0;
}

VA(0x008b8680, 0x11f)
void t_town_window::prison(t_button* button)
{
	if (m_frame->can_act() && same_team(m_town->get_owner(), &m_town->get_map()->get_local_player()))
		m_town->free_prisoners();

	t_counted_ptr<t_town_prison_window> window = new t_town_prison_window(m_town, m_frame, this);

	window->run_modal(false);
}

VA(0x008b87a0, 0x10b)
void t_town_window::seminary(t_button* button)
{
	t_building_traits const& traits = get_traits(m_town->get_type(), k_building_seminary);
	t_seminary_window*       window = new t_seminary_window(
		&m_town->get_garrison(), &m_army->get_creatures(), *m_town, traits.name, m_town->get_school_skills(), this, m_frame);

	window->run_modal(false);
	m_material_display.update();
	m_town->learn_spells(m_town);
	if (m_army.get() != 0)
		m_army->learn_spells(m_town);
	update_nobility_display();
}

VA(0x008b88b0, 0x10b)
void t_town_window::university(t_button* button)
{
	t_building_traits const& traits = get_traits(m_town->get_type(), k_building_university);
	t_seminary_window*       window = new t_seminary_window(
		&m_town->get_garrison(), &m_army->get_creatures(), *m_town, traits.name, m_town->get_school_skills(), this, m_frame);

	window->run_modal(false);
	m_material_display.update();
	m_town->learn_spells(m_town);
	if (m_army.get() != 0)
		m_army->learn_spells(m_town);
	update_nobility_display();
}

DATA(0x00ad05f0)
static t_external_string const k_no_place_for_boat("town_no_place_for_boat.misc");
DATA(0x00ad05d8)
static t_external_string const k_no_money_for_boat("town_no_money_for_boat.misc");
DATA(0x00ad05c0)
static t_external_string const k_buy_boat("town_buy_boat.misc");
DATA(0x00ad05a8)
static t_external_string const k_ship_built("town_ship_built.misc");
DATA(0x00ad0590)
static t_external_string const k_cannot_build_boat_in_enemy("town_cannot_build_boat_in_enemy.misc");

VA(0x008b8f10, 0x44c)
void t_town_window::build_ship(t_button* button)
{
	t_material_array              cost;
	std::string                   text;
	t_counted_ptr<t_basic_dialog> dialog;
	t_adv_map_point               point;
	bool                          can_buy = false;
	t_player&                     player = m_town->get_map()->get_current_player();

	dialog = new t_basic_dialog(0);
	cost[k_gold] = 1000;
	cost[k_wood] = 10;
	if (!m_frame->can_act())
		text = m_frame->get_cannot_act_text();
	else if (!same_team(m_town->get_owner(), &player))
		text = k_cannot_build_boat_in_enemy;
	else if (!m_town->find_new_ship_position(point, false))
		text = k_no_place_for_boat;
	else
	{
		dialog->add_materials(cost, true);
		if (player.get_funds() < cost)
			text = k_no_money_for_boat;
		else
		{
			text = k_buy_boat;
			dialog->add_cancel_button();
			dialog->set_default_result(0);
			can_buy = true;
		}
		text = replace_keywords(text, cost);
	}
	dialog->add_ok_button();
	dialog->set_text(text, k_justify_center);
	dialog->open(false);
	if (dialog->run_modal(false) == 0)
		return;
	if (!can_buy)
		return;
	m_town->build_ship();
	player.spend(cost);
	m_material_display.update();
	ok_dialog(k_ship_built, false);
}

VA(0x008b9360, 0xda)
void t_town_window::describe_building(t_button* button, t_town_building building)
{
	t_building_traits const&      traits = get_traits(m_town->get_type(), building);
	t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(this);

	dialog->set_text(traits.help_text, k_justify_center);
	dialog->add_ok_button();
	dialog->set_default_result(1);
	dialog->set_title(traits.name);
	dialog->open(false);
	dialog->run_modal(false);
}

DATA(0x00ad0578)
static t_external_string const k_treasury_left_click("treasury_left_click.town");

VA(0x008b9550, 0x162)
void t_town_window::describe_treasury(t_button* button)
{
	t_building_traits const&      traits = get_traits(m_town->get_type(), k_building_treasury);
	t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(this);
	std::string text = replace_keywords(k_treasury_left_click, m_town->get_last_treasury_bonus(), k_gold);

	dialog->set_text(text, k_justify_center);
	dialog->add_ok_button();
	dialog->set_default_result(1);
	dialog->add_material(k_gold, m_town->get_last_treasury_bonus(), true, false);
	dialog->set_title(traits.name);
	dialog->open(false);
	dialog->run_modal(false);
}

DATA(0x00ad0560)
static t_external_string const k_mana_vortex_no_heroes("mana_vortex.no_heroes.town");
DATA(0x00ad0548)
static t_external_string const k_mana_vortex_already_used_plural("mana_vortex.already_used_plural.town");
DATA(0x00ad0530)
static t_external_string const k_mana_vortex_already_used_singular("mana_vortex.already_used_singular.town");
DATA(0x00ad0518)
static t_external_string const k_mana_vortex_already_full_plural("mana_vortex.already_full_plural.town");
DATA(0x00ad0500)
static t_external_string const k_mana_vortex_already_full_singular("mana_vortex.already_full_singular.town");
DATA(0x00ad04e8)
static t_external_string const k_mana_vortex_initial("mana_vortex.initial.town");
DATA(0x00ad04d0)
static t_external_string const k_mana_vortex_accepted("mana_vortex.accepted.town");
DATA(0x00ad04b8)
static t_external_string const k_mana_vortex_not_owner("mana_vortex.not_owner.town");

VA(0x008b9f40, 0x917)
void t_town_window::mana_vortex(t_button* button)
{
	t_creature_array         garrison;
	t_creature_array         army;
	bool                     has_garrison = false;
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
			text = k_mana_vortex_already_used_singular;
		else
			text = k_mana_vortex_already_used_plural;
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
		ok_dialog(k_mana_vortex_not_owner);
		return;
	}
	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (m_town->get_garrison()[i].get_number() > 0)
			has_garrison = true;

		t_hero* hero = m_town->get_garrison()[i].get_hero();

		if (hero != 0)
		{
			has_heroes = true;
			if (hero->get_spell_points() >= hero->get_maximum_spell_points() * 2)
				full_heroes.push_back(hero);
			else
			{
				can_use = true;

				t_counted_ptr<t_creature_stack> stack = hero;

				garrison.swap(stack, i);
			}
		}
	}
	if (m_army.get() != 0)
	{
		for (i = 0; i < t_creature_array::k_size; i++)
		{
			if (m_army->get_creatures()[i].get_number() > 0)
				has_army = true;

			t_hero* hero = m_army->get_creatures()[i].get_hero();

			if (hero != 0)
			{
				has_heroes = true;
				if (hero->get_spell_points() >= hero->get_maximum_spell_points() * 2)
					full_heroes.push_back(hero);
				else
				{
					can_use = true;

					t_counted_ptr<t_creature_stack> stack = hero;

					army.swap(stack, i);
				}
			}
		}
	}
	if (!has_garrison && !has_army)
	{
		describe_building(button, k_building_mana_vortex);
		return;
	}
	if (!has_heroes)
	{
		ok_dialog(k_mana_vortex_no_heroes);
		return;
	}
	if (!can_use)
	{
		std::string text;

		if (full_heroes.size() == 1)
			text = k_mana_vortex_already_full_singular;
		else
			text = k_mana_vortex_already_full_plural;
		text = replace_keywords(text, full_heroes);
		ok_dialog(text);
		return;
	}

	t_counted_ptr<t_dialog_mana_vortex> dialog;

	dialog = new t_dialog_mana_vortex(this, m_frame);
	dialog->init_dialog(&garrison, m_army.get() != 0 ? &army : 0, traits.name, k_mana_vortex_initial,
	                    k_mana_vortex_accepted);
	if (dialog->run_modal(false) != 0)
	{
		m_town->use_up_mana_vortex();
		update_creature_windows();
	}
}

DATA(0x00ad04a0)
static t_external_string const k_grail_offer_title("grail_offer.title");
DATA(0x00ad0488)
static t_external_string const k_grail_offer_text("grail_offer.text");
DATA(0x00ad0470)
static t_external_string const k_grail_refused_title("grail_refused.title");
DATA(0x00ad0458)
static t_external_string const k_grail_refused_text("grail_refused.text");
DATA(0x00ad0440)
static t_external_string const k_grail_already_built_title("grail_already_built.title");
DATA(0x00ad0428)
static t_external_string const k_grail_already_built_text("grail_already_built.text");

// Offers the player to build the grail that a creature in the town carries.
VA(0x008baec0, 0x763)
void t_town_window::check_for_grail()
{
	if (!m_frame->can_act() || m_town->get_owner_number() != m_town->get_map()->get_local_player_number())
		return;

	t_artifact const* artifact = 0;
	t_creature_stack* holder = 0;
	bool              in_backpack;
	int               slot;
	t_creature_array* armies[2];
	int               i;

	armies[0] = &m_town->get_garrison();
	armies[1] = m_army.get() != 0 ? &m_army->get_creatures() : 0;
	for (i = 0; artifact == 0 && i < sizeof(armies) / sizeof(armies[0]); i++)
	{
		if (armies[i] == 0)
			continue;
		if (armies[i]->get_owner_number() != m_town->get_map()->get_local_player_number())
			continue;
		for (int j = 0; artifact == 0 && j < t_creature_array::k_size; j++)
		{
			t_creature_stack& stack = (*armies[i])[j];
			int               count = stack.get_backpack_count();
			int               k;

			for (k = 0; artifact == 0 && k < count; k++)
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
			for (k = 0; artifact == 0 && k < k_artifact_slot_count; k++)
			{
				t_artifact const& worn_artifact = stack.get_artifact(t_artifact_slot(k));

				if (worn_artifact.has_effect(k_artifact_effect_grail))
				{
					artifact = &worn_artifact;
					holder = &stack;
					in_backpack = false;
					slot = k;
				}
			}
		}
	}
	if (artifact == 0)
		return;

	t_hero_keyword_replacer replacer;

	replacer.add_artifact(*artifact);
	replacer.add("%building_name", get_traits(m_town->get_type(), k_building_grail).name);

	bool was_asked = m_grail_towns.find(m_town) != m_grail_towns.end();

	m_grail_towns.insert(m_town);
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
		dialog->set_text(replacer(k_grail_offer_text), k_justify_center);
		dialog->add_ok_button();
		dialog->add_cancel_button();
		dialog->set_default_result(0);
		dialog->open(false);
		if (dialog->run_modal(false) != 0)
		{
			m_town->create_building(k_building_grail);
			fade_in(k_building_grail, false);
			if (in_backpack)
				holder->remove_backpack(slot);
			else
			{
				t_hero* hero = holder->get_hero();

				if (hero != 0)
					hero->remove(t_artifact_slot(slot));
			}
		}
	}
}

DATA(0x00ad0410)
static t_external_string const k_lord_portrait_help_balloon("town_lord_portrait_help_balloon.misc");

VA(0x008bb740, 0x2ff)
void t_town_window::update_nobility_display()
{
	t_hero* hero = m_town->get_best_nobility_hero();

	if (hero == 0 || hero->get_skill(k_skill_nobility) == k_mastery_none)
	{
		m_lord_border->set_visible(false);
		m_lord_button->set_visible(false);
		return;
	}
	m_lord_border->set_visible(true);

	t_cached_ptr<t_bitmap_layer> portrait = hero->get_portrait(52, false);

	m_lord_portrait->set_bitmap(portrait, false);

	t_hero_keyword_replacer replacer;

	replacer.add_hero(hero);
	replacer.add("%skill", get_name(t_skill(k_skill_nobility, hero->get_skill(k_skill_nobility))));
	replacer.add("%town_name", m_town->get_name());
	m_lord_button->set_help_balloon_text(replacer(k_lord_portrait_help_balloon));
	m_lord_button->set_visible(true);
}

DATA(0x00ad03f8)
static t_external_string const k_no_lords("town.no_lords");
DATA(0x00ad03e0)
static t_external_string const k_choose_lord_not_owner("town.choose_lord_not_owner");
extern t_external_string const k_choose_lord_title;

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
	t_creature_array*    armies[2];
	int                  i;

	armies[0] = &m_town->get_garrison();
	armies[1] = m_army.get() != 0 ? &m_army->get_creatures() : 0;
	for (i = 0; i < 2; i++)
	{
		if (armies[i] == 0)
			continue;
		if (armies[i]->get_owner_number() != m_town->get_owner_number())
			continue;
		for (int j = 0; j < t_creature_array::k_size; j++)
		{
			t_hero* hero = (*armies[i])[j].get_hero();

			if (hero != 0 && hero->get_skill_power(k_skill_nobility) > 0 && !hero->is_dead())
				heroes.push_back(hero);
		}
	}
	if (heroes.empty())
	{
		ok_dialog(k_no_lords, true, k_choose_lord_title);
		return;
	}

	t_counted_ptr<t_dialog_choose_lord> dialog = new t_dialog_choose_lord(heroes, m_town, this);

	if (dialog->run_modal(false) != 0)
		update_nobility_display();
}

VA(0x008bc000, 0x11b)
t_counted_ptr<t_army> t_town_window::get_trading_army(t_town* town)
{
	if (town == m_town)
		return m_army;

	std::map<t_town*, t_counted_ptr<t_army> >::iterator i = m_visiting_armies.find(town);

	if (i != m_visiting_armies.end())
		return (*i).second;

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

		if (i != m_visiting_armies.end() && (*i).first == town && (*i).second == army)
			return;

		std::map<t_town*, t_counted_ptr<t_army> >::value_type value(town, army);

		i = m_visiting_armies.insert(i, value);
		(*i).second = army;
	}
}

DATA(0x00ad03c8)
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
		result = dialog->run_modal(false);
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
	dialog->run_modal(false);
	close_garrison_window();

	std::map<t_town*, t_counted_ptr<t_army> >::iterator i = m_visiting_armies.find(m_town);

	if (i != m_visiting_armies.end())
		m_army = (*i).second;
	create_garrison_window();
}

VA(0x008bc800, 0x16f)
void t_town_window::caravan_handle_arrivals()
{
	t_counted_ptr<t_dialog_caravan_arrivals> dialog = new t_dialog_caravan_arrivals(this, m_town, m_town->get_map());

	if (dialog->init_dialog(m_army.get()))
	{
		dialog->run_modal(false);
		enter_town();
	}
}

VA(0x008bc970, 0xc2)
void t_town_window::caravan_view()
{
	t_counted_ptr<t_dialog_caravan_view> dialog = new t_dialog_caravan_view(this, m_frame, m_town->get_map());

	if (dialog->init_dialog(m_town))
		dialog->run_modal(false);
}

VA(0x008bca40, 0x6a7)
bool t_town_window::key_down(t_key_event event)
{
	if (event.check_key_event(g_chat_key, 0))
	{
		t_counted_ptr<t_chat_processor> processor = m_frame->get_chat_processor();

		if (processor != 0)
		{
			if (m_chat_window == 0)
				m_chat_window = new t_chat_window(this, processor);
			else
			{
				m_chat_window->close(true);
				m_chat_window = 0;
			}
		}
		return true;
	}
	if (event.check_key_event(k_key_tab, 0))
	{
		if (g_cheat != 0 && g_cheat->is_open())
			g_cheat->close(true);
		if (!m_frame->get_map()->is_network())
		{
			g_cheat = 0;
			g_cheat = new t_dialog_cheat(this, m_frame->get_map());
		}
		return true;
	}
	if (event.check_key_event(k_hotkey_purchase_building.c_str()[0], 0))
	{
		buy_building(0);
		return true;
	}
	if (event.check_key_event(k_hotkey_hire_hero.c_str()[0], 0))
	{
		if (m_town->has(k_building_tavern))
			hire_hero(0);
		return true;
	}
	if (event.check_key_event(k_hotkey_recruit_creature.c_str()[0], 0))
	{
		castle(0);
		return true;
	}
	if (event.check_key_event(k_hotkey_view_caravan.c_str()[0], k_shift_modifier))
	{
		display_caravan_window();
		return true;
	}
	if (event.check_key_event(k_hotkey_mage_guild.c_str()[0], 0))
	{
		mage_guild(0);
		return true;
	}
	if (event.check_key_event(k_hotkey_marketplace.c_str()[0], 0))
	{
		marketplace();
		return true;
	}
	if (event.check_key_event(' ', 0))
	{
		if (!m_frame->can_act())
		{
			ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
			return true;
		}

		int player_number = m_frame->get_map()->get_local_player_number();

		if (m_army_window != 0 && m_army_window->get_army() != 0
		    && m_army_window->get_army()->get_owner_number() == player_number
		    && m_town->get_owner_number() == player_number)
			m_army_window->swap(m_garrison_window);
		return true;
	}
	if (event.code != k_key_right && event.code != k_keypad_6)
	{
		if (event.code != k_key_left && event.code != k_keypad_4)
			return t_window::key_down(event);
		if (g_game_keys[k_game_key_left])
		{
			if (m_army_window != 0 && m_army_is_selected)
			{
				if (m_army_window->select_prev())
				{
					m_army_is_selected = false;
					m_garrison_window->select_first_valid(t_creature_array::k_size - 1, true);
				}
			}
			else if (m_garrison_window->select_prev() && m_army_window != 0)
			{
				m_army_is_selected = true;
				m_army_window->select_first_valid(t_creature_array::k_size - 1, true);
			}
		}
		return true;
	}
	if (g_game_keys[k_game_key_right])
	{
		if (m_army_window != 0 && m_army_is_selected)
		{
			if (m_army_window->select_next())
			{
				m_army_is_selected = false;
				m_garrison_window->select_first_valid(0, false);
			}
		}
		else if (m_garrison_window->select_next() && m_army_window != 0)
		{
			m_army_is_selected = true;
			m_army_window->select_first_valid(0, false);
		}
	}
	return true;
}

VA(0x008bd0f0, 0xba)
void t_town_window::trigger_temporary_army_events()
{
	std::map<t_town*, t_counted_ptr<t_army> >::iterator i;

	if (m_army.get() != 0)
		m_army->trigger_events();
	for (i = m_visiting_armies.begin(); i != m_visiting_armies.end() && !m_town->get_map()->is_game_over(); i++)
	{
		if ((*i).second.get() != 0 && !(*i).second->empty())
			(*i).second->trigger_events();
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
	if (message->get_type() == k_message_chat && m_chat_window == 0)
		get_dialog_sound(k_dialog_sound_cyclops_melee)->play(get_sound_volume(), false, false);
	return false;
}

VA(0x008bd2e0, 0x13)
void t_town_window::unknown_10()
{
	if (is_open())
		m_material_display.update();
}

// Closes the window with all dialogs over it.
VA(0x008bd300, 0xaf)
void t_town_window::update_town_window()
{
	t_counted_ptr<t_town_window> reference(this);

	if (!is_open())
		return;
	if (!m_frame->close_modal_dialog())
		m_update_callback.start(0, bound_handler(*this, &t_town_window::update_town_window));
}

VA(0x008bd3b0, 0x36)
void t_town_window::unknown_14()
{
	if (is_open())
	{
		m_town_list->update();
		if (m_town != 0 && m_town->get_information_level() < k_mastery_grandmaster)
			update_town_window();
	}
}

VA(0x008bd3f0, 0x3e)
void t_town_window::close_dialog()
{
	if (is_open())
		close_click(0);
}
