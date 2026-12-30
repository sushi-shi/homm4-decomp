#include "precompiled.h"

#include "abbreviate_number.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "army_dialog_base.h"
#include "basic_dialog.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "blacksmith_window.h"
#include "building_traits.h"
#include "button.h"
#include "button_cache.h"
// Chosen for the match, not proven: the place of this line among the others.
#include "castle_window.h"
#include "combat_model_window.h"
#include "creature.h"
#include "creature_traits.h"
#include "dialog_creature_portal.h"
#include "enum_operators.h"
#include "external_string.h"
#include "format_string.h"
#include "interface_help.h"
#include "main_window.h"
#include "material_icons.h"
#include "material_keywords.h"
#include "music.h"
#include "owned_ptr.h"
#include "player.h"
#include "recruit_dialog.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "skill_icon.h"
#include "sound.h"
#include "sound_configurations.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "tile_size.h"
#include "town.h"
#include "town_window.h"

DATA_AT(0x00aa62d0)
t_bitmap_group_cache              k_castle_background_bitmaps("dialog.castle_screen");
// Dead in retail (never read).
DATA_AT(0x00aa62c8)
t_bitmap_group_cache              k_icon_stats_27("icons.stats.27");
DATA_AT(0x00aa62b0)
static t_external_string const    k_not_enough_resources("not_enough_resources.castle_window");
DATA_AT(0x00aa6298)
static t_external_string const    k_text_not_enough_slots("not_enough_slots.castle_window");
DATA_AT(0x00aa6280)
static t_external_string const    k_text_not_enough_creatures("not_enough_creatures.castle_window");
DATA_AT(0x00aa6268)
static t_external_string const    k_text_weekly_growth("weekly_growth.castle_window");
DATA_AT(0x00aa6250)
static t_external_string const    k_text_creatures_recruited("creatures_recruited.castle_window");

