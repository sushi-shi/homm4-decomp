#include "precompiled.h"

#include "treasure_chest_window.h"

#include "adv_treasure_chest.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button_cache.h"
#include "external_string.h"
#include "font.h"
#include "format_string.h"
#include "interface_help.h"
#include "keyword_replacer.h"
#include "material.h"
#include "skill_button.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "toggle_button.h"
#include "va.h"

DATA(0x00ad2048)
t_external_string                 k_text_gold("gold");
DATA(0x00ad2040)
static t_bitmap_group_cache const k_treasure_chest_bitmaps("dialog.treasure_chest");

static int const k_gold_for_experience = 500; // the experience is so much less than the gold

VA(0x008c7260, 0x8d6)
t_treasure_chest_window::t_treasure_chest_window(t_window* parent, t_adv_treasure_chest* chest)
	: t_window(k_invisible, parent), m_chest(chest)
{
	t_screen_rect         rect;
	t_screen_rect         parent_rect = get_parent()->get_client_rect();
	t_bitmap_layer const* layer;
	t_window*             window;
	t_button*             button;
	t_help_block const&   help = get_help_block("shared");

	m_bitmaps = k_treasure_chest_bitmaps.get();
	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);

	t_screen_point origin;
	t_screen_point offset(0, 0);

	layer = m_bitmaps->find("background");
	origin = layer->get_rect().top_left();
	window = new t_bitmap_layer_window(layer, offset, this, true);
	m_background = new t_window(layer->get_rect() - origin, k_invisible, window);

	layer = m_bitmaps->find("ok_button");
	button = new t_button(g_ok_button.get(), layer->get_rect().top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_treasure_chest_window::close_click));
	set_help(button, help, "ok");
	button->add_hotkey(t_key_event(k_key_enter, 0));

	layer = m_bitmaps->find("top");
	window = new t_bitmap_layer_window(layer, offset, this, true);
	layer = m_bitmaps->find("left");
	window = new t_bitmap_layer_window(layer, offset, this, true);
	layer = m_bitmaps->find("bottom");
	window = new t_bitmap_layer_window(layer, offset, this, true);
	layer = m_bitmaps->find("right");
	window = new t_bitmap_layer_window(layer, offset, this, true);

	create_buttons(origin);
	create_labels(origin);
}

VA(0x008c7c40, 0x5a0)
void t_treasure_chest_window::create_buttons(t_screen_point origin)
{
	t_cached_ptr<t_bitmap_group> frames = k_skill_frames.get();
	t_screen_point               icon_point;
	t_screen_rect                rect;
	t_help_block const&          help = get_help_block("material_display");
	t_help_block const&          shared_help = get_help_block("shared");

	rect = m_bitmaps->find("gold_icon")->get_rect();
	m_gold_button = new t_toggle_button(rect.top_left(), this, true);
	create_frame_button(m_gold_button, frames, m_bitmaps, "gold");
	icon_point = frames->find("icon")->get_rect().top_left();
	m_gold_button->set_click_handler(bound_handler(*this, &t_treasure_chest_window::gold_change));
	set_help(m_gold_button, help, "gold");
	m_buttons.add(m_gold_button);

	rect = m_bitmaps->find("experience_icon")->get_rect();
	m_experience_button = new t_toggle_button(rect.top_left(), this, true);
	create_frame_button(m_experience_button, frames, m_bitmaps, "experience");
	icon_point = frames->find("icon")->get_rect().top_left();
	m_experience_button->set_click_handler(bound_handler(*this, &t_treasure_chest_window::exp_change));
	set_help(m_experience_button, shared_help, "experience");
	m_buttons.add(m_experience_button);

	// Retail bug: the gold is pressed, but the result is that of the experience until the player clicks.
	m_buttons.select(0);
	m_modal_result = 1;
}

VA(0x008c81e0, 0xa95)
void t_treasure_chest_window::create_labels(t_screen_point origin)
{
	t_screen_rect         rect;
	std::string           text;
	std::string           amount;
	t_bitmap_layer const* layer;
	t_text_window*        text_window;

	rect = m_bitmaps->find("title")->get_rect();
	text_window =
		new t_text_window(get_font(20), rect, this, m_chest->get_text("name"), t_pixel_24(0, 0, 0), false, false);
	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	text_window->set_center_horizontal(true);

	layer = m_bitmaps->find("dialog_text");
	rect = layer->get_rect();
	text_window =
		new t_text_window(get_font(20), rect, this, m_chest->get_text("Initial"), t_pixel_24(0, 0, 0), false, false);
	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	text_window->set_center_horizontal(true);

	layer = m_bitmaps->find("ok_button");

	layer = m_bitmaps->find("gold_label");
	rect = layer->get_rect();
	text = m_chest->get_text("gold");
	text = replace_keywords(text, m_chest->get_gold(), k_gold);
	text_window = new t_text_window(get_font(14), rect, this, text, t_pixel_24(0, 0, 0), false, false);
	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	text_window->set_center_horizontal(true);

	layer = m_bitmaps->find("experience_label");
	rect = layer->get_rect();
	text = m_chest->get_text("experience");
	amount = format_string("%i", m_chest->get_gold() - k_gold_for_experience);
	text = replace_keywords(text, "%experience", amount);
	text_window = new t_text_window(get_font(14), rect, this, text, t_pixel_24(0, 0, 0), false, false);
	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	text_window->set_center_horizontal(true);
}

VA(0x008c8c80, 0x22)
void t_treasure_chest_window::exp_change(t_button* button)
{
	if (button->is_pressed())
		m_modal_result = 1;
	else
		m_modal_result = 0;
}

VA(0x008c8cb0, 0x22)
void t_treasure_chest_window::gold_change(t_button* button)
{
	if (button->is_pressed())
		m_modal_result = 0;
	else
		m_modal_result = 1;
}

void t_treasure_chest_window::close_click(t_button* button)
{
	close(true);
}
