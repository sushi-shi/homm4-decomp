#include "precompiled.h"
#include "dialog_garrison.h"

#include <assert.h>
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "army.h"
#include "army_dialog_garrison.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button.h"
// FLAGGED FOR CLEANUP (accepted for 100%): nothing uses these names. With them the type
// information and the adjustors of this file stand in the original's order.
extern int q_1_name, q_2_name, q_3_name, q_4_name, q_5_name;
#include "button_cache.h"
#include "creature_array.h"
#include "creature_array_window.h"
#include "creature_stack.h"
#include "debug_message.h"
#include "drag_creature.h"
#include "external_string.h"
#include "foreign_creature_array_window_controls.h"
#include "handler.h"
#include "interface_help.h"
#include "minimum_maximum.h"
#include "ownable_garrisonable_adv_object.h"
#include "player.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "tile_size.h"
#include "toggle_button.h"

#include <iostream>

// Evidence: the places of the asserts and the lengths of their conditions are those of the debug
// build, the words are ours.

namespace
{
	DATA_AT(0x00ab9210)
	t_external_string const k_hot_key_split_creatures("split_creatures.hot_keys");
}

DATA_AT(0x00ab9208)
t_bitmap_group_cache k_garrison_bitmaps("dialog.garrison");

VA(0x006b6a60, 0x9f)
t_dialog_garrison::t_dialog_garrison(t_adventure_frame* frame)
	: t_window(k_invisible, frame), t_adventure_frame_listener(frame)
{
}

VA(0x006b6c60, 0x7a3)
void t_dialog_garrison::init_dialog(t_army* army, t_ownable_garrisonable_adv_object* garrison, std::string const& title,
                                    std::string const& message)
{
	t_screen_point origin(0, 0);
	t_screen_rect  rect;

	m_army = army;
	m_garrison = garrison;
	m_bitmaps = k_garrison_bitmaps.get();

	t_bitmap_layer* layer = m_bitmaps->find("background");
	// Dead in retail (never read). The name is ours.
	t_window* background = new t_bitmap_layer_window(layer, origin, this);

	create_garrison_window();
	rect = m_bitmaps->find("title")->get_rect() + origin;

	t_text_window* window = new t_text_window(get_font(20), rect, this, title, t_pixel_24(0, 0, 0));

	window->set_center_horizontal();
	window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	rect = m_bitmaps->find("text")->get_rect() + origin;
	window = new t_text_window(get_font(18), rect, this, message, t_pixel_24(0, 0, 0));
	window->set_center_horizontal();
	window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	t_help_block const& help = get_help_block("shared");

	rect = m_bitmaps->find("ok_button")->get_rect();

	t_button* button = new t_button(g_ok_button.get(), rect.top_left(), this, "");

	button->set_click_handler(bound_handler(*this, &t_dialog_garrison::close_click));
	set_help(button, help, "ok");
	button->add_hotkey(t_key_event(k_key_enter));

	t_screen_rect parent_rect = get_parent()->get_client_rect();

	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);
}