VA(0x005c1a90, 0x151e)
t_castle_window::t_castle_window(t_town* town, t_town_window* town_window, int discount)
	: t_window(k_invisible, town_window), t_adventure_frame_listener(town_window->get_adventure_frame())
{
	t_screen_rect    rect;
	t_screen_rect    parent_rect;
	t_adventure_map* map;
	t_bitmap_layer*  layer;
	t_bitmap_layer*  creature_layer;
	t_window*        window; // Dead in retail (never read)
	t_button*        button;
	int              i;
	t_town_building  building;

	m_town_window = town_window;
	m_town = town;
	map = m_town->get_map();
	m_player = &map->get_local_player();
	m_starting_gold = m_player->get_funds()[k_gold];
	m_discount = discount;
	m_creature_count = 0;
	if (m_town->has(k_building_creature_portal))
		m_has_portal = true;
	else
		m_has_portal = false;
	m_bitmaps = k_castle_background_bitmaps.get();
	parent_rect = get_parent()->get_client_rect();
	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;

	init(rect);

	t_screen_point origin(0, 0);
	std::string    name;

	layer = m_bitmaps->find("background");
	window = new t_bitmap_layer_window(layer, origin, this);
	origin = -layer->get_rect().top_left();

	t_screen_point  monster_origin(0, 0);
	t_screen_point  frame_origin(0, 0);
	t_bitmap_layer* blank_layer;
	t_town_type     town_type = m_town->get_type();
	int             index;

	monster_origin = m_bitmaps->find("monster_1")->get_rect().top_left();
	creature_layer = m_bitmaps->find("creature_background");
	blank_layer = m_bitmaps->find("blank_background");
	frame_origin = creature_layer->get_rect().top_left() - monster_origin; // Dead in retail (never read)
	frame_origin = -creature_layer->get_rect().top_left();
	index = 0;

	for (building = k_building_dwelling_1; building <= k_building_dwelling_8; enum_incr(building))
	{
		if (!m_town->has(building))
			continue;

		t_building_traits const& traits = get_traits(town_type, building);

		if (index < 3)
			name = format_string("monster_%d", index + 1);
		else if (m_has_portal)
			name = format_string("monster_%d_of_6", index + 1);
		else
			name = format_string("monster_%d_of_5", index + 1);
		rect = m_bitmaps->find(name)->get_rect();
		window = new t_bitmap_layer_window(creature_layer, rect.top_left() + frame_origin, this);
		create_creature_window(rect, traits.creature, building, m_town->get_population(traits.creature), index);
		m_creature_count++;
		m_creature_buttons[index]->set_click_handler(add_2nd_argument(bound_handler(*this, &t_castle_window::recruit_creatures),
		                                                              index));
		index++;
	}
	while (index < k_portal_window)
	{
		if (index < 3)
			name = format_string("monster_%d", index + 1);
		else if (m_has_portal)
			name = format_string("monster_%d_of_6", index + 1);
		else
			name = format_string("monster_%d_of_5", index + 1);
		rect = m_bitmaps->find(name)->get_rect();
		window = new t_bitmap_layer_window(blank_layer, rect.top_left() + frame_origin, this);
		index++;
	}
	if (m_has_portal)
	{
		rect = m_bitmaps->find("monster_6_of_6")->get_rect();
		window = new t_bitmap_layer_window(creature_layer, rect.top_left() + frame_origin, this);
		create_creature_window(rect, m_town->get_portal_creature(), k_building_creature_portal,
		                       m_town->get_portal_population(), k_portal_window);
		m_creature_buttons[k_portal_window]->set_click_handler(bound_handler(*this, &t_castle_window::recruit_portal));
	}
	layer = m_bitmaps->find("resource_layer");
	window = new t_bitmap_layer_window(layer, origin, this);

	std::string text_name;

	for (i = 0; i < k_material_count; i++)
	{
		text_name = format_string("text_%s", k_material_keyword[i]);
		rect = m_bitmaps->find(text_name)->get_rect();
		m_material_texts[i] = new t_text_window(get_font(rect.height()), rect, this, "", t_pixel_24(0, 0, 0));
		m_material_texts[i]->set_justification(k_justify_center);
	}
	material_update();

	t_help_block const& help = get_help_block("castle");

	rect = m_bitmaps->find("purchase_all_button")->get_rect();
	button = new t_button(g_max_button.get(), rect.top_left(), this, "");
	if (map->get_local_player_number() != m_town->get_owner_number())
		button->enable(false);
	else
		button->set_click_handler(bound_handler(*this, &t_castle_window::purchase_all_click));
	set_help(button, help, "maximum");
	button->add_hotkey(t_key_event(k_hotkey_buy.c_str()[0]));
	rect = m_bitmaps->find("close_button")->get_rect();
	button = new t_button(g_ok_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_castle_window::close_click));
	set_help(button, help, "ok");
	button->add_hotkey(t_key_event(k_key_enter));
}

void t_castle_window::material_update()
{
	t_material_array const& funds = m_player->get_funds();
	int                     i;

	for (i = 0; i < k_material_count; i++)
	{
		if (m_material_texts[i] == NULL)
			continue;
		m_material_texts[i]->set_text(
			abbreviate_number(funds[i], *m_material_texts[i]->get_font(), m_material_texts[i]->get_width()));
	}
	m_town_window->update_materials();
}

static int const k_statistic_font_size = 12; // of the growth, the statistics and the costs of a creature

