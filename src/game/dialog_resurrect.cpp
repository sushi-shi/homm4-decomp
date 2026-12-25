#include "precompiled.h"

#include "dialog_resurrect.h"

#include "basic_dialog.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "blacksmith_window.h"
#include "button_cache.h"
#include "creature_select_window.h"
#include "external_string.h"
#include "format_string.h"
#include "hero.h"
#include "interface_help.h"
#include "key_event.h"
#include "material_icons.h"
#include "player.h"
#include "standard_fonts.h"
#include "text_window.h"

#include "va.h"

// The dialog in which a player pays for the return of dead heroes.
//
// Dead in retail (never called): nothing opens the dialog, so the linker has dropped its functions. Only what it makes at
// the start of the program is left.
//
// Evidence: the build of October 2002 has the class with these four functions; their sizes and the distances of all calls are
// those of the bodies here. The Mac program still has the names of the layers in the order of the constructor, with the "%i"
// of selection_change in front. The names of the members and locals are guesses.

DATA(0x00ab9c50)
static t_bitmap_group_cache k_bitmaps("dialog.resurrect");

DATA(0x00ab9c38)
static t_external_string const k_text_instructions("resurrect_instructions.misc");

t_dialog_resurrect::t_dialog_resurrect(t_window* parent, std::vector<t_hero*>& heroes, t_player* player)
	: t_window(k_invisible, parent)
{
	t_screen_rect rect;

	m_player = player;
	m_bitmaps = k_bitmaps.get();
	m_materials = k_large_material_bitmaps.get();
	rect = m_bitmaps->get_rect();
	rect += (parent->get_client_rect().size() - rect.size()) / 2;
	init(rect);

	t_screen_point        origin(0, 0);
	t_bitmap_layer const* layer;
	t_window*             background;
	t_window*             window; // the parent keeps each of them
	t_text_window*        text_window;
	t_button*             button;

	layer = m_bitmaps->find("top");
	window = new t_bitmap_layer_window(layer, origin, this, true);
	layer = m_bitmaps->find("left");
	window = new t_bitmap_layer_window(layer, origin, this, true);
	layer = m_bitmaps->find("right");
	window = new t_bitmap_layer_window(layer, origin, this, true);
	layer = m_bitmaps->find("bottom");
	window = new t_bitmap_layer_window(layer, origin, this, true);
	layer = m_bitmaps->find("background");
	background = new t_bitmap_layer_window(layer, origin, this, true);
	origin = layer->get_rect().top_left();

	rect = m_bitmaps->find("text_dialog")->get_rect() - origin;
	text_window = new t_text_window(get_font(20), rect, background, k_text_instructions, t_pixel_24(0, 0, 0), false, false);
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text_window->set_justification(k_justify_center);
	text_window->set_center_vertical(true);

	t_handler_1<t_button*> handler;

	rect = m_bitmaps->find("close_button")->get_rect() - origin;
	handler = bound_handler(*this, &t_dialog_resurrect::close_clicked);
	button = new t_button(g_ok_button.get(), rect.top_left(), background, "");
	button->set_click_handler(handler);
	button->add_hotkey(t_key_event(k_key_escape, 0));

	rect = m_bitmaps->find("purchase_icon")->get_rect() - origin;
	handler = bound_handler(*this, &t_dialog_resurrect::buy_clicked);
	m_buy_button = new t_button(k_buy_button.get(), rect.top_left(), background, "");
	m_buy_button->set_click_handler(handler);
	m_buy_button->add_hotkey(t_key_event(k_hotkey_buy.c_str()[0], 0));

	rect = m_bitmaps->find("gold_icon")->get_rect() - origin;
	layer = m_materials->find("gold");
	window = new t_bitmap_layer_window(layer, rect.top_left(), background, true);

	rect = m_bitmaps->find("text_gold")->get_rect() - origin;
	m_price_window = new t_text_window(get_font(rect.height()), rect, background, "", t_pixel_24(0, 0, 0), false, false);
	m_price_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	m_price_window->set_justification(k_justify_center);

	t_screen_point position;

	m_price = 0;
	position = m_bitmaps->find("hero_portraits")->get_rect().top_left() - origin;
	m_hero_window = new t_creature_select_window(position, false, background);
	for (int i = 0; i < heroes.size(); i++)
	{
		m_hero_window->add(heroes[i], false, false);
		m_hero_window->set_help_text(i, heroes[i]->get_name(false, -1));
	}
	m_hero_window->set_handler(bound_handler(*this, &t_dialog_resurrect::selection_change));
	m_hero_window->select_all();
}

void t_dialog_resurrect::buy_clicked(t_button* button)
{
	m_player->spend(k_gold, m_price);
	for (int i = 0; i < m_hero_window->get_count(); i++)
	{
		if (!m_hero_window->is_selected(i))
			continue;

		t_hero* hero = m_hero_window->get_creature(i)->get_hero();

		hero->set_dead(false);
		hero->set_wounds(0);
	}
	close(true);
}

void t_dialog_resurrect::close_clicked(t_button* button)
{
	close(true);
}

void t_dialog_resurrect::selection_change(t_creature_select_window* window, t_creature_stack* creature)
{
	m_price = 0;
	for (int i = 0; i < m_hero_window->get_count(); i++)
	{
		if (!m_hero_window->is_selected(i))
			continue;

		t_hero* hero = m_hero_window->get_creature(i)->get_hero();

		m_price += hero->get_resurrection_cost();
	}
	m_price_window->set_text(format_string("%i", m_price));
	if (m_price > m_player->get_funds()[k_gold] || m_price == 0)
		m_buy_button->enable(false);
	else
		m_buy_button->enable(true);
}
