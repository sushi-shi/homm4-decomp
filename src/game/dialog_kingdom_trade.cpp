#include "precompiled.h"
#include "dialog_kingdom_trade.h"
#include "adventure_frame.h"
// Chosen for the match, not proven: these two lines stand the other way round than the alphabet.
#include "banners.h"
#include "adventure_map.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "elements_of.h"
#include "external_string.h"
#include "font.h"
#include "format_string.h"
#include "handler.h"
#include "interface_help.h"
#include "material_icons.h"
#include "material_keywords.h"
#include "player.h"
#include "scrollbar.h"
#include "standard_fonts.h"
#include "text_window.h"

t_bitmap_group_cache k_kingdom_trade_bitmaps("dialog.kindom_trade");
DATA_AT(0x00ab9318)
static t_external_string const k_text_allies("allies.kingdom_trade");

VA(0x006bc4c0, 0xbc)
t_dialog_kingdom_trade::t_dialog_kingdom_trade(t_window* parent)
	: t_window(k_invisible, parent), t_adventure_frame_listener(static_cast<t_adventure_frame*>(parent))
{
	m_material = -1;
	m_selected_flag = -1;
	m_amount = 0;
}

static t_button* create_kingdom_trade_player_button(t_screen_point& point, t_window* parent, t_player_color color,
                                                    t_help_block const& help)
{
	t_screen_point               origin(0, 0);
	t_cached_ptr<t_bitmap_group> banners = g_banners_55.get();
	t_button*                    button = new t_button(point, parent);
	t_bitmap_layer*              layer = banners->find(k_player_color_keyword[color]);
	t_bitmap_layer_window*       window = new t_bitmap_layer_window(layer, origin, button);

	set_help(window, help, k_player_color_keyword[color]);
	button->set_released_image(window);
	button->set_pressed_image(window);
	button->update_size();
	return button;
}

VA(0x006be550, 0x242)
static t_button* create_kingdom_trade_material_button(t_screen_point& point, t_window* parent, int material,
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

VA(0x006bc6a0, 0x1e0f)
void t_dialog_kingdom_trade::init_dialog(std::string const& title, std::string const& text)
{
	t_screen_point               offset(0, 0);
	t_screen_point               point(0, 0);
	t_screen_rect                rect;
	t_cached_ptr<t_bitmap_group> material_bitmaps = k_large_material_bitmaps.get();

	t_help_block const&          material_help = get_help_block("material_display");
	t_help_block const&          help = get_help_block("kingdom_trade");

	m_player = &m_frame->get_map()->get_local_player();
	m_gold = m_player->get_funds()[k_gold];
	m_bitmaps = k_kingdom_trade_bitmaps.get();

	t_bitmap_layer*        layer = m_bitmaps->find("background");
	t_bitmap_layer_window* background = new t_bitmap_layer_window(layer, offset, this);

	layer = m_bitmaps->find("flag_highlight");
	rect = layer->get_rect();
	m_flag_highlight = new t_bitmap_layer_window(layer, -rect.top_left(), this);
	m_flag_highlight->update_size();

	t_screen_point flag_offset = rect.top_left();

	point = m_bitmaps->find("flag_1")->get_rect().top_left();
	flag_offset = point - rect.top_left();
	layer = m_bitmaps->find("frame");
	rect = layer->get_rect();
	m_material_frame = new t_bitmap_layer_window(layer, -rect.top_left(), this);
	m_material_frame->update_size();

	t_screen_point frame_offset = rect.top_left();

	point = m_bitmaps->find("gold_icon")->get_rect().top_left();
	frame_offset = point - rect.top_left();

	std::string layer_name;
	int         index;

	for (index = 0; index < k_material_count; index++)
	{
		layer_name = format_string("%s_icon", k_material_keyword[index]);
		rect = m_bitmaps->find(layer_name)->get_rect();
		m_material_buttons[index] =
			create_kingdom_trade_material_button(rect.top_left(), background, index, k_material_keyword[index], help);
		m_material_buttons[index]->set_click_handler(
			add_2nd_argument(bound_handler(*this, &t_dialog_kingdom_trade::material_clicked), index));
		m_material_positions.push_back(rect.top_left() - frame_offset);
	}
	layer = m_bitmaps->find("give_icon");
	rect = layer->get_rect();
	m_give_icon = new t_bitmap_layer_window(layer, rect.top_left(), this);

	t_cached_ptr<t_bitmap_group> banners = g_banners_55.get();
	int                          allied_count = 0;

	for (index = 0; index < m_frame->get_map()->get_player_count(); index++)
	{
		t_player* player = m_frame->get_map()->get_players()[index];

		if (is_ally(m_player, player))
		{
			rect = m_bitmaps->find(format_string("flag_%d", allied_count + 1))->get_rect();
			m_flag_buttons[allied_count] =
				create_kingdom_trade_player_button(rect.top_left(), background, player->get_color(), help);
			m_flag_colors[allied_count] = player->get_color();
			m_flag_buttons[allied_count]->set_click_handler(
				add_2nd_argument(bound_handler(*this, &t_dialog_kingdom_trade::flag_clicked), allied_count));
			m_flag_positions.push_back(rect.top_left() - flag_offset);
			allied_count++;
		}
	}
	assert(allied_count <= ELEMENTS_OF(m_flag_colors));
	for (index = allied_count; index < ELEMENTS_OF(m_flag_colors); index++)
	{
		m_flag_colors[index] = k_player_none;
		m_flag_buttons[index] = 0;
	}

	t_handler_1<t_button*> handler;

	rect = m_bitmaps->find("close_button")->get_rect();

	t_button* exit_button = new t_button(k_close_button.get(), rect.top_left(), this, "");

	exit_button->set_click_handler(bound_handler(*this, &t_dialog_kingdom_trade::close_click));
	exit_button->add_hotkey(t_key_event(k_key_escape));

	point = m_bitmaps->find("give_released")->get_rect().top_left() + offset;
	m_give_button = create_button(m_bitmaps, "give", this, t_screen_point(0, 0));
	handler = bound_handler(*this, &t_dialog_kingdom_trade::give_clicked);
	m_give_button->set_click_handler(handler);
	// Retail bug: the table has no help for "give" and "maximum" (it has "trade").
	set_help(m_give_button, help, "give");

	point = m_bitmaps->find("max_button")->get_rect().top_left() + offset;
	m_max_button = new t_button(g_max_button.get(), point, this, "");
	handler = bound_handler(*this, &t_dialog_kingdom_trade::max_clicked);
	m_max_button->set_click_handler(handler);
	set_help(m_max_button, help, "maximum");

	layer = m_bitmaps->find("scrollbar");
	rect = layer->get_rect();
	m_scrollbar = new t_scrollbar(rect.top_left(), rect.width(), this, 0, 0, false);
	m_scrollbar->set_handler(bound_handler(*this, &t_dialog_kingdom_trade::scrollbar_move));
	m_scrollbar->set_position(0);
	m_scrollbar->set_limits(0, 0);

	t_text_window* text_window;

	rect = m_bitmaps->find("title")->get_rect() + offset;
	text_window = new t_text_window(get_font(20), rect, this, title, t_pixel_24(0, 0, 0));
	text_window->set_justification(k_justify_center);
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	rect = m_bitmaps->find("text")->get_rect() + offset;
	text_window = new t_text_window(get_font(20), rect, this, text, t_pixel_24(0, 0, 0));
	text_window->set_justification(k_justify_center);
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	rect = m_bitmaps->find("allies")->get_rect() + offset;
	text_window = new t_text_window(get_font(rect.height()), rect, this, k_text_allies, t_pixel_24(0, 0, 0));
	text_window->set_justification(k_justify_center);
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	std::string             text_bitmap_name;
	t_material_array const& funds = m_player->get_funds(); // Dead in retail (never used)

	for (index = 0; index < k_material_count; index++)
	{
		text_bitmap_name = format_string("%s_text", k_material_keyword[index]);
		rect = m_bitmaps->find(text_bitmap_name)->get_rect();
		m_material_texts[index] = new t_text_window(get_font(16), rect, this, "", t_pixel_24(0, 0, 0));
		m_material_texts[index]->set_justification(k_justify_center);
	}
	rect = m_bitmaps->find("give_text")->get_rect() + offset;
	m_amount_text = new t_text_window(get_font(rect.height()), rect, this, "", t_pixel_24(0, 0, 0));
	m_amount_text->set_justification(k_justify_center);
	m_amount_text->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	flag_clicked(0, 0);
	material_clicked(0, 0);
	m_amount_text->set_text("0");
	show_material_amount();

	t_screen_rect parent_rect = get_parent()->get_client_rect();

	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);
}

