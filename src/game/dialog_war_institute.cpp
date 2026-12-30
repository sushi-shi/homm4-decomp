#include "precompiled.h"

#include <algorithm>

#include "adventure_frame.h"
#include "army.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "blacksmith_window.h"
#include "button_cache.h"
#include "creature_select_window.h"
// Chosen for the match, not proven: the place of this line among the others.
#include "dialog_war_institute.h"
#include "external_string.h"
#include "format_string.h"
#include "hero.h"
#include "interface_help.h"
#include "key_event.h"
#include "player.h"
#include "single_use_object.h"
#include "standard_fonts.h"
#include "text_window.h"

static int const k_cost = 2000;

DATA_AT(0x00aba3c8)
static t_bitmap_group_cache const k_bitmaps("dialog.war_institute");
DATA_AT(0x00aba3c0)
static t_bitmap_group_cache const k_material_icons("icons.materials.64");

VA(0x00703050, 0xc3)
t_dialog_war_institute::t_dialog_war_institute(t_adventure_frame* frame)
	: t_window(k_invisible, frame), t_adventure_frame_listener(frame)
{
}

VA(0x00703260, 0x15e0)
void t_dialog_war_institute::init_dialog(std::vector<t_hero*> const& heroes, std::vector<t_hero*> const& accepted_heroes,
                                         t_single_use_object const& object, t_army* army)
{
	t_screen_rect                rect;
	t_screen_point               origin(0, 0);
	t_screen_point               position;
	t_bitmap_layer const*        layer;
	t_window*                    background;
	t_window*                    window; // the parent keeps each of them
	t_text_window*               text_window;
	t_button*                    button;
	// Chosen for the match, not proven: the debug build has 4 bytes in its frame here that nothing
	// reads; the name is ours.
	int                          count;
	std::vector<t_hero*>         rejected_heroes; // Dead in retail (never used)
	t_cached_ptr<t_bitmap_group> materials = k_material_icons.get();
	t_help_block const&          help = get_help_block("shared");

	m_player = army->get_owner();
	m_object = &object;
	m_cost = 0;
	m_gold = m_player->get_funds()[k_gold];
	m_bitmaps = k_bitmaps.get();

	layer = m_bitmaps->find("top");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("left");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("bottom");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("right");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("background");
	background = new t_bitmap_layer_window(layer, origin, this);
	origin = -layer->get_rect().top_left();

	layer = materials->find("gold");
	rect = m_bitmaps->find("gold_icon")->get_rect() + origin;
	position = rect.top_left() + origin; // the origin is in rect already, but it is 0, 0
	position.x += abs(rect.width() / 2 - layer->get_width() / 2);
	window = new t_bitmap_layer_window(layer, position, background);

	std::string text;

	text = m_object->get_text("name");
	rect = m_bitmaps->find("text_title")->get_rect();
	text_window = new t_text_window(get_font(22), rect, this, text, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text = m_object->get_text("initial");
	rect = m_bitmaps->find("text_dialog")->get_rect() + origin;
	text_window = new t_text_window(get_font(18), rect, background, text, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	position = m_bitmaps->find("hero_portraits")->get_rect().top_left() + origin;
	m_hero_window = new t_creature_select_window(position, false, background);
	for (int i = 0; i < heroes.size(); i++)
	{
		m_hero_window->add(heroes[i], false, false);
		if (std::find(accepted_heroes.begin(), accepted_heroes.end(), heroes[i]) == accepted_heroes.end())
		{
			m_hero_window->enable(i, false);
			m_hero_window->set_help_text(i, m_object->get_text("help.rejected"));
		}
		else
		{
			m_hero_window->set_help_text(i, heroes[i]->get_name(false));
			m_cost += k_cost;
		}
	}
	m_hero_window->select_all();
	m_hero_window->set_handler(bound_handler(*this, &t_dialog_war_institute::selection_change));

	rect = m_bitmaps->find("text_gold")->get_rect() + origin;
	m_cost_window = new t_text_window(get_font(rect.height()), rect, background, format_string("%i", m_cost),
	                                   t_pixel_24(0, 0, 0));
	m_cost_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	m_cost_window->set_justification(k_justify_center);

	t_handler_1<t_button*> handler;

	position = m_bitmaps->find("purchase_icon")->get_rect().top_left() + origin;
	m_buy_button = new t_button(k_learn_button.get(), position, background, "");
	handler = bound_handler(*this, &t_dialog_war_institute::buy_clicked);
	m_buy_button->set_click_handler(handler);
	set_help(m_buy_button, help, "learn");
	m_buy_button->add_hotkey(t_key_event(k_hotkey_buy.c_str()[0]));

	position = m_bitmaps->find("close_button")->get_rect().top_left() + origin;
	button = new t_button(g_ok_button.get(), position, background, "");
	handler = bound_handler(*this, &t_dialog_war_institute::close_clicked);
	button->set_click_handler(handler);
	set_help(button, help, "ok");
	button->add_hotkey(t_key_event(k_key_escape));
	selection_change(NULL, NULL);

	t_screen_rect parent_rect = get_parent()->get_client_rect();

	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);
}

VA(0x00704840, 0x12c)
void t_dialog_war_institute::selection_change(t_creature_select_window* window, t_creature_stack* creature)
{
	m_cost = 0;
	for (int i = 0; i < m_hero_window->get_count(); i++)
	{
		if (m_hero_window->is_selected(i) && m_hero_window->is_enabled(i))
			m_cost += k_cost;
	}
	m_cost_window->set_text(format_string("%i", m_cost));
	if (m_cost > m_gold || m_cost == 0)
		m_buy_button->enable(false);
	else
		m_buy_button->enable(true);
}

VA(0x00704970, 0xe9)
void t_dialog_war_institute::buy_clicked(t_button* button)
{
	m_selected_heroes.clear();
	m_modal_result = k_result_close;
	for (int i = 0; i < m_hero_window->get_count(); i++)
	{
		if (!m_hero_window->is_selected(i))
			continue;
		if (!m_hero_window->is_enabled(i))
			continue;
		m_selected_heroes.push_back(m_hero_window->get_creature(i)->get_hero());
		m_modal_result = k_result_buy;
	}
	if (m_selected_heroes.size() == 0)
		return;
	m_player->spend(k_gold, m_cost);
	close();
}

void t_dialog_war_institute::close_clicked(t_button* button)
{
	m_modal_result = k_result_close;
	close();
}

VA(0x00704a60, 0x7d)
std::vector<t_hero*> t_dialog_war_institute::get_selected_heroes()
{
	return m_selected_heroes;
}

// Evidence: folded with t_dialog_choose_lord::close_dialog. The Mac version has it
// at this place (0x339620).
void t_dialog_war_institute::close_dialog()
{
	if (is_open())
		close_clicked(NULL);
}
