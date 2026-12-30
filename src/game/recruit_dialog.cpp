#include "precompiled.h"

#include "recruit_dialog.h"

#include "abbreviate_number.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "blacksmith_window.h"
#include "button.h"
#include "button_cache.h"
#include "combat_model_window.h"
#include "creature_traits.h"
#include "external_string.h"
#include "font.h"
#include "format_string.h"
#include "interface_help.h"
#include "material_icons.h"
#include "material_keywords.h"
#include "material_names.h"
#include "replace_keywords.h"
#include "standard_fonts.h"

#include <algorithm>
#include <ctype.h>

DATA_AT(0x00ac1960)
static t_bitmap_group_cache const k_bitmaps("dialog.recruit");
DATA_AT(0x00ac1950)
t_button_cache g_max_button("button.max");

VA(0x007f5b00, 0x1ce)
t_recruit_dialog::t_recruit_dialog(t_window* parent, t_adventure_frame* frame, t_creature_type type, int available,
                                   t_material_array const& funds, int cost)
	: t_bitmap_layer_window(NULL, t_screen_point(0, 0), NULL), t_adventure_frame_listener(frame)
{
	initialize(type, available, funds, k_bitmaps.get(), cost);
}

VA(0x007f5cf0, 0x222)
t_recruit_dialog::t_recruit_dialog(t_window* parent, t_adventure_frame* frame, t_creature_type type, int available,
                                   t_material_array const& funds, t_cached_ptr<t_bitmap_group> bitmaps, int cost)
	: t_bitmap_layer_window(NULL, t_screen_point(0, 0), NULL), t_adventure_frame_listener(frame)
{
	initialize(type, available, funds, bitmaps, cost);
}

VA(0x007f5f20, 0x16b)
void t_recruit_dialog::add_ability_icons()
{
	for (int i = 0; i < k_ability_icon_count; i++)
	{
		t_screen_rect  rect = t_screen_rect(0, 0, k_skill_icon_size, k_skill_icon_size);
		t_screen_point origin = m_bitmaps->find(format_string("ability_%i", i + 1))->get_rect().top_left();

		rect += origin;
		m_ability_icons[i] = new t_skill_icon(rect, this);
	}
}

void t_recruit_dialog::set_ability_icons()
{
	std::vector<t_creature_ability> const& abilities = m_traits->ability_list;
	int                                    i;

	for (i = 0; i < k_ability_icon_count; i++)
		m_ability_icons[i]->set_ability(k_ability_none);
	for (i = 0; i < abilities.size(); i++)
	{
		if (m_traits->has_ability(abilities[i]))
			m_ability_icons[i]->set_ability(abilities[i]);
	}
}

// One of several lines of text that share a rectangle.
VA(0x007f6090, 0x1f6)
t_text_window* t_recruit_dialog::add_text(std::string const& text, std::string const& name, int lines, int line)
{
	t_screen_rect        rect;
	t_cached_ptr<t_font> font;

	t_bitmap_layer const* layer = m_bitmaps->find(name);

	rect = layer->get_rect();

	int size = rect.height() / lines;

	font = get_font(size);

	int height = font->get_height();

	rect.top += height * line;
	rect.bottom = rect.top + height;

	t_text_window* window = new t_text_window(font, rect, this, text, t_pixel_24(0, 0, 0));

	window->set_justification(k_justify_center);
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	return window;
}

VA(0x007f6290, 0x1f8)
t_text_window* t_recruit_dialog::add_text(std::string const& text, std::string const& name, int lines)
{
	t_screen_rect        rect;
	t_cached_ptr<t_font> font;

	t_bitmap_layer const* layer = m_bitmaps->find(name);

	rect = layer->get_rect();
	font = get_font(rect.height() / lines);

	t_text_window* window = new t_text_window(font, rect, this, text, t_pixel_24(0, 0, 0));

	window->set_justification(k_justify_center);
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	return window;
}

