#include "precompiled.h"

#include "dialog_mana_vortex.h"

#include "basic_dialog.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button_cache.h"
#include "creature_array.h"
#include "creature_array_window.h"
#include "external_string.h"
#include "format_string.h"
#include "hero.h"
#include "interface_help.h"
#include "key_event.h"
#include "keyword_replacer.h"
#include "standard_fonts.h"
#include "text_window.h"

#include "va.h"

#include <assert.h>
#include <limits>

static int const k_ring_row_height = 72;


t_bitmap_group_cache k_mana_vortex_bitmaps("dialog.mana_vortex");

VA(0x006c1ba0, 0xa9)
t_dialog_mana_vortex::t_dialog_mana_vortex(t_window* parent, t_adventure_frame* frame)
	: t_window(k_invisible, parent), t_adventure_frame_listener(frame)
{
}

VA(0x006c1d90, 0x1420)
void t_dialog_mana_vortex::init_dialog(t_creature_array* army, t_creature_array* second_army, std::string const& title,
                                       std::string const& text, std::string const& result_text)
{
	t_screen_point        origin(0, 0);
	t_screen_rect         rect;
	t_bitmap_layer const* layer;
	t_window*             window;
	t_text_window*        text_window;
	t_button*             button;

	m_bitmaps = k_mana_vortex_bitmaps.get();
	layer = m_bitmaps->find("background");
	window = new t_bitmap_layer_window(layer, origin, this, true);
	assert(army != 0);
	if (second_army != 0)
	{
		layer = m_bitmaps->find("double_ring_background");
		new t_bitmap_layer_window(layer, origin, this, true);

		t_screen_point position = m_bitmaps->find("hero_rings_double")->get_rect().top_left() + origin;

		t_screen_point second_position = position;

		second_position.y += k_ring_row_height;
		m_second_army_window = new t_creature_array_window(second_position, second_army, t_creature_array_window::k_layout_lower, 0,
		                                                   this, m_frame, true, true);
		m_second_army_window->set_select_handler(bound_handler(*this, &t_dialog_mana_vortex::hero_selection_change));
		m_second_army_window->set_allow_drags(false);
		m_army_window = new t_creature_array_window(position, army, t_creature_array_window::k_layout_upper, 0, this, m_frame,
		                                            true, true);
		m_army_window->set_select_handler(bound_handler(*this, &t_dialog_mana_vortex::hero_selection_change));
		m_army_window->set_allow_drags(false);
		m_second_army_window->link_selection(m_army_window);
	}
	else
	{
		layer = m_bitmaps->find("single_ring_background");
		new t_bitmap_layer_window(layer, origin, this, true);

		t_screen_point position = m_bitmaps->find("hero_rings_single")->get_rect().top_left() + origin;

		m_army_window = new t_creature_array_window(position, army, t_creature_array_window::k_layout_single, 0, this,
		                                            m_frame, true, true);
		m_army_window->set_select_handler(bound_handler(*this, &t_dialog_mana_vortex::hero_selection_change));
	}

	rect = m_bitmaps->find("title")->get_rect() + origin;
	text_window = new t_text_window(get_font(20), rect, this, title, t_pixel_24(0, 0, 0), false, false);
	text_window->set_center_horizontal(true);
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	m_text = text;
	rect = m_bitmaps->find("text")->get_rect() + origin;
	text_window = new t_text_window(get_font(16), rect, this, m_text, t_pixel_24(0, 0, 0), false, false);
	text_window->set_center_horizontal(true);
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	m_result_text = result_text;

	t_cached_ptr<t_bitmap_group> icons = k_stat_icons_82.get();

	rect = m_bitmaps->find("icon")->get_rect() + origin;
	layer = icons->find("spell_points");
	window = new t_bitmap_layer_window(layer, rect.top_left(), this, true);
	rect = m_bitmaps->find("icon_text")->get_rect() + origin;
	m_gain_window = new t_text_window(get_font(16), rect, this, "", t_pixel_24(0, 0, 0), false, false);
	m_gain_window->set_center_horizontal(true);
	m_gain_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	t_help_block const& help = get_help_block("shared");

	rect = m_bitmaps->find("ok_button")->get_rect();
	button = new t_button(g_ok_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_dialog_mana_vortex::close_click));
	set_help(button, help, "accept");
	button->add_hotkey(t_key_event(k_key_enter, 0));

	rect = m_bitmaps->find("cancel_button")->get_rect();
	button = new t_button(g_cancel_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_dialog_mana_vortex::cancel_click));
	set_help(button, help, "cancel");
	button->add_hotkey(t_key_event(k_key_escape, 0));

	t_screen_rect parent_rect = get_parent()->get_client_rect();

	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);

	// At first the hero who gains the most is selected.
	t_creature_array_window* best_window = 0;
	int                      best_slot;
	int                      best_gain = std::numeric_limits<int>::min();

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero* hero = (*army)[i].get_hero();

		if (hero != 0)
		{
			int gain = hero->get_maximum_spell_points() * 2 - hero->get_spell_points();

			if (gain > best_gain)
			{
				best_gain = gain;
				best_slot = i;
				best_window = m_army_window;
			}
		}
		if (second_army != 0)
		{
			t_hero* hero = (*second_army)[i].get_hero();

			if (hero != 0)
			{
				int gain = hero->get_maximum_spell_points() * 2 - hero->get_spell_points();

				if (gain > best_gain)
				{
					best_gain = gain;
					best_slot = i;
					best_window = m_second_army_window;
				}
			}
		}
	}
	assert(best_window != 0);
	if (best_window != 0)
		best_window->select_creature(best_slot);
}