VA(0x006be7a0, 0x21d)
void t_dialog_kingdom_trade::show_material_amount()
{
	t_material_array const&      funds = m_player->get_funds();
	t_cached_ptr<t_bitmap_group> icons = k_large_material_bitmaps.get();

	for (int i = 0; i < k_material_count; i++)
		m_material_texts[i]->set_text(format_string("%d", funds[i]));
	m_maximum = funds[m_material];
	m_scrollbar->set_limits(0, m_maximum);
	m_amount_text->set_text(format_string("%d", m_amount));

	t_bitmap_layer* layer = icons->find(k_material_keyword[m_material]);

	m_give_icon->set_bitmap(layer, true);
}

VA(0x006be9c0, 0x92)
void t_dialog_kingdom_trade::scrollbar_move(t_scrollbar* scrollbar, int position)
{
	m_amount = position;
	m_amount_text->set_text(format_string("%d", m_amount));
}

VA(0x006bea60, 0x75)
void t_dialog_kingdom_trade::flag_clicked(t_button* button, int number)
{
	if (m_selected_flag == number)
		return;

	t_player* player = m_frame->get_map()->get_player(m_flag_colors[number]);

	if (player == 0)
		return;
	m_selected_flag = number;
	m_receiver = player;
	m_flag_highlight->move(m_flag_positions[number]);
}

VA(0x006beae0, 0x51)
void t_dialog_kingdom_trade::give_clicked(t_button* button)
{
	if (m_amount == 0)
		return;
	m_player->spend(static_cast<t_material>(m_material), m_amount);
	m_receiver->gain(static_cast<t_material>(m_material), m_amount);
	m_scrollbar->set_position(0);
	show_material_amount();
}

VA(0x006beb40, 0x51)
void t_dialog_kingdom_trade::material_clicked(t_button* button, int material)
{
	if (m_material == material)
		return;
	m_material = material;
	m_material_frame->move(m_material_positions[material]);
	m_scrollbar->set_position(0);
	m_amount = 0;
	show_material_amount();
}

VA(0x006beba0, 0x15)
void t_dialog_kingdom_trade::max_clicked(t_button* button)
{
	m_scrollbar->set_position(m_maximum);
}

void t_dialog_kingdom_trade::close_click(t_button* button)
{
	m_modal_result = 0;
	close();
}

// Evidence: folded with t_dialog_choose_lord::close_dialog. The Mac version has it
// at this place (0x310e00).
void t_dialog_kingdom_trade::close_dialog()
{
	if (is_open())
		close_click(0);
}

VA(0x006bebc0, 0x13)
void t_dialog_kingdom_trade::on_materials_changed()
{
	if (is_open())
		show_material_amount();
}