VA(0x007f6490, 0x24d)
t_text_window* t_recruit_dialog::add_text(int number, std::string const& name, int lines)
{
	t_screen_rect        rect;
	t_cached_ptr<t_font> font;
	std::string          text;

	rect = m_bitmaps->find(name)->get_rect();
	font = get_font(rect.height() / lines);
	text = abbreviate_number(number, *font, rect.width());

	t_text_window* window = new t_text_window(font, rect, this, text, t_pixel_24(0, 0, 0));

	window->set_justification(k_justify_center);
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	return window;
}

// The materials that the creature costs. The amounts are set later.
VA(0x007f66e0, 0x8ce)
void t_recruit_dialog::add_cost_icons(std::string const& name, t_window_list& icons,
                                      std::vector<t_text_window*>& texts, std::string const& keyword)
{
	t_material_array const& cost = m_traits->cost;
	int                     count = cost.get_count(); // Dead in retail (never read)
	t_cached_ptr<t_font>    font = get_font(16);
	t_screen_rect           material_rect = m_material_icons->get_rect();
	int                     height = font->get_height() + material_rect.height(); // Dead in retail (never read)
	t_help_block const&     help_block = get_help_block("creature_purchase");
	t_bitmap_layer const*   layer;

	assert(count > 0 && count <= 3);

	t_screen_rect icon_rects[3];

	layer = m_bitmaps->find(name + "_1");
	icon_rects[0] = layer->get_rect();
	layer = m_bitmaps->find(name + "_2");
	icon_rects[1] = layer->get_rect();
	layer = m_bitmaps->find(name + "_3");
	icon_rects[2] = layer->get_rect();

	t_screen_rect text_rects[3];

	layer = m_bitmaps->find(name + "_text_1");
	text_rects[0] = layer->get_rect();
	layer = m_bitmaps->find(name + "_text_2");
	text_rects[1] = layer->get_rect();
	layer = m_bitmaps->find(name + "_text_3");
	text_rects[2] = layer->get_rect();

	t_screen_point         point;
	t_screen_rect          text_rect; // Dead in retail (never used)
	t_bitmap_layer_window* window;
	int                    place = 0;

	for (int i = 0; i < k_material_count; i++)
	{
		if (cost[i] == 0 && i != k_gold)
			continue;
		layer = m_material_icons->find(k_material_keyword[i]);
		point.x = (icon_rects[place].width() - layer->get_width()) / 2 + icon_rects[place].left;
		point.y = (icon_rects[place].height() - layer->get_height()) / 2 + icon_rects[place].top;
		window = new t_bitmap_layer_window(layer, point, this);
		set_help(window, help_block, keyword);

		std::string text = help_block.get_help(keyword);

		text = replace_keywords(text, "%material", k_material_name[i]);
		window->set_right_click_text(text);
		icons.push_back(window);

		t_text_window* text_window
			= new t_text_window(font, text_rects[place], this, "", t_pixel_24(0, 0, 0));

		text_window->set_justification(k_justify_center);
		text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
		set_help(text_window, help_block, "total_cost");
		text_window->set_right_click_text(text);
		texts.push_back(text_window);
		place++;
	}
}

void t_recruit_dialog::cancel_clicked(t_button* button)
{
	m_modal_result = k_result_cancel;
	close();
}

VA(0x007f6fb0, 0x4f5)
void t_recruit_dialog::create_buttons()
{
	t_screen_rect       rect;
	t_help_block const& help = get_help_block("creature_purchase");
	t_button*           button;

	rect = m_bitmaps->find("buy_button")->get_rect();
	button = m_purchase_button = new t_button(k_buy_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_recruit_dialog::purchase_clicked));
	set_help(button, help, "pay");
	button->add_hotkey(t_key_event(k_hotkey_buy.c_str()[0]));
	rect = m_bitmaps->find("cancel_button")->get_rect();
	button = new t_button(g_cancel_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_recruit_dialog::cancel_clicked));
	set_help(button, help, "cancel");
	button->add_hotkey(t_key_event(k_key_escape));
}

