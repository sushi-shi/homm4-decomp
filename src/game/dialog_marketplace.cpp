#include "precompiled.h"
#include "dialog_marketplace.h"
#include "abbreviate_number.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "bitmap_layer_window.h"
#include "blacksmith_window.h"
#include "button.h"
#include "button_cache.h"
#include "external_string.h"
#include "font.h"
#include "format_string.h"
#include "greatest_common_divisor.h"
#include "handler.h"
#include "interface_help.h"
#include "material_icons.h"
#include "material_keywords.h"
#include "player.h"
#include "scrollbar.h"
#include "standard_fonts.h"
#include "text_window.h"

t_bitmap_group_cache k_marketplace_bitmaps("dialog.marketplace");

VA(0x006c3940, 0xd6)
t_dialog_marketplace::t_dialog_marketplace(t_window* parent, t_adventure_frame* frame)
	: t_window(k_invisible, parent), t_adventure_frame_listener(frame)
{
	m_player_material = k_no_material;
	m_market_material = k_no_material;
	m_market_selected = false;
	m_player_selected = false;
	m_market_icon = NULL;
	m_player_icon = NULL;
	m_player_amount = 0;
}

VA(0x006c5880, 0x242)
static t_button* create_marketplace_player_button(t_screen_point& point, t_window* parent, int material,
                                                  std::string keyword, t_help_block const& help)
{
	t_screen_point               origin(0, 0);
	t_cached_ptr<t_bitmap_group> icons = k_large_material_bitmaps.get();
	t_button*                    button = new t_button(point, parent);
	t_bitmap_layer*              layer = icons->find(k_material_keyword[material]);
	t_bitmap_layer_window*       window = new t_bitmap_layer_window(layer, origin, button);

	set_help(window, help, keyword);
	button->set_released_image(window);
	button->set_pressed_image(window);
	button->update_size();
	return button;
}

