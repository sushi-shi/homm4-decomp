#include "precompiled.h"

#include "blacksmith_window.h"

#include "abbreviate_number.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "army.h"
#include "artifact_cost.h"
#include "artifact_keyword.h"
#include "artifact_properties.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "building_traits.h"
#include "button_cache.h"
#include "creature_array_window.h"
#include "creature_stack.h"
#include "default_artifacts.h"
#include "external_string.h"
#include "font.h"
#include "foreign_creature_array_window_controls.h"
#include "format_string.h"
#include "interface_help.h"
#include "player.h"
#include "portrait_size.h"
#include "simple_dialog.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "tile_size.h"
#include "town.h"

#include <iostream>
#include <stdio.h>

// What the blacksmith of a kind of town sells.
struct t_blacksmith_table
{
	t_artifact_type const* potions;
	t_artifact_type const* arms;
};

namespace
{
	DATA_AT(0x00a5af88)
	static t_artifact_type k_life_potions[] =
	{
		k_artifact_potion_of_restoration,
		k_artifact_holy_water,
		k_artifact_potion_of_healing,
		k_artifact_potion_of_mirth,
		k_artifact_potion_of_precognition,
		k_artifact_none
	};
	DATA_AT(0x00a5afa0)
	static t_artifact_type k_life_arms[] = {k_artifact_plate_mail, k_artifact_longsword, k_artifact_none};
	DATA_AT(0x00a5afac)
	static t_artifact_type k_order_potions[] =
	{
		k_artifact_potion_of_restoration,
		k_artifact_potion_of_precognition,
		k_artifact_potion_of_cold,
		k_artifact_binding_liquid,
		k_artifact_potion_of_fire_resistance,
		k_artifact_none
	};
	DATA_AT(0x00a5afc4)
	static t_artifact_type k_order_arms[] =
	{
		k_artifact_chainmail,
		k_artifact_mages_staff,
		k_artifact_telescope,
		k_artifact_none
	};
	DATA_AT(0x00a5afd4)
	static t_artifact_type k_death_potions[] =
	{
		k_artifact_potion_of_restoration,
		k_artifact_vial_of_poison,
		k_artifact_cloud_of_despair,
		k_artifact_vial_of_choking_gas,
		k_artifact_potion_of_precognition,
		k_artifact_none
	};
	DATA_AT(0x00a5afec)
	static t_artifact_type k_death_arms[] =
	{
		k_artifact_chainmail,
		k_artifact_longsword,
		k_artifact_shield,
		k_artifact_none
	};
	DATA_AT(0x00a5affc)
	static t_artifact_type k_chaos_potions[] =
	{
		k_artifact_potion_of_restoration,
		k_artifact_kreegan_fire,
		k_artifact_vial_of_acid,
		k_artifact_potion_of_precognition,
		k_artifact_potion_of_mana,
		k_artifact_none
	};
	DATA_AT(0x00a5b014)
	static t_artifact_type k_chaos_arms[] = {k_artifact_crossbow, k_artifact_greatsword, k_artifact_none};
	DATA_AT(0x00a5b020)
	static t_artifact_type k_nature_potions[] =
	{
		k_artifact_potion_of_restoration,
		k_artifact_potion_of_precognition,
		k_artifact_potion_of_strength,
		k_artifact_potion_of_health,
		k_artifact_potion_of_mana,
		k_artifact_none
	};
	DATA_AT(0x00a5b038)
	static t_artifact_type k_nature_arms[] =
	{
		k_artifact_leather_armor,
		k_artifact_longbow,
		k_artifact_shield,
		k_artifact_none
	};
	DATA_AT(0x00a5b048)
	static t_artifact_type k_might_potions[] =
	{
		k_artifact_potion_of_restoration,
		k_artifact_potion_of_resistance,
		k_artifact_potion_of_endurance,
		k_artifact_potion_of_quickness,
		k_artifact_potion_of_precognition,
		k_artifact_none
	};
	// The help text of the Arsenal does not name the shield.
	DATA_AT(0x00a5b060)
	static t_artifact_type k_might_arms[] =
	{
		k_artifact_axe,
		k_artifact_greatsword,
		k_artifact_leather_armor,
		k_artifact_shield,
		k_artifact_none
	};
}

