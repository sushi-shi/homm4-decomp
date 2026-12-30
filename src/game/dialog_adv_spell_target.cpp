#include "precompiled.h"

#include "dialog_adv_spell_target.h"

#include "bitmap_group_cache.h"
#include "button_cache.h"
#include "create_creature_button.h"
#include "creature_select_window.h"
#include "external_string.h"
#include "format_string.h"
#include "hero.h"
#include "interface_help.h"
#include "replace_keywords.h"
#include "spell_properties.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "toggle_button.h"

DATA_AT(0x00ab7fc0)
static t_bitmap_group_cache const k_healing_target_bitmaps("dialog.healing_target");
DATA_AT(0x00ab7fa8)
static t_external_string const k_text_cast_spell("cast_spell.misc");
DATA_AT(0x00ab7f90)
static t_external_string const k_text_current_health("current_health.misc");
DATA_AT(0x00ab7f78)
static t_external_string const k_text_current_spell_points("current_spell_points.misc");

// The heroes stand in two columns, each with a portrait, the name and what get_status_text() says
// of the hero. The dialog is as large as its windows need.
VA(0x0066aee0, 0x13f3)
void t_dialog_adv_spell_target::init(std::vector<t_hero*> const& heroes, t_spell spell)
{
	std::string    text;
	t_screen_rect  rect;
	t_screen_point origin;
	t_hero*        hero;
	t_button*      dialog_button;

	m_portrait_bitmaps = k_creature_select_bitmaps.get();
	m_bitmaps = k_healing_target_bitmaps.get();
	m_heroes = heroes;
	m_spell = spell;
	origin.x = get_left_border();
	origin.y = get_top_border();
	m_target = m_heroes.front();

	text = replace_keywords(k_text_cast_spell, "%spell_name", get_spell_name(spell), "%hero_name",
	                        m_target->get_name(false));
	rect = m_bitmaps->find("title")->get_rect() + origin;
	m_title_window = new t_text_window(get_font(rect.height()), rect, this, text, t_pixel_24(0, 0, 0));
	m_title_window->set_justification(k_justify_center);
	m_title_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	int                     bottom = origin.y;
	t_screen_point          display_origin = origin;
	t_screen_rect           portrait_rect;
	t_screen_rect           name_rect;
	t_screen_rect           status_rect;
	int                     line_height;
	int                     column_width;
	t_text_window*          text_window;
	t_toggle_button*        toggle_button;
	t_handler_1<t_button*>  handler;
	int                     column = 0;

	portrait_rect = m_bitmaps->find("portrait")->get_rect();
	name_rect = m_bitmaps->find("name")->get_rect();
	status_rect = m_bitmaps->find("health")->get_rect();
	line_height = m_bitmaps->find("next_line")->get_rect().top - portrait_rect.top;
	column_width = m_bitmaps->find("next_column")->get_rect().left - portrait_rect.left;

	for (int i = 0; i < m_heroes.size(); i++)
	{
		hero = m_heroes[i];
		toggle_button = new t_toggle_button(portrait_rect.top_left() + display_origin, this, true);
		create_creature_button(toggle_button, m_portrait_bitmaps.get(), hero->get_portrait(portrait_rect.height(), false), "",
		                       false, NULL);
		if (i == 0)
			toggle_button->set_pressed(true);
		handler = add_2nd_argument(bound_handler(*this, &t_dialog_adv_spell_target::select_hero), hero);
		toggle_button->set_click_handler(handler);
		m_buttons.add(toggle_button);

		text_window = new t_text_window(get_font(name_rect.height()), name_rect + display_origin, this,
		                                hero->get_name(false), t_pixel_24(0, 0, 0));
		text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
		text = get_status_text(hero);
		if (!text.empty())
		{
			text_window = new t_text_window(get_font(status_rect.height()), status_rect + display_origin, this, text,
			                                t_pixel_24(0, 0, 0));
			text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
		}
		if (display_origin.y > bottom)
			bottom = display_origin.y;
		if (column == 0)
			display_origin.x += column_width;
		else
		{
			display_origin.x = origin.x;
			display_origin.y += line_height;
		}
		column = 1 - column;
	}

	t_help_block const& help = get_help_block("shared");

	display_origin.x = origin.x;
	display_origin.y = bottom;
	rect = m_bitmaps->find("ok_button")->get_rect();
	dialog_button = new t_button(g_ok_button.get(), display_origin + rect.top_left(), this, "");
	set_help(dialog_button, help, "ok");
	add_close_button(dialog_button, k_result_ok);
	rect = m_bitmaps->find("cancel_button")->get_rect();
	dialog_button = new t_button(g_cancel_button.get(), display_origin + rect.top_left(), this, "");
	set_help(dialog_button, help, "cancel");
	add_close_button(dialog_button, k_result_cancel);

	t_window_list::iterator child = get_children_begin();

	rect = (*child)->get_screen_rect();
	child++;
	while (child != get_children_end())
	{
		rect = get_extent((*child)->get_screen_rect(), rect);
		child++;
	}
	rect = to_client(rect);
	rect.left = 0;
	rect.top = 0;
	rect.right += get_right_border();
	rect.bottom += get_bottom_border();
	rect += (get_parent()->get_client_rect().size() - rect.size()) / 2;
	t_window_background::init(rect);
}

VA(0x0066c2f0, 0x1e)
std::string t_dialog_adv_spell_target::get_status_text(t_hero const* hero) const
{
	return std::string();
}

VA(0x0066c310, 0x2b7)
void t_dialog_adv_spell_target::select_hero(t_button* button, t_hero* hero)
{
	if (button->is_pressed())
	{
		std::string text;

		m_target = hero;
		text = replace_keywords(k_text_cast_spell, "%spell_name", get_spell_name(m_spell), "%hero_name",
		                        m_target->get_name(false));
		m_title_window->set_text(text);
	}
}

VA(0x0066c5d0, 0x22)
void t_dialog_adv_spell_target::close_dialog()
{
	if (!is_open())
		return;
	m_modal_result = k_result_cancel;
	close();
}

VA(0x0066c600, 0x222)
std::string t_dialog_healing_target::get_status_text(t_hero const* hero) const
{
	return replace_keywords(k_text_current_health, "%current_hits",
	                        format_string("%i", hero->get_hit_points() - hero->get_wounds()), "%total_hits",
	                        format_string("%i", hero->get_hit_points()));
}

VA(0x0066c830, 0x214)
std::string t_dialog_mana_target::get_status_text(t_hero const* hero) const
{
	return replace_keywords(k_text_current_spell_points, "%spell_points", format_string("%i", hero->get_spell_points()),
	                        "%maximum_spell_points", format_string("%i", hero->get_maximum_spell_points()));
}