// The panel of one creature in the castle window: name, growth, the model, which is a button,
// the icons and numbers of the statistics, three places for the cost and four for abilities.
// The layers describe the first panel, "Monster_1"; the others are shifted from it to
// `position`. The quantity and the statistics are filled in at the end.
VA(0x005c3120, 0x2ada)
void t_castle_window::create_creature_window(t_screen_rect& position, t_creature_type type, t_town_building building,
                                             int quantity, int index)
{
	t_screen_rect  rect;
	t_screen_rect  monster_rect = m_bitmaps->find("Monster_1")->get_rect();
	t_screen_point origin = -monster_rect.top_left() + position.top_left();

	std::string               name;
	t_creature_traits const&  traits = get_traits(type);
	t_castle_creature_window& window = m_creature_windows[index];
	t_bitmap_layer*           layer;
	t_window*                 icon;
	int                       i;

	m_creature_windows[index].m_creature_type = type;
	rect = m_bitmaps->find("creature_name")->get_rect() + origin;
	m_creature_windows[index].m_name_text = new t_text_window(get_font(14), rect, this, "", t_pixel_24(0, 0, 0));
	m_creature_windows[index].m_name_text->set_center_horizontal();
	m_creature_windows[index].m_name_text->set_center_vertical();
	rect = m_bitmaps->find("creature_growth")->get_rect() + origin;
	m_creature_windows[index].m_growth_text = new t_text_window(get_font(k_statistic_font_size), rect, this, "", t_pixel_24(0, 0, 0));
	m_creature_windows[index].m_growth_text->set_center_horizontal();
	m_creature_windows[index].m_growth_text->set_center_vertical();

	rect = m_bitmaps->find("animation")->get_rect();
	m_creature_buttons[index] = new t_button(rect.top_left() + origin, this);

	t_window* model_parent = new t_window(t_screen_rect(0, 0, 0, 0), k_invisible, m_creature_buttons[index]);

	rect -= rect.top_left();
	m_creature_windows[index].m_model_window = new t_combat_model_window(rect, model_parent);
	m_creature_windows[index].m_model_window->set(m_town->get_type());
	m_creature_windows[index].m_model_window->set(type);
	model_parent->set_size_from_children();
	m_creature_buttons[index]->set_released_image(model_parent);

	t_help_block const& help = get_help_block("shared");
	t_help_block const& army_help = get_help_block("army_screen");

	layer = m_bitmaps->find("damage");
	icon = new t_bitmap_layer_window(layer, origin, this);
	set_help(icon, help, "damage");
	rect = m_bitmaps->find("damage_text")->get_rect() + origin;
	m_creature_windows[index].m_damage_text = new t_text_window(get_font(k_statistic_font_size), rect, this, "", t_pixel_24(0, 0, 0));
	m_creature_windows[index].m_damage_text->set_center_horizontal();

	layer = m_bitmaps->find("melee_attack");
	icon = new t_bitmap_layer_window(layer, origin, this);
	set_help(icon, army_help, "melee_attack");
	rect = m_bitmaps->find("melee_attack_text")->get_rect() + origin;
	m_creature_windows[index].m_melee_attack_text = new t_text_window(get_font(k_statistic_font_size), rect, this, "", t_pixel_24(0, 0, 0));
	m_creature_windows[index].m_melee_attack_text->set_center_horizontal();

	layer = m_bitmaps->find("melee_defense");
	icon = new t_bitmap_layer_window(layer, origin, this);
	set_help(icon, army_help, "melee_defense");
	rect = m_bitmaps->find("melee_defense_text")->get_rect() + origin;
	m_creature_windows[index].m_melee_defense_text = new t_text_window(get_font(k_statistic_font_size), rect, this, "", t_pixel_24(0, 0, 0));
	m_creature_windows[index].m_melee_defense_text->set_center_horizontal();

	layer = m_bitmaps->find("hit_points");
	icon = new t_bitmap_layer_window(layer, origin, this);
	set_help(icon, help, "hit_points");
	rect = m_bitmaps->find("hit_points_text")->get_rect() + origin;
	m_creature_windows[index].m_hit_points_text = new t_text_window(get_font(k_statistic_font_size), rect, this, "", t_pixel_24(0, 0, 0));
	m_creature_windows[index].m_hit_points_text->set_center_horizontal();

	layer = m_bitmaps->find("ranged_attack");
	icon = new t_bitmap_layer_window(layer, origin, this);
	set_help(icon, army_help, "ranged_attack");
	rect = m_bitmaps->find("ranged_attack_text")->get_rect() + origin;
	m_creature_windows[index].m_ranged_attack_text = new t_text_window(get_font(k_statistic_font_size), rect, this, "", t_pixel_24(0, 0, 0));
	m_creature_windows[index].m_ranged_attack_text->set_center_horizontal();

	layer = m_bitmaps->find("ranged_defense");
	icon = new t_bitmap_layer_window(layer, origin, this);
	set_help(icon, army_help, "ranged_defense");
	rect = m_bitmaps->find("ranged_defense_text")->get_rect() + origin;
	m_creature_windows[index].m_ranged_defense_text = new t_text_window(get_font(k_statistic_font_size), rect, this, "", t_pixel_24(0, 0, 0));
	m_creature_windows[index].m_ranged_defense_text->set_center_horizontal();

	layer = m_bitmaps->find("shots");
	icon = new t_bitmap_layer_window(layer, origin, this);
	set_help(icon, help, "shots");
	rect = m_bitmaps->find("shots_text")->get_rect() + origin;
	m_creature_windows[index].m_shots_text = new t_text_window(get_font(k_statistic_font_size), rect, this, "", t_pixel_24(0, 0, 0));
	m_creature_windows[index].m_shots_text->set_center_horizontal();

	layer = m_bitmaps->find("speed");
	icon = new t_bitmap_layer_window(layer, origin, this);
	set_help(icon, help, "speed");
	rect = m_bitmaps->find("speed_text")->get_rect() + origin;
	m_creature_windows[index].m_speed_text = new t_text_window(get_font(k_statistic_font_size), rect, this, "", t_pixel_24(0, 0, 0));
	m_creature_windows[index].m_speed_text->set_center_horizontal();

	layer = m_bitmaps->find("movement");
	icon = new t_bitmap_layer_window(layer, origin, this);
	set_help(icon, help, "movement");
	rect = m_bitmaps->find("movement_text")->get_rect() + origin;
	m_creature_windows[index].m_movement_text = new t_text_window(get_font(k_statistic_font_size), rect, this, "", t_pixel_24(0, 0, 0));
	m_creature_windows[index].m_movement_text->set_center_horizontal();

	m_material_icons = g_material_icons.get();
	for (i = 0; i < t_castle_creature_window::k_cost_count; i++)
	{
		rect = m_bitmaps->find(format_string("resource_%d", i + 1))->get_rect();
		rect += origin;
		window.m_cost_icons[i] = new t_bitmap_layer_window(NULL, rect.top_left(), this);
		rect = m_bitmaps->find(format_string("resource_%d_text", i + 1))->get_rect();
		rect += origin;
		window.m_cost_texts[i] = new t_text_window(get_font(k_statistic_font_size), rect, this, "", t_pixel_24(0, 0, 0));
		window.m_cost_texts[i]->set_center_horizontal();
	}

	t_counted_ptr<t_skill_icon>     icon_window;
	std::vector<t_creature_ability> abilities = traits.ability_list;
	t_screen_point                  point;

	for (i = 0; i < t_castle_creature_window::k_ability_count; i++)
	{
		rect = t_screen_rect(0, 0, k_skill_icon_size, k_skill_icon_size);
		point = m_bitmaps->find(format_string("ability_%i", i + 1))->get_rect().top_left();
		rect += point;
		rect += origin;
		m_creature_windows[index].m_ability_icons[i] = new t_skill_icon(rect, this);
	}
	layer = m_bitmaps->find("abilities_frame");
	icon = new t_bitmap_layer_window(layer, origin, this);
	update_creature_quantity(window, type, quantity);
	update_creature_stats(window, type, building);
}