DATA_AT(0x00a5b078)
t_blacksmith_table g_blacksmith_table[] =
{
	{k_life_potions,   k_life_arms},
	{k_order_potions,  k_order_arms},
	{k_death_potions,  k_death_arms},
	{k_chaos_potions,  k_chaos_arms},
	{k_nature_potions, k_nature_arms},
	{k_might_potions,  k_might_arms}
};

DATA_AT(0x00aa14f0)
t_external_string const        k_hotkey_buy("buy.hot_keys");
DATA_AT(0x00aa14e0)
t_button_cache                 k_l_arrow("dialog.blacksmith.l_arrow");
DATA_AT(0x00aa14d0)
t_button_cache                 k_r_arrow("dialog.blacksmith.r_arrow");
DATA_AT(0x00aa14c8)
t_bitmap_group_cache           k_center_box("dialog.blacksmith.center_box");
DATA_AT(0x00aa14c0)
t_bitmap_group_cache           k_blacksmith_background_bitmaps("dialog.blacksmith.layout");
DATA_AT(0x00aa1488)
t_bitmap_group_cache k_blacksmith_picture_bitmaps[] =
{
	t_bitmap_group_cache("dialog.blacksmith.life"),
	t_bitmap_group_cache("dialog.blacksmith.order"),
	t_bitmap_group_cache("dialog.blacksmith.death"),
	t_bitmap_group_cache("dialog.blacksmith.chaos"),
	t_bitmap_group_cache("dialog.blacksmith.nature"),
	t_bitmap_group_cache("dialog.blacksmith.might"),
	t_bitmap_group_cache("dialog.blacksmith.generic")
};

VA(0x0059a900, 0x3ba)
t_button* create_blacksmith_button(std::string const& name, t_cached_ptr<t_bitmap_group> bitmaps, t_window* parent)
{
	t_bitmap_layer* layer;
	t_button*       button;
	t_window*       image;
	t_screen_rect   rect;

	layer = bitmaps->find(name + "_released");
	rect = layer->get_rect();
	button = new t_button(rect.top_left(), parent);
	image = new t_bitmap_layer_window(layer, -rect.top_left(), button);
	button->set_released_image(image);
	layer = bitmaps->find(name + "_pressed");
	if (layer != NULL)
	{
		image = new t_bitmap_layer_window(layer, -rect.top_left(), button);
		button->set_pressed_image(image);
	}
	else
	{
		layer = bitmaps->find(name + "_depressed");
		if (layer != NULL)
		{
			image = new t_bitmap_layer_window(layer, -rect.top_left(), button);
			button->set_pressed_image(image);
		}
	}
	layer = bitmaps->find(name + "_disabled");
	if (layer != NULL)
	{
		image = new t_bitmap_layer_window(layer, -rect.top_left(), button);
		button->set_disabled_image(image);
	}
	layer = bitmaps->find(name + "_highlighted");
	if (layer != NULL)
	{
		image = new t_bitmap_layer_window(layer, -rect.top_left(), button);
		button->set_highlighted_image(image);
	}
	button->update_size();
	return button;
}