// Builds the marketplace for the local player: a row of resource buttons for what the kingdom
// gives and a second row for what the market gives, each with its amount or rate text. Both
// selection frames are copies of the one "frame" layer and start hidden; the place a frame
// takes around an icon is that icon's place less the distance the layout has between the frame
// and the wood icon. Buy (at the layout's "sell_button") and max start disabled and the
// scrollbar has no range until a pair is chosen.
VA(0x006c3b40, 0x1d35)
void t_dialog_marketplace::init_dialog(t_window* parent, std::string const& title, std::string const& text,
                                       int exchange_rate)
{
	t_screen_point               offset(0, 0);
	t_screen_point               position(0, 0);
	t_screen_rect                rect;
	t_cached_ptr<t_bitmap_group> icons = k_large_material_bitmaps.get();

	t_help_block const&          material_help = get_help_block("material_display");
	t_help_block const&          help = get_help_block("marketplace");

	m_player = &m_frame->get_map()->get_local_player();
	m_gold = m_player->get_funds()[k_gold];
	m_bitmaps = k_marketplace_bitmaps.get();
	m_exchange_rate = exchange_rate;

	t_bitmap_layer*        layer = m_bitmaps->find("background");
	t_bitmap_layer_window* background = new t_bitmap_layer_window(layer, offset, this);

	layer = m_bitmaps->find("frame");
	rect = layer->get_rect();
	m_player_frame = new t_bitmap_layer_window(layer, -rect.top_left(), this);
	m_player_frame->set_visible(false);
	m_player_frame->update_size();
	layer = m_bitmaps->find("frame");
	rect = layer->get_rect();
	m_market_frame = new t_bitmap_layer_window(layer, -rect.top_left(), this);
	m_market_frame->set_visible(false);
	m_market_frame->update_size();

	t_screen_point icon_offset = rect.top_left();

	position = m_bitmaps->find("wood_icon")->get_rect().top_left();
	icon_offset = position - rect.top_left();

	std::string name;
	int         i;

	for (i = 0; i < k_material_count; i++)
	{
		name = format_string("%s_icon", k_material_keyword[i]);
		rect = m_bitmaps->find(name)->get_rect();
		m_player_buttons[i] =
			create_marketplace_player_button(rect.top_left(), background, i, k_material_keyword[i], help);
		m_player_buttons[i]->set_click_handler(
			add_2nd_argument(bound_handler(*this, &t_dialog_marketplace::player_material_clicked), i));
		m_player_positions.push_back(rect.top_left() - icon_offset);
		name = format_string("%s_icon_2", k_material_keyword[i]);
		rect = m_bitmaps->find(name)->get_rect();
		m_market_buttons[i] = create_marketplace_player_button(
			rect.top_left(), background, i, format_string("%s_%s", "available", k_material_keyword[i]), help);
		m_market_buttons[i]->set_click_handler(
			add_2nd_argument(bound_handler(*this, &t_dialog_marketplace::market_material_clicked), i));
		m_market_positions.push_back(rect.top_left() - icon_offset);
	}

	t_handler_1<t_button*> handler;

	rect = m_bitmaps->find("close_button")->get_rect();

	t_button* close_button = new t_button(g_ok_button.get(), rect.top_left(), this, "");

	close_button->set_click_handler(bound_handler(*this, &t_dialog_marketplace::close_click));
	set_help(close_button, help, "ok");
	close_button->add_hotkey(t_key_event(k_key_enter));

	position = m_bitmaps->find("sell_button")->get_rect().top_left() + offset;
	m_buy_button = new t_button(k_buy_button.get(), position, this, "");
	handler = bound_handler(*this, &t_dialog_marketplace::buy_clicked);
	m_buy_button->set_click_handler(handler);
	set_help(m_buy_button, help, "purchase");
	m_buy_button->add_hotkey(t_key_event(k_hotkey_buy.c_str()[0]));
	m_buy_button->enable(false);
	position = m_bitmaps->find("max_button")->get_rect().top_left() + offset;
	m_max_button = new t_button(g_max_button.get(), position, this, "");
	handler = bound_handler(*this, &t_dialog_marketplace::max_clicked);
	m_max_button->set_click_handler(handler);
	set_help(m_max_button, help, "maximum");
	m_max_button->enable(false);
	layer = m_bitmaps->find("scrollbar");
	rect = layer->get_rect();
	m_scrollbar = new t_scrollbar(rect.top_left(), rect.width(), this, 0, 0, false);
	m_scrollbar->set_handler(bound_handler(*this, &t_dialog_marketplace::scrollbar_move));
	m_scrollbar->set_position(0);
	m_scrollbar->set_limits(0, 0);

	t_text_window* window;

	rect = m_bitmaps->find("title")->get_rect() + offset;
	window = new t_text_window(get_font(20), rect, this, title, t_pixel_24(0, 0, 0));
	window->set_center_horizontal();
	window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	rect = m_bitmaps->find("text")->get_rect() + offset;
	window = new t_text_window(get_font(20), rect, this, text, t_pixel_24(0, 0, 0));
	window->set_center_horizontal();
	window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	std::string text_name;

	for (i = 0; i < k_material_count; i++)
	{
		text_name = format_string("kingdom_%s", k_material_keyword[i]);
		rect = m_bitmaps->find(text_name)->get_rect();
		m_player_texts[i] = new t_text_window(get_font(16), rect, this, "", t_pixel_24(0, 0, 0));
		m_player_texts[i]->set_center_horizontal();
		text_name = format_string("%s_exchange", k_material_keyword[i]);
		rect = m_bitmaps->find(text_name)->get_rect();
		m_rate_texts[i] = new t_text_window(get_font(16), rect, this, "", t_pixel_24(0, 0, 0));
		m_rate_texts[i]->set_center_horizontal();
	}
	show_player_material_amount();
	rect = m_bitmaps->find("qty_selling")->get_rect() + offset;
	m_player_text = new t_text_window(get_font(rect.height()), rect, this, "", t_pixel_24(0, 0, 0));
	m_player_text->set_center_horizontal();
	m_player_text->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	rect = m_bitmaps->find("exchange_rate")->get_rect() + offset;
	m_market_text = new t_text_window(get_font(rect.height()), rect, this, "", t_pixel_24(0, 0, 0));
	m_market_text->set_center_horizontal();
	m_market_text->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	show_exchange_rates();

	t_screen_rect parent_rect = get_parent()->get_client_rect();

	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);
}

VA(0x006c5ad0, 0x97)
static void set_text(t_text_window* window, int amount)
{
	t_font const& font = *window->get_font();
	int           width = window->get_width();

	window->set_text(abbreviate_number(amount, font, width));
}

void t_dialog_marketplace::show_player_material_amount()
{
	t_material_array const& funds = m_player->get_funds();

	for (int i = 0; i < k_material_count; i++)
		set_text(m_player_texts[i], funds[i]);
}

VA(0x006c5b70, 0xa5)
void t_dialog_marketplace::player_material_clicked(t_button* button, int material)
{
	if (m_player_material == material)
		return;
	m_player_selected = true;
	m_player_material = material;
	m_player_frame->move(m_player_positions[material]);
	m_player_frame->set_visible(true);
	m_player_amount = 0;
	m_market_amount = 0;
	m_scrollbar->set_position(0);
	show_exchange_items();
	show_exchange_rates();
	show_player_material_amount();
}

VA(0x006c5c20, 0xa5)
void t_dialog_marketplace::market_material_clicked(t_button* button, int material)
{
	// Evidence: the debug build begins with a test of a bool member and one call, and
	// the only inline member of this dialog in its map is can_buy(). Which of the two
	// members is asked is not known.
	if (m_market_selected)
		can_buy();
	if (m_market_material == material)
		return;
	m_market_selected = true;
	m_market_material = material;
	m_market_frame->move(m_market_positions[material]);
	m_market_frame->set_visible(true);
	m_player_amount = 0;
	m_market_amount = 0;
	m_scrollbar->set_position(0);
	show_exchange_items();
	show_exchange_rates();
	show_player_material_amount();
}