VA(0x006b7410, 0xecf)
void t_dialog_garrison::create_garrison_window()
{
	t_adventure_map*                  map = m_garrison->get_map();
	int                               player_number = map->get_local_player_number();
	t_counted_ptr<t_button>           move_up_button;
	t_counted_ptr<t_button>           move_down_button;
	t_screen_point                    position;
	t_screen_rect                     rect = m_bitmaps->find("garrison_rings")->get_rect();
	t_creature_array_window::t_layout layout;

	position = rect.top_left();
	position.y += 72; // the garrison stands above it
	m_army_window = 0;
	if (m_army.get())
		m_army_is_new = false;
	else
	{
		m_army_is_new = true;
		if (map->get_local_player().can_create_army() && !m_garrison->empty())
		{
			m_army = new t_army;
			m_army->get_creatures().clear();
			m_army->set_owner(m_garrison->get_owner_number());

			t_adv_map_point point;

			if (!m_garrison->find_adjacent_space(point, *m_army))
				m_army = 0;
		}
	}
	if (m_army.get())
	{
		m_army_window = new t_creature_array_window(position, &m_army->get_creatures(), t_creature_array_window::k_layout_lower, 0,
		                                            this, m_frame, true);
		m_army_window->set_double_click_handler(bound_handler(*this, &t_dialog_garrison::creature_double_click));
		layout = t_creature_array_window::k_layout_upper;

		t_screen_rect button_rect = m_bitmaps->find("split_button")->get_rect();

		m_split_button = new t_toggle_button(g_divide_button.get(), button_rect.top_left(), this, false, "");
		m_split_button->add_hotkey(t_key_event(k_hot_key_split_creatures.c_str()[0]));
		button_rect = m_bitmaps->find("move_up")->get_rect();
		move_up_button = new t_button(k_move_up_button.get(), button_rect.top_left(), this, "");
		move_up_button->set_click_handler(bound_handler(*this, &t_dialog_garrison::move_up_clicked));
		button_rect = m_bitmaps->find("move_down")->get_rect();
		move_down_button = new t_button(k_move_garrison_down_button.get(), button_rect.top_left(), this, "");
		move_down_button->set_click_handler(bound_handler(*this, &t_dialog_garrison::move_down_clicked));
	}
	else
	{
		t_screen_point  origin(0, 0);
		t_bitmap_layer* layer = m_bitmaps->find("Single_Row_Background");

		if (layer != 0)
			new t_bitmap_layer_window(layer, origin, this);
		layout = t_creature_array_window::k_layout_single;

		t_screen_rect button_rect = m_bitmaps->find("single_split_button")->get_rect();

		m_split_button = new t_toggle_button(g_divide_single_button.get(), button_rect.top_left(), this, false, "");
	}
	m_split_button->set_click_handler(bound_handler(*this, &t_dialog_garrison::split_clicked));
	m_garrison_window = new t_creature_array_window(rect.top_left(), m_garrison, layout, 0, this, m_frame, true);
	m_garrison_window->set_double_click_handler(bound_handler(*this, &t_dialog_garrison::creature_double_click));

	int army_owner = player_number;

	if (m_army.get())
	{
		m_garrison_window->link_selection(m_army_window);
		army_owner = m_army->get_owner_number();
		assert(army_owner == player_number);
	}
	// If one of the two belongs to an ally, the player can only add creatures to it.
	if (m_garrison->get_owner_number() != player_number || army_owner != player_number || !m_frame->can_act())
	{
		setup_foreign_creature_array_window_controls(*map, m_garrison_window);
		if (m_army.get())
			setup_foreign_creature_array_window_controls(*map, m_army_window);
		if (move_down_button.get())
			move_down_button->enable(m_garrison->get_owner_number() == player_number && m_frame->can_act());
		if (move_up_button.get())
			move_up_button->enable(army_owner == player_number && m_frame->can_act());
	}
	else if (!m_garrison->can_remove_garrison())
	{
		if (m_army.get())
		{
			m_army_window->set_drag_validate_handler(bound_handler(*this, &t_dialog_garrison::check_drag_drop));
			m_army_window->set_split_min_max_handler(bound_handler(*this, &t_dialog_garrison::check_split));
		}
		m_garrison_window->set_drag_validate_handler(bound_handler(*this, &t_dialog_garrison::check_drag_drop));
		m_garrison_window->set_split_min_max_handler(bound_handler(*this, &t_dialog_garrison::check_split));
		if (move_down_button.get())
			move_down_button->enable(false);
	}
	if (m_army_window.get() && !m_army_is_new)
		m_army_window->select_first();
	else
		m_garrison_window->select_first();
}

VA(0x006b8360, 0x304)
void t_dialog_garrison::close_click(t_button* button)
{
	t_counted_ptr<t_window> reference(this);
	bool                    is_closed = false;

	if (m_army.get())
	{
		if (m_army_is_new && !m_army->get_creatures().empty())
		{
			t_adv_map_point point;

			if (m_garrison->find_adjacent_space(point, *m_army))
			{
				close();
				is_closed = true;

				t_counted_ptr<t_adventure_map> map = m_frame->get_map();

				m_army->place(*map, point);
				m_army->update_state();
				m_frame->update_armies();
				if (!m_army->is_graveyard() && m_army->get_owner() != 0 && !m_army->get_owner()->is_computer())
					m_frame->select_army(m_army);
				m_army->trigger_events();
				if (map->is_game_over())
					return;
			}
			else
			{
				// The text is ours.
				DEBUG_MESSAGE("no space for the army beside the garrison\n");
				m_garrison_window->merge(m_army_window, true, true, true);
			}
		}
		m_frame->update_army(m_army);
	}
	if (!is_closed)
		close();
	m_garrison->update_state();
	if (m_army.get())
	{
		t_adventure_map_window* window = m_frame->get_map_window();

		window->check_enemy_attack(m_army, t_handler());
	}
}

