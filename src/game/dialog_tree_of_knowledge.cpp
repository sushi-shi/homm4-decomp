#include "precompiled.h"

#include "dialog_tree_of_knowledge.h"

#include "adventure_frame.h"
#include "army.h"
#include "basic_dialog.h"
#include "bitmap_group_cache.h"
#include "bitmap_group_window.h"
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
#include "single_use_object.h"
#include "standard_fonts.h"
#include "text_window.h"

static int const k_price_in_gold = 2500;
static int const k_price_in_gems = 5;

DATA_AT(0x00aba078)
extern t_bitmap_group_cache const k_large_material_bitmaps("icons.materials.64");
DATA_AT(0x00aba070)
static t_bitmap_group_cache const k_tree_of_knowledge_bitmaps("dialog.tree_of_knowledge");
DATA_AT(0x00aba058)
static t_external_string const k_text_plus_1_level("plus_1_level.tree_of_knowledge");

VA(0x006faa30, 0xa7)
t_dialog_tree_of_knowledge::t_dialog_tree_of_knowledge(t_adventure_frame* frame)
	: t_window(k_invisible, frame), t_adventure_frame_listener(frame)
{
}

VA(0x006fac00, 0x1c22)
t_dialog_tree_of_knowledge::init_dialog(std::vector<t_hero*> const& heroes, std::string const& title,
                                        std::string const& text, std::string const& disabled_help,
                                        t_single_use_object const& object, t_army* army, int price_type)
{
	t_screen_rect                rect;
	t_screen_point               origin(0, 0);
	t_screen_point               position;
	t_bitmap_layer const*        layer;
	t_bitmap_layer const*        resource_layer;
	t_window*                    background;
	t_window*                    window;
	t_text_window*               text_window;
	t_button*                    button;
	// Chosen for the match, not proven: the debug build has 8 bytes in its frame here that nothing
	// reads; the names are ours.
	int                          row;
	int                          column;
	t_cached_ptr<t_bitmap_group> materials = k_large_material_bitmaps.get();
	t_help_block const&          material_help = get_help_block("material_display");
	t_help_block const&          help = get_help_block("shared");

	m_bitmaps = k_tree_of_knowledge_bitmaps.get();
	m_object = &object;
	m_price_type = price_type;
	m_price = 0;
	m_player = army->get_owner();
	if (m_price_type == k_tree_of_knowledge_price_gold)
		m_player_funds = m_player->get_funds()[k_gold];
	else
		m_player_funds = m_player->get_funds()[k_gems];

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

	position = m_bitmaps->find("icon_1")->get_rect().top_left() + origin;
	if (m_price_type == k_tree_of_knowledge_price_gold)
		resource_layer = materials->find("gold");
	else
		resource_layer = materials->find("gems");
	rect = m_bitmaps->find("icon_1")->get_rect() + origin;
	position.x = position.x + abs(rect.width() / 2 - resource_layer->get_width() / 2);
	window = new t_bitmap_layer_window(resource_layer, position, background);
	if (m_price_type == k_tree_of_knowledge_price_gold)
		set_help(window, material_help, "gold");
	else
		set_help(window, material_help, "gems");
	layer = m_bitmaps->find("icon_1_frame");
	window = new t_bitmap_layer_window(layer, origin, background);

	t_cached_ptr<t_bitmap_group> icons;

	position = m_bitmaps->find("icon_2")->get_rect().top_left() + origin;
	icons = k_stat_icons_82.get();
	window = new t_bitmap_group_window(icons, position, "experience", background);
	set_help(window, help, "experience");

	std::string window_text;

	window_text = title;
	rect = m_bitmaps->find("text_title")->get_rect() + origin;
	text_window = new t_text_window(get_font(22), rect, background, window_text, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	window_text = text;
	rect = m_bitmaps->find("text_dialog")->get_rect() + origin;
	text_window = new t_text_window(get_font(22), rect, background, window_text, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	rect = m_bitmaps->find("text_icon_2")->get_rect() + origin;
	text_window = new t_text_window(get_font(rect.height()), rect, background, k_text_plus_1_level, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	position = m_bitmaps->find("hero_portraits")->get_rect().top_left() + origin;
	m_hero_window = new t_creature_select_window(position, false, background);
	for (int i = 0; i < heroes.size(); i++)
	{
		m_hero_window->add(heroes[i], false, false);
		if (heroes[i]->has_visited(object) || !heroes[i]->can_add_experience(m_player))
		{
			m_hero_window->enable(i, false);
			m_hero_window->set_help_text(i, disabled_help);
		}
		else
		{
			m_hero_window->set_help_text(i, heroes[i]->get_name(false));
			if (m_price_type == k_tree_of_knowledge_price_gold)
				m_price += k_price_in_gold;
			else
				m_price += k_price_in_gems;
		}
	}
	m_hero_window->select_all();
	m_hero_window->set_handler(bound_handler(*this, &t_dialog_tree_of_knowledge::selection_change));

	rect = m_bitmaps->find("text_icon_1")->get_rect() + origin;
	m_price_window = new t_text_window(get_font(rect.height()), rect, background, format_string("%i", m_price),
	                                   t_pixel_24(0, 0, 0));
	m_price_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	m_price_window->set_justification(k_justify_center);

	t_handler_1<t_button*> handler;
	t_help_block const&    button_help = get_help_block("shared");

	position = m_bitmaps->find("purchase_icon")->get_rect().top_left() + origin;
	m_buy_button = new t_button(k_buy_button.get(), position, background, "");
	handler = bound_handler(*this, &t_dialog_tree_of_knowledge::buy_clicked);
	m_buy_button->set_click_handler(handler);
	set_help(m_buy_button, button_help, "buy");
	m_buy_button->add_hotkey(t_key_event(k_hotkey_buy.c_str()[0]));

	position = m_bitmaps->find("close_button")->get_rect().top_left() + origin;
	button = new t_button(g_cancel_button.get(), position, background, "");
	handler = bound_handler(*this, &t_dialog_tree_of_knowledge::close_clicked);
	button->set_click_handler(handler);
	set_help(button, button_help, "cancel");
	button->add_hotkey(t_key_event(k_key_escape));
	selection_change(NULL, NULL);

	t_screen_rect parent_rect = get_parent()->get_client_rect();

	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);
}

VA(0x006fc830, 0x149)
void t_dialog_tree_of_knowledge::selection_change(t_creature_select_window* window, t_creature_stack* creature)
{
	m_price = 0;
	for (int i = 0; i < m_hero_window->get_count(); i++)
	{
		if (m_hero_window->is_selected(i) && m_hero_window->is_enabled(i))
		{
			if (m_price_type == k_tree_of_knowledge_price_gold)
				m_price += k_price_in_gold;
			else
				m_price += k_price_in_gems;
		}
	}
	m_price_window->set_text(format_string("%i", m_price));
	if (m_price > m_player_funds || m_price == 0)
		m_buy_button->enable(false);
	else
		m_buy_button->enable(true);
}

VA(0x006fc980, 0x263)
void t_dialog_tree_of_knowledge::buy_clicked(t_button* button)
{
	m_modal_result = k_result_close;
	for (int i = 0; i < m_hero_window->get_count(); i++)
	{
		if (m_hero_window->is_selected(i) && m_hero_window->is_enabled(i))
		{
			t_hero* hero = m_hero_window->get_creature(i)->get_hero();
			int     experience = hero->add_experience_level();

			hero->set_visited(*m_object, true);
			m_selected_heroes.push_back(hero);
			m_gained_experience.push_back(experience);
			m_modal_result = k_result_buy;
		}
	}
	if (m_price_type == k_tree_of_knowledge_price_gold)
		m_player->spend(k_gold, m_price);
	else
		m_player->spend(k_gems, m_price);
	close();
}

void t_dialog_tree_of_knowledge::close_clicked(t_button* button)
{
	m_modal_result = k_result_close;
	close();
}

// Evidence: folded with t_dialog_choose_lord::close_dialog.
void t_dialog_tree_of_knowledge::close_dialog()
{
	if (is_open())
		close_clicked(NULL);
}

VA(0x006fcbf0, 0x7d)
std::vector<t_hero*> t_dialog_tree_of_knowledge::get_selected_heroes()
{
	return m_selected_heroes;
}

VA(0x006fcc70, 0x7d)
std::vector<int> t_dialog_tree_of_knowledge::get_gained_experience()
{
	return m_gained_experience;
}