// Retail bug: the color was meant for the text window, the text has no place for it.
void t_castle_window::update_creature_quantity(t_castle_creature_window& window, t_creature_type type, int quantity)
{
	std::string text;

	text = format_string("%d %s", quantity, get_creature_name(type, quantity, false, false).c_str(), t_pixel_24(0, 0, 0));
	window.m_name_text->set_text(text);
	window.m_name_text->set_center_horizontal();
	window.m_name_text->set_center_vertical();
}

// Retail bug: the growth of a week is cut off here, while the window of the town rounds it. With a
// governor of 10 percent it says 9 pikemen, and there it is 10.
VA(0x005c5c00, 0x772)
void t_castle_window::update_creature_stats(t_castle_creature_window& window, t_creature_type type, t_town_building building)
{
	std::string              text;
	t_owned_ptr<t_creature>  creature(new t_creature(type, 1));
	t_creature_traits const& traits = get_traits(type);
	int                      i;
	float                    value;

	window.m_creature_type = type;

	int damage_low = creature->get_damage_low();
	int damage_high = creature->get_damage_high();

	window.m_damage_text->set_text(format_string("%i-%i", damage_low, damage_high));
	value = creature->get_offense(false);
	text = format_string("%i", int(value * 10.0f + 0.5f));
	window.m_melee_attack_text->set_text(text);
	value = creature->get_defense_basic(false);
	text = format_string("%i", int(value * 10.0f + 0.5f));
	window.m_melee_defense_text->set_text(text);
	window.m_hit_points_text->set_text(format_string("%i", creature->get_hit_points()));
	value = creature->get_offense(true);
	text = format_string("%i", int(value * 10.0f + 0.5f));
	window.m_ranged_attack_text->set_text(text);
	value = creature->get_defense_basic(true);
	text = format_string("%i", int(value * 10.0f + 0.5f));
	window.m_ranged_defense_text->set_text(text);
	if (creature->has_ability(k_ability_unlimited_shots))
		window.m_shots_text->set_text(k_text_infinity_abbreviation);
	else if (creature->has_ability(k_ability_ranged))
		window.m_shots_text->set_text(format_string("%i", creature->get_shots()));
	else
		window.m_shots_text->set_text(k_text_not_applicable);
	window.m_speed_text->set_text(format_string("%i", creature->get_speed()));
	// In cells of the battlefield; the window of a creature in combat shows a third of it.
	window.m_movement_text->set_text(format_string("%i", traits.combat_movement));
	window.m_model_window->set(type);

	std::vector<t_creature_ability> const& abilities = traits.ability_list;

	for (i = 0; i < t_castle_creature_window::k_ability_count; i++)
	{
		if (i < abilities.size())
			window.m_ability_icons[i]->set_ability(abilities[i]);
		else
			window.m_ability_icons[i]->set_ability(k_ability_none);
	}

	int        count = 0;
	t_material material;

	for (material = k_gold; material < k_material_count; enum_incr(material))
	{
		int cost = traits.cost[material];

		if (material == k_gold)
			cost = (cost * (100 - m_discount) + 50) / 100;
		if (cost == 0)
			continue;

		t_bitmap_layer* layer = m_material_icons->find(k_material_keyword[material]);

		window.m_cost_icons[count]->set_bitmap(layer, false);
		window.m_cost_texts[count]->set_text(format_string("%i", cost));
		window.m_cost_icons[count]->set_visible(true);
		window.m_cost_texts[count]->set_visible(true);
		count++;
	}
	for (; count < t_castle_creature_window::k_cost_count; count++)
	{
		window.m_cost_icons[count]->set_visible(false);
		window.m_cost_texts[count]->set_visible(false);
	}

	int growth = m_town->get_growth(building) / k_population_scale;

	if (growth < 1)
		growth = 1;
	text = replace_keywords(k_text_weekly_growth, "%number", format_string("%i", growth));
	window.m_growth_text->set_text(text);
}

