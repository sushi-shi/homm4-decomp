#include "precompiled.h"

#include "dialog_coliseum.h"

#include "adv_coliseum.h"
#include "adventure_frame.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button_cache.h"
#include "creature.h"
#include "creature_icon_window.h"
#include "creature_select_window.h"
#include "format_string.h"
#include "hero.h"
#include "interface_help.h"
#include "key_event.h"
#include "standard_fonts.h"
#include "text_window.h"

DATA_AT(0x00ab8da0)
static t_bitmap_group_cache k_coliseum_bitmaps("dialog.coliseum");

// The arena's dialog: the heroes passed in stand in a row of rings, each with the help text that
// came with the hero, and those who cannot fight are disabled. The highest hero who can fight is
// selected at the start (the first of equals), and the opponent shown, with its number, is the
// one the arena gives for that hero.
VA(0x006a0a30, 0x1276)
t_dialog_coliseum::t_dialog_coliseum(t_adventure_frame* frame, t_adv_coliseum* coliseum,
                                     std::vector<t_coliseum_hero> const& heroes)
	: t_window(k_invisible, frame), t_adventure_frame_listener(frame)
{
	t_screen_rect         rect;
	t_screen_point        origin(0, 0);
	t_help_block const&   help = get_help_block("coliseum");
	t_bitmap_layer const* layer;
	t_window*             window;
	t_text_window*        text_window;
	t_button*             button;

	m_coliseum = coliseum;
	m_hero = NULL;
	m_bitmaps = k_coliseum_bitmaps.get();

	layer = m_bitmaps->find("background");
	window = new t_bitmap_layer_window(layer, origin, this);

	rect = m_bitmaps->find("title")->get_rect();
	text_window = new t_text_window(get_font(rect.height()), rect, window, coliseum->get_name(), t_pixel_24(0, 0, 0));
	text_window->set_justification(k_justify_center);
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	rect = m_bitmaps->find("text")->get_rect();
	text_window = new t_text_window(get_font(18), rect, window, coliseum->get_text("initial"), t_pixel_24(0, 0, 0));
	text_window->set_justification(k_justify_center);
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	rect = m_bitmaps->find("ok_button")->get_rect();
	button = new t_button(g_ok_button.get(), rect.top_left(), window, "");
	button->set_click_handler(discard_argument<t_button*>(bound_handler(*this, &t_dialog_coliseum::ok_clicked)));
	set_help(button, help, "ok");
	button->add_hotkey(t_key_event(k_key_enter));
	rect = m_bitmaps->find("cancel_button")->get_rect();
	button = new t_button(g_cancel_button.get(), rect.top_left(), window, "");
	button->set_click_handler(discard_argument<t_button*>(bound_handler(*this, &t_dialog_coliseum::cancel_clicked)));
	set_help(button, help, "cancel");
	button->add_hotkey(t_key_event(k_key_escape));

	rect = m_bitmaps->find("hero_rings")->get_rect();

	t_creature_select_window* hero_window = new t_creature_select_window(rect.top_left(), true, window);
	int                       best = -1;
	int                       i;

	for (i = 0; i < heroes.size(); i++)
	{
		hero_window->add(heroes[i].hero, false, false);
		hero_window->enable(i, heroes[i].can_fight);
		hero_window->set_help_text(i, heroes[i].help_text);
		if (heroes[i].can_fight && (best == -1 || heroes[i].hero->get_level() > heroes[best].hero->get_level()))
			best = i;
	}
	if (best >= 0)
	{
		m_hero = heroes[best].hero;
		hero_window->select(best);
	}
	hero_window->set_handler(discard_1st_argument<t_creature_select_window*, t_creature_stack*>(
		bound_handler(*this, &t_dialog_coliseum::hero_selection_change)));

	t_counted_ptr<t_creature> creature = coliseum->get_opponent(*m_hero, true);

	layer = m_bitmaps->find("icon");
	rect = layer->get_rect();
	m_creature_window = new t_creature_icon_window(rect, window, creature, false);
	m_creature_window->set_right_click_text(creature->get_right_click_text());
	rect = m_bitmaps->find("icon_text")->get_rect();

	std::string text = format_string("%i ", creature->get_number()) + creature->get_name(false);

	m_creature_text = new t_text_window(get_font(rect.height() / 2), rect, window, text, t_pixel_24(0, 0, 0));
	m_creature_text->set_justification(k_justify_center);
	m_creature_text->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	set_help(m_creature_text, help, "creature");

	t_screen_point size;

	size = get_parent()->get_client_rect().size();

	rect = m_bitmaps->get_rect();
	rect += (size - rect.size()) / 2;
	init(rect);
}

// Evidence: folded with t_dialog_choose_lord::close_dialog. The Mac version has it
// at this place (0x619740).
void t_dialog_coliseum::close_dialog()
{
	if (is_open())
		cancel_clicked();
}

VA(0x006a1d90, 0xf)
void t_dialog_coliseum::cancel_clicked()
{
	m_modal_result = k_result_cancel;
	close();
}

VA(0x006a1da0, 0xf)
void t_dialog_coliseum::ok_clicked()
{
	m_modal_result = k_result_ok;
	close();
}

VA(0x006a1db0, 0x1d2)
void t_dialog_coliseum::hero_selection_change(t_creature_stack* stack)
{
	m_hero = stack->get_hero();

	t_counted_ptr<t_creature> creature = m_coliseum->get_opponent(*m_hero, true);

	m_creature_window->set_creature(creature, false);
	m_creature_window->set_right_click_text(creature->get_right_click_text());

	std::string text = format_string("%i ", creature->get_number()) + creature->get_name(false);

	m_creature_text->set_text(text);
}
