#include "precompiled.h"
#include "hire_hero_dialog.h"
#include "adventure_map.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "blacksmith_window.h"
#include "button_cache.h"
#include "enum_operators.h"
#include "external_string.h"
#include "format_string.h"
#include "handler.h"
#include "hero_class_properties.h"
#include "hero_portrait.h"
#include "interface_help.h"
#include "material_names.h"
#include "portrait_size.h"
// FLAGGED FOR CLEANUP (accepted for 100%): nothing uses these names. With them the type
// information and the adjustors of this file stand in the original's order.
typedef int q_1_name;
#include "random.h"
#include "scrollbar.h"
#include "skill_icon.h"
#include "standard_fonts.h"
#include "text_edit_window.h"
#include "toggle_button.h"
// FLAGGED FOR CLEANUP (accepted for 100%): nothing uses these names. With them the type
// information and the adjustors of this file stand in the original's order.
extern int q_2_name, q_3_name, q_4_name, q_5_name, q_6_name, q_7_name, q_8_name, q_9_name, q_10_name, q_11_name,
    q_12_name, q_13_name;
#include "town_properties.h"

DATA_AT(0x00abdc80)
static t_bitmap_group_cache    k_hire_hero_bitmaps("dialog.hire_hero");
DATA_AT(0x00abdc68)
static t_external_string const k_text_title("tavern.misc");
DATA_AT(0x00abdc50)
static t_external_string const k_text_male("tavern_male.text");
DATA_AT(0x00abdc38)
static t_external_string const k_text_female("tavern_female.text");

VA(0x00743f40, 0x22e8)
t_hire_hero_dialog::t_hire_hero_dialog(int const* costs, int gold, t_adventure_map const& map, t_window* parent,
                                       t_adventure_frame* frame)
	: t_dialog_box(parent), t_adventure_frame_listener(frame), m_map(map)
{
	t_help_block const& help = get_help_block("tavern");
	int                 i;

	for (i = 0; i < k_hero_class_basic_count; i++)
		m_hero_data[i].cost = costs[i];
	m_gold = gold;
	m_bitmaps = k_hire_hero_bitmaps.get();

	t_bitmap_layer* layer = m_bitmaps->find("background");
	t_window*       window; // the parent keeps each of them

	window = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);

	t_screen_rect rect;

	rect = m_bitmaps->find("selected_portrait")->get_rect();
	m_portrait = new t_bitmap_layer_window(0, rect.top_left(), this);
	rect = m_bitmaps->find("scrollbar")->get_rect();
	m_scrollbar = new t_scrollbar(rect.top_left(), rect.height(), this, 0, 0, true);
	m_scrollbar->set_handler(bound_handler(*this, &t_hire_hero_dialog::portrait_change));
	rect = m_bitmaps->find("male_checkbox")->get_rect();
	m_male_button = new t_toggle_button(g_checkbox.get(), rect.top_left(), this, true, "");
	m_male_button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_hire_hero_dialog::sex_selected), true));
	m_sex_buttons.add(m_male_button);

	t_text_window* text_window;

	rect = m_bitmaps->find("male_text")->get_rect();
	text_window = new t_text_window(get_font(18), rect, this, k_text_male, t_pixel_24(0, 0, 0));
	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	rect = m_bitmaps->find("female_checkbox")->get_rect();
	m_female_button = new t_toggle_button(g_checkbox.get(), rect.top_left(), this, true, "");
	m_female_button->set_click_handler(
		add_2nd_argument(bound_handler(*this, &t_hire_hero_dialog::sex_selected), false));
	m_sex_buttons.add(m_female_button);
	rect = m_bitmaps->find("female_text")->get_rect();
	text_window = new t_text_window(get_font(18), rect, this, k_text_female, t_pixel_24(0, 0, 0));
	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));

	t_handler_1<t_text_edit_window*> handler;

	rect = m_bitmaps->find("hero_name")->get_rect();
	m_name_window = new t_text_edit_window(get_font(rect.height()), rect, this, "", t_pixel_24(0, 0, 0));
	handler = bound_handler(*this, &t_hire_hero_dialog::name_change);
	m_name_window->set_end_edit_handler(handler);
	m_name_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	m_name_window->set_center_horizontal();
	rect = m_bitmaps->find("hero_class")->get_rect();
	m_class_window = new t_text_window(get_font(18), rect, this, "", t_pixel_24(0, 0, 0));
	m_class_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	m_class_window->set_center_horizontal();
	rect = m_bitmaps->find("title")->get_rect();
	text_window = new t_text_window(get_font(rect.height()), rect, this, k_text_title, t_pixel_24(0, 0, 0));
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();

	std::string name;

	for (i = 0; i < k_skill_count; i++)
	{
		name = format_string("skill_%i", i + 1);
		rect = m_bitmaps->find(name)->get_rect();
		m_skill_icons[i] = new t_skill_icon(t_skill(), rect, this);
		m_skill_icons[i]->set_visible(false);
	}
	rect = m_bitmaps->find("biography")->get_rect();
	m_biography_window = new t_text_window(get_font(20), rect, this, "", t_pixel_24(0, 0, 0));
	m_biography_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	layer = m_bitmaps->find("gold");

	t_bitmap_layer_window* gold_window = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);

	gold_window->set_help_balloon_text(k_material_name[k_gold]);
	rect = m_bitmaps->find("gold_number")->get_rect();
	m_cost_window =
		new t_text_window(get_font(rect.height()), rect, this, "2000", t_pixel_24(0, 0, 0));
	m_cost_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	m_cost_window->set_center_horizontal();
	layer = m_bitmaps->find("buy_button");
	m_buy_button = new t_button(k_buy_button.get(), layer->get_rect().top_left(), this, "");
	add_close_button(m_buy_button, 1);
	set_help(m_buy_button, help, "purchase");
	m_buy_button->add_hotkey(t_key_event(k_hotkey_buy.c_str()[0]));
	layer = m_bitmaps->find("ok_button");

	t_button* button = new t_button(k_close_button.get(), layer->get_rect().top_left(), this, "");

	add_close_button(button, 0);
	set_help(button, help, "cancel"); // Retail bug: the table has only a row "ok", so the button has no help
	button->add_hotkey(t_key_event(k_key_escape));
	layer = m_bitmaps->find("might_highlight");
	m_highlight_offset = m_bitmaps->find("knight_portrait")->get_rect().top_left() - layer->get_rect().top_left();
	m_might_highlight = new t_bitmap_layer_window(layer, -layer->get_rect().top_left(), this);
	m_might_highlight->set_visible(false);
	layer = m_bitmaps->find("magic_highlight");
	m_magic_highlight = new t_bitmap_layer_window(layer, -layer->get_rect().top_left(), this);
	m_magic_highlight->set_visible(false);
	create_class_buttons();
	layer = m_bitmaps->find("foreground");
	window = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);
	layer = m_bitmaps->find("selected_ring");
	window = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);
	layer = m_bitmaps->find("skill_frame");
	window = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);
	m_might_highlight->move_to_front();
	m_magic_highlight->move_to_front();

	t_screen_rect window_rect = m_bitmaps->get_rect();

	window_rect += t_screen_point((parent->get_width() - window_rect.width()) / 2,
	                              (parent->get_height() - window_rect.height()) / 2);
	init(window_rect);
}