VA(0x005c6380, 0x51f)
void t_castle_window::recruit_creatures(t_button* button, int index)
{
	if (!m_frame->can_act())
	{
		ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
		return;
	}

	int player_number = m_town->get_map()->get_local_player_number();

	if (m_town->get_owner_number() != player_number)
	{
		ok_dialog(k_buy_creatures_not_owner, true, "", true);
		return;
	}

	t_counted_ptr<t_recruit_dialog> dialog;
	t_creature_type                 type = m_creature_windows[index].m_creature_type;
	int                             population = m_town->get_population(type);
	t_material_array const&         funds = m_player->get_funds();

	if (!check_garrison_space(m_town, type))
		return;

	int cost = (get_traits(type).cost[k_gold] * (100 - m_discount) + 50) / 100;

	dialog = new t_recruit_dialog(this, m_frame, type, population, funds, cost);

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_recruit)->play(get_sound_volume());
	if (dialog->run_modal() == t_recruit_dialog::k_result_cancel)
	{
		play_music(music);
		return;
	}
	play_music(music);
	m_town->hire_creatures(type, dialog->get_amount(), cost);
	update_creature_quantity(m_creature_windows[index], type, m_town->get_population(type));
	material_update();
}

VA(0x005c68d0, 0x425)
void t_castle_window::recruit_portal(t_button* button)
{
	if (!m_frame->can_act())
	{
		ok_dialog(m_frame->get_cannot_act_text());
		return;
	}

	t_counted_ptr<t_dialog_creature_portal> dialog;
	t_material_array const&                 funds = m_player->get_funds();
	t_creature_type                         type = m_town->get_portal_creature();
	int                                     player_number = m_town->get_map()->get_local_player_number();

	if (m_town->get_owner_number() != player_number)
	{
		ok_dialog(k_buy_creatures_not_owner);
		return;
	}
	if (!check_garrison_space(m_town, type))
		return;
	dialog = new t_dialog_creature_portal(this, m_frame, m_town, funds, m_discount);
	if (dialog->run_modal() != t_dialog_creature_portal::k_result_cancel)
	{
		t_creature_type selected_type = dialog->get_creature_type();

		if (check_garrison_space(m_town, selected_type))
		{
			int cost = (get_traits(selected_type).cost[k_gold] * (100 - m_discount) + 50) / 100;

			m_town->use_portal(dialog->get_amount(), cost);
		}
	}

	t_creature_type portal_type = m_town->get_portal_creature();
	int             population = m_town->get_portal_population();

	update_creature_quantity(m_creature_windows[k_portal_window], portal_type, population);
	update_creature_stats(m_creature_windows[k_portal_window], m_town->get_portal_creature(), k_building_creature_portal);
	material_update();
}