VA(0x006c5cd0, 0x49b)
void t_dialog_marketplace::show_exchange_items()
{
	t_cached_ptr<t_bitmap_group> icons = k_large_material_bitmaps.get();
	t_bitmap_layer*              layer;
	t_screen_rect                rect;

	if (m_player_icon != NULL)
	{
		m_player_icon->close();
		m_player_icon = NULL;
	}
	if (m_market_icon != NULL)
	{
		m_market_icon->close();
		m_market_icon = NULL;
	}
	if (m_player_selected)
	{
		rect = m_bitmaps->find("selling_icon")->get_rect();
		layer = icons->find(k_material_keyword[m_player_material]);
		m_player_icon = new t_bitmap_layer_window(layer, rect.top_left(), this);
		set_text(m_player_text, m_player_amount);
	}
	if (m_market_selected)
	{
		rect = m_bitmaps->find("buying_icon")->get_rect();
		layer = icons->find(k_material_keyword[m_market_material]);
		m_market_icon = new t_bitmap_layer_window(layer, rect.top_left(), this);
		set_text(m_market_text, m_market_amount);
	}
	if (can_buy())
	{
		m_buy_button->enable(true);
		m_max_button->enable(true);
	}
	else
	{
		m_player_text->set_text(format_string(""));
		m_market_text->set_text(format_string(""));
		m_maximum = 0;
		m_scrollbar->set_position(0);
		m_scrollbar->set_limits(0, 0);
		m_buy_button->enable(false);
		m_max_button->enable(false);
	}
}

DATA_AT(0x00ab93b8)
static t_external_string const k_text_not_applicable("not_applicable.misc");

VA(0x006c6280, 0x21b)
void t_dialog_marketplace::show_exchange_rates()
{
	t_material_array const& funds = m_player->get_funds();

	if (!m_player_selected)
		return;

	int value = k_material_value[m_player_material];

	for (int i = 0; i < k_material_count; i++)
	{
		int price = k_material_value[i] * m_exchange_rate;
		int divisor = greatest_common_divisor(value, price);
		int market_rate = value / divisor;
		int player_rate = price / divisor;

		if (i == m_player_material)
			m_rate_texts[i]->set_text(k_text_not_applicable);
		else if (i == k_gold)
		{
			market_rate /= player_rate;
			player_rate = 1;
			m_rate_texts[i]->set_text(format_string("%d", market_rate));
		}
		else
			m_rate_texts[i]->set_text(format_string("%d / %d", market_rate, player_rate));
		if (i == m_market_material && can_buy())
		{
			m_market_rate = market_rate;
			m_player_rate = player_rate;
			m_maximum = funds[m_player_material] / player_rate;
			m_scrollbar->set_limits(0, m_maximum);
		}
	}
}

VA(0x006c64a0, 0x103)
void t_dialog_marketplace::reset_market_rate_text()
{
	for (int i = 0; i < k_material_count; i++)
		m_rate_texts[i]->set_text("");
}

VA(0x006c65b0, 0xba)
void t_dialog_marketplace::scrollbar_move(t_scrollbar* scrollbar, int position)
{
	if (!m_player_selected || !m_market_selected)
		return;
	m_player_amount = m_player_rate * position;
	set_text(m_player_text, m_player_amount);
	m_market_amount = m_market_rate * position;
	set_text(m_market_text, m_market_amount);
	if (m_player_material >= 0 && m_player_material < k_material_count)
	{
		t_material_array const& funds = m_player->get_funds();

		set_text(m_player_texts[m_player_material], funds[m_player_material] - m_player_amount);
		set_text(m_player_texts[m_market_material], funds[m_market_material] + m_market_amount);
	}
}

VA(0x006c6670, 0xcd)
void t_dialog_marketplace::buy_clicked(t_button* button)
{
	if (m_player_amount == 0 || m_market_amount == 0)
		return;
	m_player->spend(static_cast<t_material>(m_player_material), m_player_amount);
	m_player->gain(static_cast<t_material>(m_market_material), m_market_amount);
	m_player_material = k_no_material;
	m_market_material = k_no_material;
	m_player_selected = false;
	m_market_selected = false;
	m_player_frame->set_visible(false);
	m_market_frame->set_visible(false);
	reset_market_rate_text();
	show_exchange_items();
	m_frame->update_funds();
	show_player_material_amount();
}

VA(0x006c6740, 0x15)
void t_dialog_marketplace::max_clicked(t_button* button)
{
	m_scrollbar->set_position(m_maximum);
}

void t_dialog_marketplace::close_click(t_button* button)
{
	m_modal_result = k_result_close;
	close();
}

// Evidence: folded with t_dialog_choose_lord::close_dialog. The Mac version has it
// at this place (0x318ef0).
void t_dialog_marketplace::close_dialog()
{
	if (is_open())
		close_click(NULL);
}

VA(0x006c6760, 0x3c)
void t_dialog_marketplace::on_materials_changed()
{
	if (is_open())
		show_player_material_amount();
}