VA(0x007f74b0, 0x11bc)
void t_recruit_dialog::create_icons()
{
	t_screen_point        origin(0, 0);
	t_help_block const&   help = get_help_block("shared");
	t_bitmap_layer const* layer;
	t_window*             window;

	layer = m_bitmaps->find("damage");
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, help, "damage");
	layer = m_bitmaps->find("hit_points");
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, help, "hit_points");
	layer = m_bitmaps->find("movement");
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, help, "movement");
	layer = m_bitmaps->find("melee_attack");
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, help, "attack_skill");
	layer = m_bitmaps->find("melee_defense");
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, help, "defense_skill");
	layer = m_bitmaps->find("speed");
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, help, "speed");
	layer = m_bitmaps->find("gold");
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, help, "gold");
	layer = m_bitmaps->find("sulfur");
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, help, "sulfur");
	layer = m_bitmaps->find("mercury");
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, help, "mercury");
	layer = m_bitmaps->find("crystal");
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, help, "crystal");
	layer = m_bitmaps->find("gems");
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, help, "gems");
	layer = m_bitmaps->find("wood");
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, help, "wood");
	layer = m_bitmaps->find("ore");
	window = new t_bitmap_layer_window(layer, origin, this);
	set_help(window, help, "ore");
	layer = m_bitmaps->find("abilities_frame");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("animation_frame");
	window = new t_bitmap_layer_window(layer, origin, this);
}

DATA_AT(0x00ac1938)
static t_external_string const k_text_available("Available.recruit");
DATA_AT(0x00ac1920)
static t_external_string const k_text_total_cost("Total_Cost.recruit");
DATA_AT(0x00ac1908)
static t_external_string const k_text_recruit("Recruit.recruit");

static int const k_creature_font_size = 14; // of the statistics of the creature

VA(0x007f89a0, 0x1011)
void t_recruit_dialog::create_text()
{
	add_text(k_text_available, "available_number", 2);
	m_available_text = add_text(format_string("%i", m_maximum), "available_number", 2, 1);
	add_text(k_text_recruit, "recruit_number", 2);
	m_recruit_text = add_text("0", "recruit_number", 2, 1);
	add_text(k_text_total_cost, "total_cost_text", 1);

	t_screen_rect rect;

	rect = m_bitmaps->find("damage_text")->get_rect();
	m_damage_text = new t_text_window(get_font(k_creature_font_size), rect, this, "", t_pixel_24(0, 0, 0));
	m_damage_text->set_center_horizontal();
	m_damage_text->set_center_vertical();
	rect = m_bitmaps->find("hit_points_text")->get_rect();
	m_hit_points_text = new t_text_window(get_font(k_creature_font_size), rect, this, "", t_pixel_24(0, 0, 0));
	m_hit_points_text->set_center_horizontal();
	m_hit_points_text->set_center_vertical();
	rect = m_bitmaps->find("movement_text")->get_rect();
	m_movement_text = new t_text_window(get_font(k_creature_font_size), rect, this, "", t_pixel_24(0, 0, 0));
	m_movement_text->set_center_horizontal();
	m_movement_text->set_center_vertical();
	rect = m_bitmaps->find("melee_attack_text")->get_rect();
	m_attack_text = new t_text_window(get_font(k_creature_font_size), rect, this, "", t_pixel_24(0, 0, 0));
	m_attack_text->set_center_horizontal();
	m_attack_text->set_center_vertical();
	rect = m_bitmaps->find("melee_defense_text")->get_rect();
	m_defense_text = new t_text_window(get_font(k_creature_font_size), rect, this, "", t_pixel_24(0, 0, 0));
	m_defense_text->set_center_horizontal();
	m_defense_text->set_center_vertical();
	rect = m_bitmaps->find("speed_text")->get_rect();
	m_speed_text = new t_text_window(get_font(k_creature_font_size), rect, this, "", t_pixel_24(0, 0, 0));
	m_speed_text->set_center_horizontal();
	m_speed_text->set_center_vertical();
	set_stats();
	add_text(m_funds[k_gold], "gold_text", 1);
	add_text(m_funds[k_wood], "wood_text", 1);
	add_text(m_funds[k_ore], "ore_text", 1);
	add_text(m_funds[k_crystal], "crystal_text", 1);
	add_text(m_funds[k_sulfur], "sulfur_text", 1);
	add_text(m_funds[k_mercury], "mercury_text", 1);
	add_text(m_funds[k_gems], "gems_text", 1);
}