VA(0x0059acc0, 0x1318)
t_blacksmith_window::t_blacksmith_window(t_town const* town, t_army const* army, t_adventure_frame* frame, t_window* parent)
	: t_window(k_invisible, parent), t_adventure_frame_listener(frame)
{
	t_screen_rect         rect;
	t_bitmap_layer const* layer;
	t_window*             window;
	t_text_window*        text_window;
	t_button*             button;
	int                   i;
	// Chosen for the match, not proven: the debug build has 4 bytes here that nothing
	// reads; the name is ours.
	int                   index;

	m_town = town;
	m_army = army;
	for (i = 0; i < k_maximum_arms; i++)
	{
		m_arms[i].m_count_window = NULL;
		m_arms[i].m_is_used = false;
	}
	for (i = 0; i < k_maximum_potions; i++)
	{
		m_potions[i].m_count_window = NULL;
		m_potions[i].m_is_used = false;
	}
	m_player = &m_town->get_map()->get_local_player();
	m_gold = m_player->get_funds()[k_gold];
	m_total_cost = 0;

	t_screen_rect parent_rect;

	m_bitmaps = k_blacksmith_background_bitmaps.get();
	parent_rect = get_parent()->get_client_rect();
	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);

	t_screen_point point(0, 0);

	// The image has none of these four layers any more, so the windows are empty.
	layer = m_bitmaps->find("top");
	window = new t_bitmap_layer_window(layer, point, this);
	layer = m_bitmaps->find("left");
	window = new t_bitmap_layer_window(layer, point, this);
	layer = m_bitmaps->find("bottom");
	window = new t_bitmap_layer_window(layer, point, this);
	layer = m_bitmaps->find("right");
	window = new t_bitmap_layer_window(layer, point, this);
	layer = m_bitmaps->find("background");
	window = new t_bitmap_layer_window(layer, point, this);
	point = -layer->get_rect().top_left();
	if (m_army == NULL)
	{
		layer = m_bitmaps->find("border");
		window = new t_bitmap_layer_window(layer, point, window);
	}
	m_town_bitmaps = k_blacksmith_picture_bitmaps[town->get_type()].get();
	layer = m_town_bitmaps->find("bg_picture");
	rect = m_bitmaps->find("picture")->get_rect();
	window = new t_bitmap_layer_window(layer, rect.top_left(), this);

	rect = m_bitmaps->find("title_banner")->get_rect();
	text_window = new t_text_window(get_font(rect.height()), rect, this,
	                                get_traits(m_town->get_type(), k_building_blacksmith).name, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();

	t_artifact_type const* artifact = g_blacksmith_table[m_town->get_type()].arms;

	i = 0;
	while (*artifact != k_artifact_none)
	{
		create_item_display(*artifact, window, &m_arms[i]);
		i++;
		artifact++;
	}
	artifact = g_blacksmith_table[m_town->get_type()].potions;
	i = 0;
	while (*artifact != k_artifact_none)
	{
		create_item_display(*artifact, window, &m_potions[i]);
		i++;
		artifact++;
	}

	rect = m_bitmaps->find("kingdom_gold_text")->get_rect();
	m_gold_window = new t_text_window(get_font(16), rect, this, abbreviate_number(m_gold, rect.width()),
	                                  t_pixel_24(0, 0, 0));
	m_gold_window->set_center_horizontal();
	rect = m_bitmaps->find("total_spent_text")->get_rect();
	m_total_cost_window = new t_text_window(get_font(22), rect, this, format_string("%i", m_total_cost),
	                                        t_pixel_24(0, 0, 0));
	m_total_cost_window->set_center_horizontal();

	t_screen_point      buy_position;
	t_help_block const& help = get_help_block("shared");

	rect = m_bitmaps->find("close_button")->get_rect();
	button = new t_button(g_ok_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_blacksmith_window::close_click));
	set_help(button, help, "ok");
	button->add_hotkey(t_key_event(k_key_enter));

	buy_position = m_bitmaps->find("purchase_button_pressed")->get_rect().top_left();
	m_buy_button = new t_button(k_buy_button.get(), buy_position, this, "");
	m_buy_button->set_click_handler(bound_handler(*this, &t_blacksmith_window::buy_click));
	m_buy_button->enable(false);
	set_help(m_buy_button, help, "buy");
	m_buy_button->add_hotkey(t_key_event(k_hotkey_buy.c_str()[0]));
	create_creature_windows();
}