VA(0x006c31b0, 0x167)
void t_dialog_mana_vortex::close_click(t_button* button)
{
	t_hero* hero = 0;
	int     slot = m_army_window->get_selected_slot();

	if (slot >= 0)
		hero = (*m_army_window->get_army())[slot].get_hero();
	if (m_second_army_window != 0 && hero == 0)
	{
		slot = m_second_army_window->get_selected_slot();
		if (slot >= 0)
			hero = (*m_second_army_window->get_army())[slot].get_hero();
	}
	if (hero == 0)
	{
		m_modal_result = 0;
		close(true);
		return;
	}

	t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(0);
	int                           maximum = hero->get_maximum_spell_points();
	int                           gain = maximum * 2 - hero->get_spell_points();

	assert(gain >= 0);


	hero->set_spell_points(maximum * 2);
	dialog->set_text(m_result_text, k_justify_center);
	dialog->add_ok_button();
	dialog->add_spell_points(gain);
	dialog->add_creature(*hero, false);
	dialog->open(false);
	dialog->run_modal(false);
	m_modal_result = 1;
	close(true);
}

void t_dialog_mana_vortex::cancel_click(t_button* button)
{
	m_modal_result = 0;
	close(true);
}

// Folded with t_dialog_choose_lord::close_dialog.
void t_dialog_mana_vortex::close_dialog()
{
	if (is_open())
		cancel_click(0);
}

DATA(0x00ab9390)
static t_external_string const k_text_gain("mana_vortex_dialog.icon_text");

VA(0x006c3430, 0x2c3)
void t_dialog_mana_vortex::hero_selection_change(t_creature_array_window* window, int slot)
{
	if (slot < 0)
	{
		m_gain_window->set_text("");
		return;
	}

	t_creature_array* army = window->get_army();
	t_hero*           hero = (*army)[slot].get_hero();

	if (hero == 0)
	{
		m_gain_window->set_text("");
		return;
	}

	int gain = hero->get_maximum_spell_points() * 2 - hero->get_spell_points();

	if (gain < 0)
		gain = 0;

	std::string number = format_string("%d", gain);

	m_gain_window->set_text(replace_keywords(k_text_gain, "%gain", number));
}