VA(0x006b8670, 0x15)
void t_dialog_garrison::close_dialog()
{
	if (!is_open())
		return;
	close_click(0);
}

// Only for a garrison that has to stay: creatures of the army can join it, heroes cannot, and
// nothing comes out.
VA(0x006b8690, 0xdc)
void t_dialog_garrison::check_drag_drop(t_creature_array_window::t_drag_drop_validate_data const& data, bool& is_valid)
{
	t_drag_creature* drag = dynamic_cast<t_drag_creature*>(data.object);

	if (drag != 0)
	{
		if (drag->get_source_window() == data.window)
		{
			is_valid = true;
			return;
		}
		if (drag->get_drag_source() == m_garrison_window)
		{
			is_valid = false;
			return;
		}
		assert(drag->get_source_window() == m_army_window);
		if (drag->get_data()->get_hero() != 0)
		{
			is_valid = false;
			return;
		}

		t_creature_stack const& stack = (*data.window->get_army())[data.slot];

		if (stack.get_number() > 0 && stack.get_creature_type() != drag->get_data()->get_creature_type())
		{
			is_valid = false;
			return;
		}
		is_valid = true;
		return;
	}
	assert(drag != 0);
	is_valid = true;
}

// The stack in a garrison that has to stay does not become smaller.
VA(0x006b8770, 0xb3)
void t_dialog_garrison::check_split(t_creature_array_window::t_split_min_max_data& data)
{
	if (data.source == m_garrison && !m_garrison->can_remove_garrison())
		*data.source_minimum = maximum(1, (*data.source)[data.source_slot].get_number());
	if (data.dest == m_garrison && !m_garrison->can_remove_garrison())
		*data.dest_minimum = maximum(1, (*data.dest)[data.dest_slot].get_number());
}

VA(0x006b8830, 0xe0)
void t_dialog_garrison::creature_double_click(t_creature_array_window* window, int slot)
{
	t_counted_ptr<t_army_dialog_garrison> dialog(
		new t_army_dialog_garrison(m_garrison, m_army, m_frame, window->get_army(), slot));

	dialog->run_modal();
	m_garrison_window->update();
	if (m_army_window.get())
		m_army_window->update();
}

VA(0x006b8910, 0x63)
void t_dialog_garrison::move_down_clicked(t_button* button)
{
	t_adventure_map* map = m_garrison->get_map();
	int              player_number = map->get_local_player_number();

	assert(m_garrison->can_remove_garrison());
	assert(m_garrison->get_owner_number() == player_number);
	assert(m_army != 0);

	int owner = m_army->get_owner_number();

	m_army_window->merge(m_garrison_window, true, owner == player_number, owner == player_number);
}

VA(0x006b8980, 0x81)
void t_dialog_garrison::move_up_clicked(t_button* button)
{
	t_adventure_map* map = m_garrison->get_map();
	int              player_number = map->get_local_player_number();
	int              owner = m_garrison->get_owner_number();
	bool             can_remove = m_garrison->can_remove_garrison();

	m_garrison_window->merge(m_army_window, true, can_remove && owner == player_number,
	                         can_remove && owner == player_number);
}

VA(0x006b8a10, 0x126)
void t_dialog_garrison::split_clicked(t_button* button)
{
	if (button->is_pressed())
	{
		m_garrison_window->set_divide_mode(bound_handler(*this, &t_dialog_garrison::cancel_divide_mode));
		if (m_army_window != 0)
			m_army_window->set_divide_mode(bound_handler(*this, &t_dialog_garrison::cancel_divide_mode));
	}
	else
		cancel_divide_mode();
}

VA(0x006b8b40, 0x2c)
void t_dialog_garrison::cancel_divide_mode()
{
	m_split_button->set_pressed(false);
	m_garrison_window->cancel_divide_mode();
	if (m_army_window != 0)
		m_army_window->cancel_divide_mode();
}
