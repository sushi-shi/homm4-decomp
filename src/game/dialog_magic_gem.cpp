#include "precompiled.h"

#include "dialog_magic_gem.h"

#include "adv_magic_gem.h"
#include "adventure_frame.h"
#include "basic_dialog.h"
#include "bitmap_group_cache.h"
#include "bitmap_group_window.h"
#include "bitmap_layer_window.h"
#include "button_cache.h"
#include "creature_select_window.h"
#include "hero.h"
#include "interface_help.h"
#include "key_event.h"
#include "owned_adv_object.h"
#include "standard_fonts.h"
#include "text_window.h"

#include "va.h"

VA(0x006bffa0, 0x3e)
void add_to_spell_points(t_hero* hero, int amount)
{
	hero->add_bonus(k_stat_maximum_spell_points, amount);

	int spell_points = hero->get_spell_points();
	int new_spell_points = spell_points + amount;
	int maximum = hero->get_maximum_spell_points();

	if (spell_points < maximum)
	{
		if (new_spell_points > maximum)
			new_spell_points = maximum;
		hero->set_spell_points(new_spell_points);
	}
}

// The dialog would say 3 points of attack where the hero gets 6, but the only caller with a dialog never opens it.
VA(0x006bffe0, 0xc8)
void give_hero_gem_bonus(t_hero* hero, t_magic_gem_type type, t_basic_dialog* dialog)
{
	switch (type)
	{
	case k_opal_of_magic:
		add_to_spell_points(hero, 6);
		if (dialog != 0)
			dialog->add_spell_points(6);
		break;
	case k_sapphire_of_health:
		hero->add_bonus(k_stat_defense, 6);
		if (dialog != 0)
			dialog->add_defense(6);
		break;
	case k_ruby_of_offense:
		hero->add_bonus(k_stat_attack, 6);
		if (dialog != 0)
			dialog->add_attack(3);
		break;
	case k_emerald_of_speed:
		hero->add_bonus(k_stat_speed, 2);
		if (dialog != 0)
			dialog->add_speed(2);
		break;
	default:
		break;
	}
}

VA(0x006c00b0, 0x8b)
t_dialog_magic_gem::t_dialog_magic_gem(t_adventure_frame* frame)
	: t_window(k_invisible, frame), t_adventure_frame_listener(frame)
{
}

// Evidence: without a type in front, as in dialog_mana_vortex: 2002 names it as a function that returns int, but no value is
// returned. set_center_horizontal(true) as in the other dialogs of this kind; set_justification has the same code in both builds,
// but with it the inliner decides otherwise in five places. Not exact yet (98.4 %): the game computes the width of the window in
// edi and reads the right edge of the ring from the frame, with the compiler of the Chinese edition too.
VA(0x006c0250, 0x1320)
t_dialog_magic_gem::init_dialog(std::vector<t_hero*> const& heroes, t_magic_gem_type type,
                                t_stationary_adventure_object& object)
{
	t_screen_point        origin(0, 0);
	t_screen_point        position(0, 0);
	t_screen_rect         rect;
	t_bitmap_layer const* layer;
	t_window*             window;
	t_text_window*        text_window;
	t_button*             button;
	int                   i;

	m_type = type;
	m_bitmaps = k_pick_hero_bitmaps.get();
	layer = m_bitmaps->find("background");
	window = new t_bitmap_layer_window(layer, origin, this, true);

	position = m_bitmaps->find("hero_rings")->get_rect().top_left() + origin;
	m_hero_window = new t_creature_toggle_window(position, this);
	for (i = 0; i < heroes.size(); i++)
	{
		m_hero_window->add(heroes[i], false, false);
		m_hero_window->enable(i, true);
		m_hero_window->set_help_text(i, heroes[i]->get_name(false, -1));
	}
	m_hero_window->set_handler(bound_handler(*this, &t_dialog_magic_gem::hero_selection_change));
	m_hero_window->select_none();
	m_hero_window->select_first();

	t_screen_rect ring_rect = m_bitmaps->find("hero_rings")->get_rect();

	int window_width = m_hero_window->get_width();
	int ring_width = ring_rect.width();

	m_hero_window->move(ring_rect.top_left() + t_screen_point(ring_width / 2 - window_width / 2, 0));
	m_hero_index = 0;
	hero_selection_change(0, 0);

	rect = m_bitmaps->find("title")->get_rect() + origin;
	text_window = new t_text_window(get_font(18), rect, this, object.get_text("name"), t_pixel_24(0, 0, 0), false, false);
	text_window->set_center_horizontal(true);
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	m_text = object.get_text("initial");
	rect = m_bitmaps->find("text")->get_rect() + origin;
	text_window = new t_text_window(get_font(18), rect, this, m_text, t_pixel_24(0, 0, 0), false, false);
	text_window->set_center_horizontal(true);
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	t_help_block const&          help = get_help_block("shared");
	t_cached_ptr<t_bitmap_group> icons;
	std::string                  icon_name;
	std::string                  icon_text;

	icons = k_stat_icons_82.get();
	position = m_bitmaps->find("icon_frame")->get_rect().top_left() + origin;
	switch (m_type)
	{
	case k_opal_of_magic:
		icon_name = "spell_points";
		icon_text = "+6";
		break;
	case k_sapphire_of_health:
		icon_name = "melee_defense";
		icon_text = "+6";
		break;
	case k_ruby_of_offense:
		icon_name = "melee_attack";
		icon_text = "+6";
		break;
	case k_emerald_of_speed:
		icon_name = "speed";
		icon_text = "+2";
		break;
	}
	window = new t_bitmap_group_window(icons, position, icon_name, this);
	rect = m_bitmaps->find("icon_text")->get_rect() + origin;
	text_window = new t_text_window(get_font(rect.height()), rect, this, icon_text, t_pixel_24(0, 0, 0), false, false);
	text_window->set_center_horizontal(true);
	text_window->set_center_vertical(true);
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	rect = m_bitmaps->find("ok_button")->get_rect();
	button = new t_button(g_ok_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_dialog_magic_gem::close_click));
	set_help(button, help, "accept");
	button->add_hotkey(t_key_event(k_key_enter, 0));

	rect = m_bitmaps->find("cancel_button")->get_rect();
	button = new t_button(g_cancel_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_dialog_magic_gem::cancel_click));
	set_help(button, help, "cancel");
	button->add_hotkey(t_key_event(k_key_escape, 0));

	t_screen_rect parent_rect = get_parent()->get_client_rect();

	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);
}

VA(0x006c1570, 0x6e)
void t_dialog_magic_gem::hero_selection_change(t_creature_select_window* window, t_creature_stack* creature)
{
	for (int i = 0; i < m_hero_window->get_count(); i++)
	{
		if (m_hero_window->is_enabled(i) && m_hero_window->is_selected(i))
		{
			m_hero = m_hero_window->get_creature(i)->get_hero();
			m_hero_index = i;
		}
	}
}

// Only the bonus counts: neither the dialog nor the text is ever shown.
VA(0x006c15e0, 0x115)
void t_dialog_magic_gem::close_click(t_button* button)
{
	t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(0);
	std::string                   text = m_text;

	give_hero_gem_bonus(m_hero, m_type, dialog);
	m_modal_result = 1;
	close(true);
}

void t_dialog_magic_gem::cancel_click(t_button* button)
{
	m_modal_result = 0;
	close(true);
}

// Folded with t_dialog_choose_lord::close_dialog.
void t_dialog_magic_gem::close_dialog()
{
	if (is_open())
		cancel_click(0);
}
