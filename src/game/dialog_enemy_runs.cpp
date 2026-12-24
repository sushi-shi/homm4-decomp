#include "precompiled.h"

#include "dialog_enemy_runs.h"

#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "external_string.h"
#include "standard_fonts.h"
#include "text_window.h"

#include "va.h"

DATA(0x00ab9178)
static t_bitmap_group_cache const k_bitmaps("dialog.enemy_runs");
DATA(0x00ab9160)
static t_external_string const k_text_question("enemy_runs_question.misc");
DATA(0x00ab9148)
static t_external_string const k_text_run("enemy_runs_run.misc");
DATA(0x00ab9130)
static t_external_string const k_text_fight("enemy_runs_fight.misc");
DATA(0x00ab9118)
static t_external_string const k_text_quick_combat("enemy_runs_quick_combat.misc");

VA(0x006ae440, 0x8dc)
t_dialog_enemy_runs::t_dialog_enemy_runs(t_window* parent)
	: t_window(k_invisible, parent)
{
	m_bitmaps = k_bitmaps.get();

	t_bitmap_layer const* layer = m_bitmaps->find("background");
	t_window*             background = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this, true);

	set_drop_shadow(true);

	t_button*              button;
	t_handler_1<t_button*> handler;

	button = create_button(m_bitmaps, "run", background, t_screen_point(0, 0));
	handler = bound_handler(*this, &t_dialog_enemy_runs::run_clicked);
	button->set_click_handler(handler);
	button = create_button(m_bitmaps, "fight", background, t_screen_point(0, 0));
	handler = bound_handler(*this, &t_dialog_enemy_runs::fight_clicked);
	button->set_click_handler(handler);
	button = create_button(m_bitmaps, "quick_combat", background, t_screen_point(0, 0));
	handler = bound_handler(*this, &t_dialog_enemy_runs::quick_combat_clicked);
	button->set_click_handler(handler);

	t_screen_rect  rect;
	t_text_window* text_window;

	rect = m_bitmaps->find("text")->get_rect();
	text_window = new t_text_window(get_font(20), rect, background, k_text_question, t_pixel_24(0, 0, 0), false, false);
	text_window->set_justification(k_justify_center);
	text_window->set_center_vertical(true);
	rect = m_bitmaps->find("run_text")->get_rect();
	text_window = new t_text_window(get_font(rect.height()), rect, background, k_text_run, t_pixel_24(0, 0, 0), false, false);
	rect = m_bitmaps->find("fight_text")->get_rect();
	text_window = new t_text_window(get_font(rect.height()), rect, background, k_text_fight, t_pixel_24(0, 0, 0), false,
	                                false);
	rect = m_bitmaps->find("quick_combat_text")->get_rect();
	text_window = new t_text_window(get_font(rect.height()), rect, background, k_text_quick_combat, t_pixel_24(0, 0, 0), false,
	                                false);

	rect = background->get_client_rect();
	rect += (parent->get_client_rect().size() - rect.size()) / 2;
	init(rect);
}

VA(0x006aede0, 0x11)
void t_dialog_enemy_runs::run_clicked(t_button* button)
{
	m_enemy_ran = true;
	close(true);
}

VA(0x006aee00, 0x18)
void t_dialog_enemy_runs::fight_clicked(t_button* button)
{
	m_enemy_ran = false;
	m_use_quick_combat = false;
	close(true);
}

VA(0x006aee20, 0x18)
void t_dialog_enemy_runs::quick_combat_clicked(t_button* button)
{
	m_enemy_ran = false;
	m_use_quick_combat = true;
	close(true);
}