VA(0x007465f0, 0x18)
void t_hire_hero_dialog::close_dialog()
{
	if (is_open())
		close();
}

VA(0x00746610, 0x7bc)
void t_hire_hero_dialog::create_class_buttons()
{
	t_screen_rect               rect;
	std::vector<t_default_hero> men;
	std::vector<t_default_hero> women;
	std::vector<t_hero_class>   cheapest_classes;
	int                         lowest_cost = 0x7fff;
	t_hero_class                hero_class;

	for (hero_class = k_hero_class_knight; hero_class < k_hero_class_basic_count; enum_incr(hero_class))
	{
		t_hero_data& data = m_hero_data[hero_class];

		if (data.cost == 0)
			continue;
		men = m_map.get_unused_heroes(hero_class, true);
		women = m_map.get_unused_heroes(hero_class, false);
		data.is_male = men.size() > women.size() || (men.size() == women.size() && random(0, 1) == 0);
		if (data.is_male)
			data.heroes.swap(men);
		else
			data.heroes.swap(women);
		data.selected = random(data.heroes.size());
		data.portrait = get_hero_portrait(data.heroes[data.selected].portrait_id, k_small_portrait_size);
		rect = m_bitmaps->find(get_keyword(hero_class) + "_portrait")->get_rect();

		t_button* button = new t_button(rect.top_left(), this);

		data.window = new t_bitmap_layer_window(data.portrait, t_screen_point(0, 0), button, false);
		button->set_released_image(data.window);
		button->set_help_balloon_text(get_class_name(hero_class));
		button->set_click_handler(
			add_2nd_argument(bound_handler(*this, &t_hire_hero_dialog::class_selected), hero_class));
		if (data.cost < lowest_cost)
		{
			cheapest_classes.clear();
			lowest_cost = data.cost;
		}
		if (data.cost <= lowest_cost)
			cheapest_classes.push_back(hero_class);
	}
	class_selected(0, cheapest_classes[random(cheapest_classes.size())]);
}