VA(0x0059c2b0, 0x1006)
void t_blacksmith_window::create_item_display(t_artifact_type artifact, t_window* parent, t_blacksmith_item_struct* item)
{
	t_screen_rect         rect;
	char                  name[128];
	char                  cache_name[128];
	t_screen_point        point(0, 0);
	t_help_block const&   help = get_help_block("blacksmith");
	t_bitmap_layer const* layer;
	t_window*             window; // the parent keeps it

	rect = m_town_bitmaps->find(get_keyword(artifact))->get_rect();
	sprintf(cache_name, "dialog.blacksmith.%s", get_keyword(artifact));
	item->m_button = new t_button(t_button_cache(cache_name).get(), rect.top_left(), parent, "");
	item->m_button->enable(true);
	item->m_button->set_help_balloon_text(get_name(artifact, false));
	item->m_button->set_right_click_text(::get_help_text(artifact));
	item->m_button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_blacksmith_window::item_clicked_up), item));
	item->m_button->update_size();

	sprintf(name, "l_arrow_%s", get_keyword(artifact));
	rect = m_town_bitmaps->find(name)->get_rect();
	item->m_down_button = new t_blacksmith_button(item->m_button, k_l_arrow.get(), rect.top_left(), parent, "");
	item->m_down_button->set_click_handler(
		add_2nd_argument(bound_handler(*this, &t_blacksmith_window::item_clicked_down), item));
	set_help(item->m_down_button, help, "item_down");

	sprintf(name, "r_arrow_%s", get_keyword(artifact));
	rect = m_town_bitmaps->find(name)->get_rect();
	item->m_up_button = new t_blacksmith_button(item->m_button, k_r_arrow.get(), rect.top_left(), parent, "");
	item->m_up_button->set_click_handler(
		add_2nd_argument(bound_handler(*this, &t_blacksmith_window::item_clicked_up), item));
	set_help(item->m_up_button, help, "item_up");

	item->m_artifact = get_default_artifact(artifact);
	item->m_is_used = true;
	item->m_count = 0;

	t_cached_ptr<t_bitmap_group> center_box = k_center_box.get();

	layer = center_box->find("box");
	sprintf(name, "number_%s", get_keyword(artifact));
	rect = m_town_bitmaps->find(name)->get_rect();

	point = rect.top_left();
	rect = center_box->find("box")->get_rect();
	rect += point;
	window = new t_bitmap_layer_window(layer, rect.top_left(), parent);
	item->m_count_window = new t_text_window(get_font(rect.height() * 2 / 3), rect, parent,
	                                         format_string("%i", item->m_count), t_pixel_24(0, 0, 0));
	item->m_count_window->set_justification(k_justify_center);
	item->m_count_window->set_center_vertical();

	sprintf(name, "text_%s", get_keyword(artifact));
	rect = m_town_bitmaps->find(name)->get_rect();
	item->m_cost_window = new t_text_window(get_font(rect.height()), rect, parent,
	                                        format_string("%i", get_artifact_cost(item->m_artifact)), t_pixel_24(0, 0, 0));
	item->m_cost_window->set_justification(k_justify_center);
}

VA(0x0059d2c0, 0x58b)
void t_blacksmith_window::create_creature_windows()
{
	t_adventure_map* map = m_town->get_map();
	int              player_number = map->get_local_player_number();
	bool             is_foreign = m_town->get_owner_number() != player_number || !m_frame->can_act();
	t_screen_point   point;
	t_window*        window; // the parent keeps it
	t_screen_rect    rect = m_bitmaps->find("army_display")->get_rect();

	point = rect.top_left();
	point.y += 72; // the garrison stands above it

	t_creature_array_window::t_layout layout;

	if (m_army != NULL)
	{
		m_army_window = new t_creature_array_window(point, &const_cast<t_army*>(m_army)->get_creatures(),
		                                            t_creature_array_window::k_layout_lower, 0, this, m_frame, true);
		m_army_window->set_select_handler(bound_handler(*this, &t_blacksmith_window::hero_select));
		layout = t_creature_array_window::k_layout_upper;
		if (m_army->get_owner_number() != player_number)
			is_foreign = true;
		if (is_foreign)
			setup_foreign_creature_array_window_controls(*map, m_army_window);
	}
	else
	{
		m_army_window = NULL;
		layout = t_creature_array_window::k_layout_single;
		rect = m_bitmaps->find("army_display_single")->get_rect();
	}
	m_garrison_window = new t_creature_array_window(rect.top_left(), &const_cast<t_town*>(m_town)->get_garrison(), layout, 0,
	                                            this, m_frame, true);
	m_garrison_window->set_select_handler(bound_handler(*this, &t_blacksmith_window::hero_select));
	if (is_foreign)
		setup_foreign_creature_array_window_controls(*map, m_garrison_window);
	if (m_army_window != NULL)
		m_garrison_window->link_selection(m_army_window);

	t_bitmap_layer const* layer = m_bitmaps->find("large_portrait_frame");

	window = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);
	m_portrait = NULL;
	rect = m_bitmaps->find("hero_portrait")->get_rect();
	m_portrait = new t_bitmap_layer_window(NULL, rect.top_left(), this);
	if (m_army != NULL)
	{
		m_army_window->select_first();
		m_selected_window = m_army_window;
		if (m_army_window->get_selected_slot() < 0)
		{
			m_garrison_window->select_first();
			m_selected_window = m_garrison_window;
		}
	}
	else
	{
		m_garrison_window->select_first();
		m_selected_window = m_garrison_window;
	}
}

