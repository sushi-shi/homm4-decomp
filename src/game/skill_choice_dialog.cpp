#include "precompiled.h"

#include "skill_choice_dialog.h"

#include <string>

#include "adventure_map.h"
#include "adventure_sounds.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_cache_window.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "enum_operators.h"
#include "external_string.h"
#include "font.h"
#include "format_string.h"
#include "get_artifact_damage_modifier.h"
#include "handler.h"
#include "hero.h"
#include "hero_class_properties.h"
#include "interface_help.h"
#include "network_manager.h"
#include "network_message.h"
#include "replace_keywords.h"
#include "skill_button.h"
#include "skill_icon.h"
#include "skill_properties.h"
#include "sound.h"
#include "sound_configurations.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "toggle_button.h"

#include "debug_message.h"

DATA_AT(0x00ac3d78)
static t_bitmap_group_cache k_skill_choice_bitmaps("dialog.choose_skill");
DATA_AT(0x00ac3d60)
static t_external_string const k_text_choose_skill("skill_choice_choose_skill.misc");
DATA_AT(0x00ac3d48)
static t_external_string const k_text_new_class("skill_choice_new_class.misc");

VA(0x0084e780, 0x22e6)
t_skill_choice_dialog::t_skill_choice_dialog(t_hero& hero, t_window* parent, t_adventure_map const& map)
	: t_window(k_invisible, parent), m_hero(&hero)
{
	t_bitmap_layer const* layer;
	t_screen_rect         rect;
	t_screen_point        offset(0, 0);
	t_window*             background;
	t_window*             window;
	t_text_window*        text_window;
	int                   i;
	int                   j;

	get_dialog_sound(k_dialog_sound_level_up)->play(get_sound_volume());
	m_bitmaps = k_skill_choice_bitmaps.get();
	m_choices = hero.get_skill_choices(map);

	layer = m_bitmaps->find("top");
	window = new t_bitmap_layer_window(layer, offset, this);
	layer = m_bitmaps->find("left");
	window = new t_bitmap_layer_window(layer, offset, this);
	layer = m_bitmaps->find("bottom");
	window = new t_bitmap_layer_window(layer, offset, this);
	layer = m_bitmaps->find("right");
	window = new t_bitmap_layer_window(layer, offset, this);
	// The background holds everything else.
	layer = m_bitmaps->find("background");
	background = new t_bitmap_layer_window(layer, offset, this);
	offset = -layer->get_rect().top_left();

	layer = m_bitmaps->find("hero_portrait");
	rect = layer->get_rect() + offset;
	window =
		new t_bitmap_layer_cache_window(hero.get_portrait(rect.height(), false), rect.top_left(), background, false);
	window->set_help_balloon_text(hero.get_name(false));
	layer = m_bitmaps->find("portrait_frame");
	window = new t_bitmap_layer_window(layer, offset, background);

	rect = m_bitmaps->find("hero_name")->get_rect() + offset;
	text_window = new t_text_window(get_font(rect.height()), rect, background, hero.get_name(false),
	                                t_pixel_24(0, 0, 0));
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();

	rect = m_bitmaps->find("dialog_text")->get_rect() + offset;
	text_window = new t_text_window(get_font(rect.height()), rect, background, k_text_choose_skill,
	                                t_pixel_24(0, 0, 0));
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();

	rect = m_bitmaps->find("new_level_text")->get_rect() + offset;
	m_level_window =
		new t_text_window(get_font(rect.height() / 2), rect, background, "", t_pixel_24(0, 0, 0));
	m_level_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	m_level_window->set_center_horizontal();

	t_help_block const& help = get_help_block("shared");

	layer = m_bitmaps->find("damage_icon");
	window = new t_bitmap_layer_window(layer, offset, background);
	set_help(window, help, "damage");

	int font_size = 20;

	rect = m_bitmaps->find("damage_text")->get_rect() + offset;
	m_damage_window = new t_text_window(get_font(font_size), rect, background, "", t_pixel_24(0, 0, 0));
	m_damage_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	m_damage_window->set_center_horizontal();
	m_damage_window->set_center_vertical();

	layer = m_bitmaps->find("hit_point_icon");
	window = new t_bitmap_layer_window(layer, offset, background);
	set_help(window, help, "hit_points");
	rect = m_bitmaps->find("hit_point_text")->get_rect() + offset;
	m_hit_points_window = new t_text_window(get_font(font_size), rect, background, "", t_pixel_24(0, 0, 0));
	m_hit_points_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	m_hit_points_window->set_center_horizontal();
	m_hit_points_window->set_center_vertical();

	// The skills that the hero has.
	int column_x[k_column_count];
	int row_y[k_row_count];

	rect = m_bitmaps->find("skill_1")->get_rect() + offset;
	row_y[0] = rect.top;
	for (i = 0; i < k_column_count; i++)
		column_x[i] = m_bitmaps->find(format_string("skill_%i", i + 1))->get_rect().left + offset.x;
	for (i = 1; i < k_row_count; i++)
		row_y[i] = m_bitmaps->find(format_string("row_%i", i + 1))->get_rect().top + offset.y;
	for (i = 0; i < k_row_count; i++)
	{
		for (j = 0; j < k_column_count; j++)
		{
			rect += t_screen_point(column_x[j], row_y[i]) - rect.top_left();
			m_icons[i][j] = new t_skill_icon(rect, background);
		}
	}
	layer = m_bitmaps->find("current_skills_frame");
	window = new t_bitmap_layer_window(layer, offset, background);
	layer = m_bitmaps->find("skill_location_highlight");
	m_highlight = new t_bitmap_layer_window(layer, offset, background);

	// The skills to choose from.
	std::string            frame_name;
	t_handler_1<t_button*> handler;
	t_toggle_button*       toggle_button;
	t_screen_point         frame_offset;
	t_screen_rect          text_rect;

	layer = m_bitmaps->find("text_scroll");
	frame_offset = -m_bitmaps->find("frame_1_of_3")->get_rect().top_left();
	text_rect = m_bitmaps->find("skill_text")->get_rect() + frame_offset;
	m_skill_frames = k_skill_frames.get();
	for (int index = 0; index < m_choices.size(); index++)
	{
		frame_name = format_string("frame_%i_of_%i", index + 1, m_choices.size());
		rect = m_bitmaps->find(frame_name)->get_rect() + offset;
		window = new t_bitmap_layer_window(layer, rect.top_left() + frame_offset, background);
		text_window = new t_text_window(get_font(text_rect.height() / 2), text_rect + rect.top_left(), background,
		                                get_name(m_choices[index]), t_pixel_24(0, 0, 0));
		text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
		text_window->set_center_horizontal();
		text_window->set_center_vertical();
		toggle_button = new t_toggle_button(rect.top_left(), background, true);
		create_skill_button(toggle_button, m_choices[index], m_skill_frames, false);
		handler = add_2nd_argument(bound_handler(*this, &t_skill_choice_dialog::choose_skill), index);
		toggle_button->set_click_handler(handler);
		m_buttons.add(toggle_button);
	}
	m_buttons.select(0);
	if (m_choices.empty())
		set_skill(t_skill(k_skill_none, k_mastery_none));

	t_button* button;

	rect = m_bitmaps->find("ok_button")->get_rect();
	button = new t_button(g_ok_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_skill_choice_dialog::close_click));
	set_help(button, help, "accept");
	button->add_hotkey(t_key_event(k_key_enter));

	t_screen_rect parent_client_rect = get_parent()->get_client_rect();

	rect = m_bitmaps->get_rect();
	rect += t_screen_point(parent_client_rect.width() - rect.width(), parent_client_rect.height() - rect.height()) / 2;
	init(rect);
}