VA(0x00746dd0, 0x383)
void t_hire_hero_dialog::class_selected(t_button* button, t_hero_class hero_class)
{
	t_hero_data& data = m_hero_data[hero_class];
	std::string  text;

	text = format_string("%s  %s", get_class_name(hero_class).c_str(),
	                     get_alignment_name(get_alignment(hero_class)).c_str());
	m_hero.hero_class = hero_class;
	m_hero.is_male = data.is_male;
	m_class_window->set_text(text.c_str());
	m_male_button->set_pressed(data.is_male);
	m_female_button->set_pressed(!data.is_male);
	m_cost_window->set_text(format_string("%i", data.cost));
	m_buy_button->enable(m_gold >= data.cost);

	t_screen_rect rect = m_bitmaps->find(get_keyword(hero_class) + "_portrait")->get_rect();

	if (is_spellcaster(hero_class))
	{
		m_magic_highlight->move(rect.top_left() - m_highlight_offset);
		m_magic_highlight->set_visible(true);
		m_might_highlight->set_visible(false);
	}
	else
	{
		m_might_highlight->move(rect.top_left() - m_highlight_offset);
		m_might_highlight->set_visible(true);
		m_magic_highlight->set_visible(false);
	}
	change_portrait();

	std::vector<t_skill> const& skills = get_starting_skills(hero_class);
	int                         i;

	for (i = 0; i < skills.size(); i++)
	{
		m_skill_icons[i]->set_skill(skills[i]);
		m_skill_icons[i]->set_visible(true);
	}
	while (i < k_skill_count)
	{
		m_skill_icons[i]->set_visible(false);
		i++;
	}
}

VA(0x00747160, 0x2c2)
void t_hire_hero_dialog::change_portrait()
{
	t_hero_data& data = m_hero_data[m_hero.hero_class];

	m_hero = data.heroes[data.selected];

	t_cached_ptr<t_bitmap_layer> small_portrait;
	t_cached_ptr<t_bitmap_layer> large_portrait;

	small_portrait = get_hero_portrait(m_hero.portrait_id, k_small_portrait_size);
	large_portrait = get_hero_portrait(m_hero.portrait_id, k_large_portrait_size);
	data.window->set_bitmap(small_portrait, false);
	m_portrait->set_bitmap(large_portrait, false);
	data.portrait = small_portrait;
	m_name_window->set_text(m_hero.name);
	m_biography_window->set_text(m_hero.biography);

	int position = data.selected; // the limits move the scrollbar, which selects another hero

	m_scrollbar->set_limits(0, data.heroes.size() - 1);
	m_scrollbar->set_position(position);
}

VA(0x00747430, 0x2d2)
void t_hire_hero_dialog::name_change(t_text_edit_window* window)
{
	std::string old_name = m_hero.name;
	std::string biography = m_hero.biography;

	if (window->get_text().empty())
		return;
	m_hero.name = window->get_text();
	m_hero.biography = "";
	while (!biography.empty())
	{
		int position = biography.find(old_name);

		if (position == std::string::npos)
		{
			m_hero.biography += biography;
			break;
		}
		if (position > 0)
		{
			m_hero.biography += biography.substr(0, position);
			biography.erase(0, position);
		}
		m_hero.biography += m_hero.name;
		biography.erase(0, old_name.size());
	}
	m_biography_window->set_text(m_hero.biography);
}

VA(0x00747710, 0xd)
void t_hire_hero_dialog::on_close()
{
	name_change(m_name_window);
}

VA(0x00747720, 0x28)
void t_hire_hero_dialog::portrait_change(t_scrollbar* scrollbar, int position)
{
	t_hero_data& data = m_hero_data[m_hero.hero_class];

	if (data.selected == position)
		return;
	data.selected = position;
	change_portrait();
}

VA(0x00747750, 0x26a)
void t_hire_hero_dialog::sex_selected(t_button* button, bool is_male)
{
	if (!button->is_pressed())
		return;
	if (m_hero.is_male == is_male)
		return;

	t_hero_data& data = m_hero_data[m_hero.hero_class];

	m_hero.is_male = is_male;
	data.is_male = m_hero.is_male;
	data.heroes = m_map.get_unused_heroes(m_hero.hero_class, data.is_male);
	data.selected = random(data.heroes.size());
	change_portrait();
}