void t_blacksmith_window::add_to_total_cost(int amount)
{
	m_total_cost += amount;
	m_total_cost_window->set_text(format_string("%i", m_total_cost));
	check_buy_button_disable();
}

void t_blacksmith_window::subtract_from_total_cost(int amount)
{
	m_total_cost -= amount;
	m_total_cost_window->set_text(format_string("%i", m_total_cost));
	check_buy_button_disable();
}

VA(0x0059d850, 0x22a)
void t_blacksmith_window::item_clicked_up(t_button* button, t_blacksmith_item_struct* item)
{
	if (!m_frame->can_act())
	{
		ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
		return;
	}
	if (m_selected_window->get_selected_slot() < 0)
		return;
	if (item->m_count < 9999)
	{
		int cost = get_artifact_cost(item->m_artifact);

		item->m_count++;
		add_to_total_cost(cost);
		item->m_count_window->set_text(format_string("%i", item->m_count));
		check_buy_button_disable();
	}
}

VA(0x0059da80, 0x135)
void t_blacksmith_window::item_clicked_down(t_button* button, t_blacksmith_item_struct* item)
{
	if (m_selected_window->get_selected_slot() < 0)
		return;
	if (item->m_count > 0)
	{
		int cost = get_artifact_cost(item->m_artifact);

		item->m_count--;
		subtract_from_total_cost(cost);
		item->m_count_window->set_text(format_string("%i", item->m_count));
		check_buy_button_disable();
	}
}

VA(0x0059dbc0, 0x311)
void t_blacksmith_window::buy_click(t_button* button)
{
	t_creature_stack* stack = NULL;
	int               i = 0;
	int               j = 0;

	if (m_total_cost > m_gold)
		return;
	if (m_selected_window->get_selected_slot() < 0)
		return;
	stack = get_selected_creature();
	if (stack == NULL)
		return;

	for (i = 0; i < k_maximum_arms; i++)
	{
		if (!m_arms[i].m_is_used)
			continue;
		for (j = 0; j < m_arms[i].m_count; j++)
			stack->add(m_arms[i].m_artifact, true);
		m_arms[i].m_count = 0;
		m_arms[i].m_count_window->set_text(format_string("0"));
	}
	for (i = 0; i < k_maximum_potions; i++)
	{
		if (!m_potions[i].m_is_used)
			continue;
		for (j = 0; j < m_potions[i].m_count; j++)
			stack->add(m_potions[i].m_artifact, true);
		m_potions[i].m_count = 0;
		m_potions[i].m_count_window->set_text(format_string("0"));
	}
	m_player->spend(k_gold, m_total_cost);
	m_gold -= m_total_cost;
	subtract_from_total_cost(m_total_cost);

	t_screen_rect rect = m_bitmaps->find("kingdom_gold_text")->get_rect();

	m_gold_window->set_text(abbreviate_number(m_gold, rect.width()));
}