// The movement in cells of the battlefield. The window of a creature in combat shows a third of it.
// Retail bug: attack and defense are cut off, and most tenths are a little too small as a float. So
// 31 of the 74 creatures show one less here than in the window of the castle, which rounds: the
// bandit has 8 and 8, not 9 and 9.
VA(0x007f99c0, 0x269)
void t_recruit_dialog::set_stats()
{
	m_damage_text->set_text(format_string("%i-%i", m_traits->damage_low, m_traits->damage_high));
	m_hit_points_text->set_text(format_string("%i", m_traits->hit_points));
	m_movement_text->set_text(format_string("%i", m_traits->combat_movement));
	m_attack_text->set_text(format_string("%i", int(m_traits->offense * 10)));
	m_defense_text->set_text(format_string("%i", int(m_traits->defense * 10)));
	m_speed_text->set_text(format_string("%i", m_traits->speed));
}

VA(0x007f9c30, 0x69b)
void t_recruit_dialog::initialize(t_creature_type type, int available, t_material_array const& funds,
                                  t_cached_ptr<t_bitmap_group> bitmaps, int cost)
{
	m_amount = 0;
	m_funds = funds;
	m_bitmaps = bitmaps;
	m_material_icons = g_material_icons.get();
	m_traits = &get_traits(type);
	m_available = available;

	t_screen_point        position(0, 0); // Dead in retail (never read)
	t_bitmap_layer const* layer = m_bitmaps->find("background");
	t_screen_rect         rect = layer->get_rect();

	set_bitmap(layer, false);
	rect += t_screen_point((m_parent->get_screen_rect().width() - rect.width()) / 2,
	                       (m_parent->get_screen_rect().height() - rect.height()) / 2);
	move(rect);
	set_drop_shadow(true);

	std::string text; // Dead in retail (never used)

	layer = m_bitmaps->find("title");
	rect = layer->get_rect();
	m_title = new t_text_window(get_font(rect.height()), rect, this, "", t_pixel_24(0, 0, 0));
	m_title->set_justification(k_justify_center);
	m_title->set_center_vertical();
	m_title->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	rect = m_bitmaps->find("creature_box")->get_rect();
	m_model_window = new t_combat_model_window(rect, this, type);
	add_ability_icons();
	set_ability_icons();
	create_text();
	create_icons();
	create_buttons();
	layer = m_bitmaps->find("scrollbar");
	rect = layer->get_rect();
	m_scrollbar = new t_scrollbar(rect.top_left(), rect.width(), this, 0, 0, false);
	m_scrollbar->set_handler(bound_handler(*this, &t_recruit_dialog::slider_change));
	set_creature(type, available, cost);
}

// Dead in retail (never called).
void t_recruit_dialog::maximum_clicked(t_button* button)
{
	m_scrollbar->set_position(m_maximum);
}

VA(0x007fa2d0, 0x1a)
void t_recruit_dialog::purchase_clicked(t_button* button)
{
	m_modal_result = m_amount > 0 ? k_result_buy : k_result_cancel;
	close();
}