void t_skill_choice_dialog::close_click(t_button* button)
{
	close();
}

// Shows the skills in rows, one for each primary skill in the order in which they come.
VA(0x00850be0, 0x36d)
void t_skill_choice_dialog::set_skill_icons(t_skill_mastery const* skills)
{
	int          column_counts[k_row_count];
	int          rows[k_primary_skill_count];
	int          row_count;
	int          row;
	int          column;
	t_skill_type skill;

	memset(column_counts, 0, sizeof(column_counts));
	for (skill = static_cast<t_skill_type>(0); skill < k_primary_skill_count; enum_incr(skill))
		rows[skill] = -1;
	row_count = 0;
	for (skill = static_cast<t_skill_type>(0); skill < k_skill_type_count; enum_incr(skill))
	{
		t_skill_mastery mastery = skills[skill];

		if (mastery == k_mastery_none)
			continue;

		t_skill_type primary = get_primary_skill(skill);

		if (rows[primary] == -1)
		{
			if (row_count == k_row_count)
				continue;
			rows[primary] = row_count;
			column_counts[row_count++] = 0;
		}
		row = rows[primary];
		column = column_counts[row]++;
		if (column >= k_column_count)
			continue;

		t_skill_icon* icon = m_icons[row][column];

		icon->set_skill(t_skill(skill, mastery));
		icon->set_visible(true);
		if (skill == m_choice.type)
		{
			t_screen_point point = icon->get_screen_rect().top_left();

			point = icon->to_parent(point);
			point += m_bitmaps->find("skill_location_highlight")->get_rect().top_left();
			point -= m_bitmaps->find("skill_1")->get_rect().top_left();
			m_highlight->move(point);
		}
	}
	for (row = 0; row < k_row_count; row++)
	{
		for (column = column_counts[row]; column < k_column_count; column++)
			m_icons[row][column]->set_visible(false);
	}
}