t_creature_stack* t_blacksmith_window::get_selected_creature()
{
	t_creature_stack* stack = NULL;
	t_creature_array* army = m_selected_window->get_army();

	if (m_selected_window->get_selected_slot() < 0)
		return NULL;
	if (m_selected_window == m_garrison_window)
		stack = &(*army)[m_garrison_window->get_selected_slot()];
	else if (m_selected_window == m_army_window)
		stack = &(*army)[m_army_window->get_selected_slot()];
	return stack;
}

VA(0x0059dee0, 0x201)
void t_blacksmith_window::show_current_creature()
{
	t_creature_stack* stack = NULL;

	stack = get_selected_creature();
	if (stack == NULL)
		return;
	if (stack->get_number() == 0)
		return;
	m_portrait->set_bitmap(stack->get_portrait(k_large_portrait_size, false), false);
	m_portrait->set_help_balloon_text(stack->get_name(false));
}

VA(0x0059e0f0, 0x41)
void t_blacksmith_window::hero_select(t_creature_array_window* window, int slot)
{
	m_selected_window = window;
	if (slot == -1)
		return;
	show_current_creature();
	m_buy_button->enable(true);
	check_buy_button_disable();
}

VA(0x0059e140, 0x1b5)
bool t_blacksmith_window::check_buy_button_disable()
{
	t_creature_stack* stack = NULL;

	if (m_selected_window->get_selected_slot() < 0)
	{
		m_buy_button->enable(false);
		return true;
	}

	t_adventure_map* map = m_town->get_map();
	t_player*        player = &map->get_local_player();
	t_player*        owner = &map->get_player(m_selected_window->get_army()->get_owner_number());

	if (!same_team(owner, player))
	{
		m_buy_button->enable(false);
		return true;
	}
	stack = get_selected_creature();
	if (stack == NULL)
	{
		m_buy_button->enable(false);
		return true;
	}
	if (m_total_cost == 0)
	{
		m_buy_button->enable(false);
		return true;
	}
	if (m_total_cost > m_gold)
	{
		m_buy_button->enable(false);
		return true;
	}
	m_buy_button->enable(true);
	return false;
}

void t_blacksmith_window::close_click(t_button* button)
{
	close();
}

// Evidence: folded with t_scenario_info_window::close_dialog.
void t_blacksmith_window::close_dialog()
{
	if (is_open())
		close_click(NULL);
}

VA(0x0059e300, 0xc3)
void t_blacksmith_window::on_materials_changed()
{
	if (!is_open())
		return;
	m_gold = m_player->get_funds()[k_gold];
	m_gold_window->set_text(abbreviate_number(m_gold, m_gold_window->get_width()));
	check_buy_button_disable();
}

VA(0x0059e3d0, 0x39)
t_blacksmith_button::t_blacksmith_button(t_button* item_button, t_cached_ptr<t_button_bitmaps>& bitmaps,
                                         t_screen_point point, t_window* parent, std::string const& text)
	: t_button(bitmaps, point, parent, text), m_item_button(item_button)
{
}

VA(0x0059e610, 0x34)
void t_blacksmith_button::left_button_down(t_mouse_event const& event)
{
	if (m_is_pressed || m_is_disabled)
		return;
	m_is_pressed = true;
	set_image();
	m_item_button->set_pressed(true);
}

VA(0x0059e650, 0x3d)
void t_blacksmith_button::left_button_up(t_mouse_event const& event)
{
	if (!m_is_pressed)
		return;
	m_is_pressed = false;
	set_image();
	m_click_handler(this);
	m_item_button->set_pressed(false);
}

VA(0x0059e690, 0x4b)
void t_blacksmith_button::mouse_leaving(t_window* old_window, t_window* new_window, t_mouse_event const& event)
{
	if (is_child(new_window))
		return;
	if (m_is_pressed || m_is_highlighted)
	{
		m_is_pressed = false;
		m_is_highlighted = false;
		set_image();
		m_item_button->set_pressed(false);
	}
}