// Evidence: the debug build reads the funds twice in front of the first vector and sets one more
// number to 0; nothing uses them. The names are ours. The price in two steps is of Complete alone:
// with one step the return of `can_act` calls _Destroy of the numbers.
VA(0x005c6d00, 0x9f1)
void t_castle_window::purchase_all_click(t_button* button)
{
	t_material_array const&      funds = m_player->get_funds(); // Dead in retail (never read)
	int                          gold = m_player->get_funds()[k_gold]; // Dead in retail (never read)
	int                          total_cost = 0; // Dead in retail (never read)
	int                          count = 0;
	bool                         has_bought = false;
	bool                         has_creatures = false;
	bool                         has_space = false;
	std::vector<t_creature_type> types;
	std::vector<int>             counts;
	int                          i;
	t_creature_type              type;

	if (!m_frame->can_act())
	{
		ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
		return;
	}

	t_adventure_map* map = m_town->get_map();
	int              player_number = map->get_local_player_number();

	if (m_town->get_owner_number() != player_number)
	{
		ok_dialog(k_buy_creatures_not_owner);
		return;
	}

	for (i = m_creature_count - 1; i >= 0; i--)
	{
		type = m_creature_windows[i].m_creature_type;
		count = m_town->get_population(type);

		t_creature_traits const& traits = get_traits(type);

		if (count == 0)
			continue;
		has_creatures = true;
		if (!m_town->get_garrison().can_add(type))
			continue;
		has_space = true;

		int cost = traits.cost[k_gold] * (100 - m_discount);

		cost = (cost + 50) / 100;
		count = m_town->hire_creatures(type, count, cost);
		if (count > 0)
		{
			update_creature_quantity(m_creature_windows[i], type, m_town->get_population(type));
			has_bought = true;
			types.push_back(type);
			counts.push_back(count);
		}
	}
	if (m_has_portal)
	{
		type = m_town->get_portal_creature();
		count = m_town->get_portal_population();

		t_creature_traits const& traits = get_traits(type);

		if (count != 0)
		{
			has_creatures = true;
			if (m_town->get_garrison().can_add(type))
			{
				has_space = true;

				int cost = traits.cost[k_gold] * (100 - m_discount);

				cost = (cost + 50) / 100;
				count = m_town->use_portal(count, cost);
				if (count > 0)
				{
					has_bought = true;
					types.push_back(type);
					counts.push_back(count);
					update_creature_quantity(m_creature_windows[k_portal_window], type, m_town->get_portal_population());
				}
			}
		}
	}
	if (!has_creatures)
	{
		ok_dialog(k_text_not_enough_creatures, false);
		return;
	}
	if (!has_space)
	{
		ok_dialog(k_text_not_enough_slots, false);
		return;
	}
	if (!has_bought)
	{
		ok_dialog(k_not_enough_resources, false);
		return;
	}

	t_screen_point  point = get_mouse_screen_position();
	t_basic_dialog* dialog = new t_basic_dialog(NULL);

	dialog->set_text(k_text_creatures_recruited);
	for (i = 0; i < types.size(); i++)
		dialog->add_creature(types[i], counts[i], false);
	dialog->add_ok_button();
	dialog->open(point, true, k_align_top);
	dialog->run_modal();
	material_update();
}

void t_castle_window::close_click(t_button* button)
{
	close();
}

// Evidence: folded with t_scenario_info_window::close_dialog.
void t_castle_window::close_dialog()
{
	if (is_open())
		close_click(NULL);
}