void t_recruit_dialog::set_cost_windows(std::vector<t_text_window*>& texts, t_material_array const& cost)
{
	int place = 0;

	for (int i = 0; i < k_material_count; i++)
	{
		if (m_cost[i] == 0 && i != k_gold)
			continue;
		assert(place < texts.size());
		texts[place]->set_color(t_pixel_24(0, 0, 0));
		texts[place]->set_text(format_string("%i", cost[i]));
		place++;
	}
}

DATA_AT(0x00ac18f0)
static t_external_string const k_text_recruit_creatures("recruit_creatures.recruit");
DATA_AT(0x00ac18d8)
static t_external_string const k_text_cost_per("cost_per.recruit"); // Dead in retail (never read)

VA(0x007fa510, 0x8eb)
void t_recruit_dialog::set_creature(t_creature_type type, int available, int cost)
{
	m_traits = &get_traits(type);
	m_maximum = available;
	m_available = m_maximum;
	m_cost = m_traits->cost;
	if (cost >= 0)
		m_cost[k_gold] = cost;
	m_creature_type = type;
	m_amount = 0;

	t_screen_point        position; // Dead in retail (never used)
	std::string           text;
	std::string           name = m_traits->plural_name;
	std::string::iterator letter;

	std::transform(name.begin(), name.begin() + 1, name.begin(), toupper);
	for (letter = name.begin(); letter != name.end(); letter++)
	{
		if (*letter == ' ' && letter + 1 != name.end())
			std::transform(letter + 1, letter + 2, letter + 1, toupper);
	}
	text = replace_keywords(k_text_recruit_creatures, "%creatures", name);
	m_title->set_text(text);
	m_model_window->set(type);
	m_available_text->set_text(format_string("%i", m_maximum));
	set_stats();
	set_ability_icons();

	int minimum = 1;
	int affordable = m_funds / m_cost;

	if (affordable < m_maximum)
		m_maximum = affordable;
	if (affordable < minimum)
		minimum = affordable;
	m_amount = m_maximum;
	m_recruit_text->set_text(format_string("%i", m_amount));

	t_window_list::iterator icon;
	int                     i;

	for (icon = m_cost_icons.begin(); icon != m_cost_icons.end(); icon++)
		(*icon)->close();
	m_cost_icons.clear();
	for (i = 0; i < m_cost_texts.size(); i++)
		m_cost_texts[i]->close();
	m_cost_texts.clear();
	add_cost_icons("individual_resource", m_cost_icons, m_cost_texts, "unit_cost");
	set_cost_windows(m_cost_texts, m_cost);
	for (icon = m_total_cost_icons.begin(); icon != m_total_cost_icons.end(); icon++)
		(*icon)->close();
	m_total_cost_icons.clear();
	for (i = 0; i < m_total_cost_texts.size(); i++)
		m_total_cost_texts[i]->close();
	m_total_cost_texts.clear();

	t_material_array total_cost = m_cost;

	total_cost *= m_amount;
	add_cost_icons("resource", m_total_cost_icons, m_total_cost_texts, "total_cost");
	set_cost_windows(m_total_cost_texts, total_cost);
	m_scrollbar->set_visible(m_amount > 0);
	if (m_amount > 0)
	{
		m_scrollbar->set_limits(minimum, m_maximum);
		m_scrollbar->set_position(m_maximum);
		m_scrollbar->set_page_size((m_maximum + 4) / 5);
	}
	m_purchase_button->enable(m_available > 0 && m_amount > 0);
}

VA(0x007fae00, 0x1c2)
void t_recruit_dialog::slider_change(t_scrollbar* scrollbar, int position)
{
	m_recruit_text->set_text(format_string("%i", position));

	t_material_array total_cost = m_cost;

	m_amount = position;
	total_cost *= m_amount;
	set_cost_windows(m_total_cost_texts, total_cost);
	m_purchase_button->enable(m_available > 0 && m_amount > 0);
}

VA(0x007fafd0, 0x1c)
void t_recruit_dialog::close_dialog()
{
	if (is_open())
		cancel_clicked(NULL);
}