VA(0x00850f50, 0x60c)
void t_skill_choice_dialog::set_skill(t_skill const& skill)
{
	t_skill_mastery      current_skills[k_skill_type_count];
	std::vector<t_skill> skills;
	t_skill_type         type;

	m_choice = skill;
	for (type = static_cast<t_skill_type>(0); type < k_skill_type_count; enum_incr(type))
		current_skills[type] = m_hero->get_skill(type);
	if (skill.type == k_skill_none)
		m_highlight->set_visible(false);
	else
		current_skills[skill.type] = skill.mastery;
	for (type = static_cast<t_skill_type>(0); type < k_skill_type_count; enum_incr(type))
	{
		if (current_skills[type] > k_mastery_none)
			skills.push_back(t_skill(type, current_skills[type]));
	}

	t_hero_class hero_class = m_hero->get_class();
	t_hero_class new_class = get_best_class(skills);

	if (new_class != hero_class && new_class >= k_hero_class_basic_count)
	{
		int weight = get_class_weight(hero_class, skills);
		int new_weight = get_class_weight(new_class, skills);

		if (new_weight > weight)
			hero_class = new_class;
	}

	std::string text;
	int         level = m_hero->get_level() + 1;

	text = k_text_new_class;
	text = replace_keywords(text, "%hero_name", m_hero->get_name(false), "%level",
	                        format_string("%i", m_hero->get_level() + 1), "%hero_class", get_class_name(hero_class));
	m_level_window->set_text(text);
	text = get_class_description(hero_class);
	text = replace_keywords(text, m_hero);
	m_level_window->set_right_click_text(text);

	int font_height = 20;
	int damage = get_artifact_damage(*m_hero, false);
	int low = m_hero->get_damage_low(level) + damage;
	int high = m_hero->get_damage_high(level) + damage;

	text = format_string("%i-%i", low, high);
	// Evidence: the debug build compares a number with a small one here and sets font_height again.
	// That it is the high damage is chosen, not proven.
	if (high > 99)
		font_height = 20; // Dead in retail (redundant)
	m_damage_window->set_font(get_font(font_height));
	m_damage_window->set_text(text);

	int hit_points = m_hero->get_hit_points(level);

	text = format_string("%i", hit_points);
	m_hit_points_window->set_text(text);
	set_skill_icons(current_skills);
}

VA(0x00851560, 0x24)
void t_skill_choice_dialog::choose_skill(t_button* button, int index)
{
	if (button->is_pressed())
		set_skill(m_choices[index]);
}

// Another computer asks for the choice: its hero is in the message.
//
// Retail bug: the window works with a copy of the hero, and only the choice goes back. That Combat
// was among the skills is forgotten with the copy, so it is offered again at the next level.
VA(0x00851590, 0x282)
void receive_skill_choice(t_network_message* message, t_window* parent, t_adventure_map* map)
{
	try
	{
		t_counted_ptr<t_hero> hero = new t_hero;
		t_skill               choice;

		if (hero->read(*message))
		{
			t_counted_ptr<t_skill_choice_dialog> dialog;

			dialog = new t_skill_choice_dialog(*hero, parent, *map);
			dialog->run_modal();
			choice = dialog->get_choice();
		}

		t_counted_ptr<t_network_message> answer = new t_network_message(k_message_skill_chosen);

		if (!write(*answer, choice))
			return;
		if (!get_network_manager()->send(message->get_sender_id(), answer))
			return;
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
	}
}
