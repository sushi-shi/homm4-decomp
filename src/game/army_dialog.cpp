#include "precompiled.h"
#include "army_dialog.h"
#include "adv_artifact_pile.h"
#include "adventure_frame.h"
#include "adventure_map.h"
// FLAGGED FOR CLEANUP (accepted for 100%): the classes whose type information and adjustors the
// original has in a known order are named here once, in that order; nothing uses these names.
class t_army_dialog;
typedef t_bound_handler_1<t_army_dialog, t_button*> t_named_class_1;
typedef t_bound_handler_3<t_army_dialog, t_creature_array_window::t_drag_drop_validate_data const&, bool&, t_handler_2<t_creature_array_window::t_drag_drop_validate_data const&, bool&> > t_named_class_2;
typedef t_bound_handler_1<t_army_dialog, t_army*> t_named_class_3;
typedef t_abstract_function_3<void, t_creature_array_window::t_drag_drop_validate_data const&, bool&, t_handler_2<t_creature_array_window::t_drag_drop_validate_data const&, bool&> > t_named_class_4;
typedef t_bound_handler_1<t_army_dialog, int> t_named_class_5;
typedef t_bound_handler<t_army_dialog> t_named_class_6;
typedef t_abstract_function_1<void, int> t_named_class_7;
typedef t_handler_base_2<t_creature_array_window::t_drag_drop_validate_data const&, bool&> t_named_class_8;
typedef t_add_3rd_handler_2<t_creature_array_window::t_drag_drop_validate_data const&, bool&, t_handler_2<t_creature_array_window::t_drag_drop_validate_data const&, bool&> > t_named_class_9;
typedef t_bound_handler_2<t_army_dialog, t_creature_array_window::t_drag_drop_validate_data const&, bool&> t_named_class_10;
typedef t_abstract_function_2<void, t_creature_array_window::t_drag_drop_validate_data const&, bool&> t_named_class_11;
#include "adventure_map_window.h"
#include "adventure_tile.h"
#include "army.h"
#include "army_list_window.h"
#include "bitmap_layer.h"
#include "button.h"
#include "creature_array_window.h"
#include "creature_stack.h"
#include "drag_creature.h"
#include "external_string.h"
#include "flag_guard.h"
#include "handler.h"
#include "interface_help.h"
#include "player.h"

#include <map>

namespace
{
	// Dead in retail (never read).
	DATA_AT(0x00a54400)
	int k_max_army_windows = 5;
}

// Dead in retail (never used).
DATA_AT(0x00a99b88)
static t_external_string const k_text_army_right_click_text("army_right_click_text.misc");

VA(0x00527e70, 0x5fa)
t_army_dialog::t_army_dialog(t_army* army, t_army* other_army, t_adventure_frame* frame, int slot)
	: t_army_dialog_base(army, other_army, frame, slot)
{
	m_main_army = army;
	m_army = other_army;
	m_is_closing = false;
	m_is_closing_creature_windows = false;
	create_buttons();
	setup_temp_army();
	create_creature_windows();
	check_for_allied_and_graveyard();
	create_icons();
	create_text_boxes();

	t_help_block const& help = get_help_block("army_screen");

	m_army_up_button = create_button("army_up", 0);
	m_army_up_button->set_click_handler(bound_handler(*this, &t_army_dialog::army_up_clicked));
	set_help(m_army_up_button, help, "click_army_up");
	m_army_up_button->add_hotkey(t_key_event(k_key_page_up));
	m_army_down_button = create_button("army_down", 0);
	m_army_down_button->set_click_handler(bound_handler(*this, &t_army_dialog::army_down_clicked));
	set_help(m_army_down_button, help, "click_army_down");
	m_army_down_button->add_hotkey(t_key_event(k_key_page_down));

	t_screen_rect rect = m_bitmaps->find("army_list")->get_rect();

	m_army_list = new t_army_list_window(rect, this, true);
	m_army_list->set_select_handler(bound_handler(*this, &t_army_dialog::select_army));
	m_army_list->set_limit_handler(bound_handler(*this, &t_army_dialog::update_scroll_buttons));
	m_army_list->set_army_array(m_main_army->get_map()->get_local_player().get_armies());
	m_army_list->select_army(m_main_army);
	if (slot < 0)
		select_leader();
	else
		m_creature_window->select_creature(slot);
}

VA(0x00528c50, 0x16)
void t_army_dialog::army_down_clicked(t_button* button)
{
	m_army_list->move_list(1);
}

VA(0x00528c70, 0x16)
void t_army_dialog::army_up_clicked(t_button* button)
{
	m_army_list->move_list(-1);
}

// An army that stands alone gets an empty one next to it, if there is space on the map.
VA(0x00528c90, 0x1eb)
void t_army_dialog::setup_temp_army()
{
	// Chosen for the match, not proven: the debug build tests one bool of the dialog here. Which of
	// its two flags for the closing it is, is not known.
	assert(!m_is_closing);
	if (m_army != 0)
		return;
	if (m_main_army->get_owner() == 0 || !m_main_army->get_owner()->can_create_army() || m_main_army->is_graveyard())
		return;

	t_adv_map_point position;

	m_temp_army = new t_army;
	m_temp_army->get_creatures().clear();
	m_temp_army->set_owner(m_main_army->get_owner_number());
	if (!m_main_army->find_adjacent_space(position, *m_main_army, false, 0))
		return;
	m_army = m_temp_army;
	m_temp_army_position = position;
}

// The cost of a step onto the cell of each army, for the creatures that come to it; half as much
// again if the step is diagonal.
VA(0x00528e80, 0x1c8)
void t_army_dialog::get_transfer_costs(int& creature_cost, int& army_cost) const
{
	if (m_army == 0 || m_main_army->is_graveyard() || m_army->is_graveyard())
	{
		creature_cost = 0;
		army_cost = 0;
		return;
	}

	t_adventure_map*        map = m_main_army->get_map();
	t_level_map_point_2d    position = m_main_army->get_position();
	t_adventure_tile const& tile = (*map)[position];
	t_terrain_type          terrain = tile.get_terrain();
	t_level_map_point_2d    army_position;

	if (m_army == m_temp_army.get())
		army_position = m_temp_army_position;
	else
		army_position = m_army->get_position();

	t_adventure_tile const& army_tile = (*map)[army_position];
	t_terrain_type          army_terrain = army_tile.get_terrain();

	creature_cost = get_terrain_cost(terrain);
	army_cost = get_terrain_cost(army_terrain);
	if (position.row != army_position.row && position.column != army_position.column)
	{
		creature_cost += creature_cost >> 1;
		army_cost += army_cost >> 1;
	}
}

VA(0x00529050, 0x3f6)
void t_army_dialog::close_creature_windows()
{
	t_counted_ptr<t_army_dialog> self(this);
	t_flag_guard                 guard(m_is_closing_creature_windows);

	cancel_drag();

	t_army* new_army = m_frame->create_army(m_main_army, m_army, m_temp_army);

	if (new_army == 0 && m_army != 0)
	{
		t_army_map::iterator it = m_other_armies.find(m_army);

		if (it != m_other_armies.end())
			m_other_armies.erase(it);
	}
	if (!m_frame->update_army(m_main_army))
	{
		t_army_map::iterator it = m_other_armies.find(m_main_army);

		if (it != m_other_armies.end())
			m_other_armies.erase(it);
		m_main_army = 0;
	}
	if (m_main_army != 0)
		m_other_armies[m_main_army] = new_army;
	if (new_army != 0)
		m_other_armies[new_army] = m_main_army;
	t_army_dialog_base::close_creature_windows();
	m_army = new_army;
	if (new_army != 0)
	{
		t_adventure_map_window* window = m_frame->get_map_window();

		window->check_enemy_attack(new_army, bound_handler(*this, &t_army_dialog::enemy_attack_handler));
		if (m_frame == 0 || m_frame->get_map() == 0 || m_frame->get_map()->is_game_over())
			return;
	}

	t_adventure_map* map = m_frame->get_map();

	if (m_army != 0 && m_army->get_owner_number() == map->get_local_player_number())
		m_frame->select_army(m_army);
	else if (m_main_army != 0 && m_main_army->get_owner_number() == map->get_local_player_number())
		m_frame->select_army(m_main_army);
	m_temp_army = 0;
}

VA(0x00529450, 0x22f)
void t_army_dialog::select_army(t_army* army)
{
	t_counted_ptr<t_army>        new_army(army);
	t_counted_ptr<t_army_dialog> self(this);

	close_creature_windows();
	if (!is_open())
		return;
	if (new_army->empty())
	{
		new_army = m_main_army;
		if (new_army == 0)
			new_army = m_army;
	}
	m_main_army = new_army;
	m_creatures = m_main_army;

	t_army_map::iterator it = m_other_armies.find(m_main_army);

	if (it == m_other_armies.end())
		m_army = 0;
	else
		m_army = it->second;
	setup_temp_army();
	create_creature_windows();
	m_army_list->update();
	m_army_list->select_army(m_main_army);

	t_adventure_map* map = m_frame->get_map();

	if (m_main_army != 0 && m_main_army->get_owner_number() == map->get_local_player_number())
		m_frame->select_army(m_main_army);
	check_for_allied_and_graveyard();
	m_creature_window->select_leader();
}

// Between a grave and an army only the dead may be moved.
VA(0x00529680, 0xe0)
void t_army_dialog::validate_graveyard_drag_drop(
	t_creature_array_window::t_drag_drop_validate_data const& data, bool& is_valid)
{
	t_drag_creature* drag = dynamic_cast<t_drag_creature*>(data.object);

	if (drag != 0)
	{
		t_creature_array_window* window; // of the army that lives
		t_creature_array_window* grave_window;

		if (m_main_army->is_graveyard())
		{
			window = m_army_window;
			grave_window = m_creature_window;
		}
		else
		{
			window = m_creature_window;
			grave_window = m_army_window;
		}
		if (drag->get_source_window() == data.window)
		{
			is_valid = true;
			return;
		}
		if (drag->get_drag_source() == window)
		{
			if (drag->get_data()->is_dead())
				is_valid = true;
			else
				is_valid = false;
			return;
		}
		// Evidence: the debug build has the other window and an assertion here; its text and the
		// names of the two windows are ours.
		assert(drag->get_source_window() == grave_window);

		t_creature_stack const& stack = (*data.window->get_army())[data.slot];

		if (stack.get_number() <= 0 || stack.is_dead())
			is_valid = true;
		else
			is_valid = false;
		return;
	}
	is_valid = true;
}

VA(0x00529760, 0x9a)
void t_army_dialog::validate_allied_graveyard_drag_drop(
	t_creature_array_window::t_drag_drop_validate_data const& data, bool& is_valid,
	t_handler_2<t_creature_array_window::t_drag_drop_validate_data const&, bool&> handler)
{
	is_valid = true;
	validate_graveyard_drag_drop(data, is_valid);
	if (!is_valid)
		return;
	handler(data, is_valid);
}

VA(0x00529800, 0x289)
void t_army_dialog::check_for_allied_and_graveyard()
{
	bool has_graveyard = (m_main_army.get() != 0 && m_main_army->is_graveyard())
	                  || (m_army != 0 && m_army->is_graveyard());

	if (check_for_allied())
	{
		if (has_graveyard)
		{
			if (m_army_window)
			{
				t_handler_2<t_creature_array_window::t_drag_drop_validate_data const&, bool&> handler =
					m_army_window->get_drag_validate_handler();

				m_army_window->set_drag_validate_handler(add_3rd_argument(
					bound_handler(*this, &t_army_dialog::validate_allied_graveyard_drag_drop), handler));
			}
			if (m_creature_window)
			{
				t_handler_2<t_creature_array_window::t_drag_drop_validate_data const&, bool&> handler =
					m_creature_window->get_drag_validate_handler();

				m_creature_window->set_drag_validate_handler(add_3rd_argument(
					bound_handler(*this, &t_army_dialog::validate_allied_graveyard_drag_drop), handler));
			}
		}
	}
	else if (has_graveyard)
	{
		if (m_army_window)
			m_army_window->set_drag_validate_handler(
				bound_handler(*this, &t_army_dialog::validate_graveyard_drag_drop));
		if (m_creature_window)
			m_creature_window->set_drag_validate_handler(
				bound_handler(*this, &t_army_dialog::validate_graveyard_drag_drop));
	}
}

VA(0x00529b30, 0xb4)
void t_army_dialog::get_artifact_pile_position(t_adv_map_point& point, t_counted_ptr<t_adv_artifact_pile>& pile)
{
	if (m_selected_army == m_temp_army.get())
		point = m_temp_army_position;
	else
		point = m_selected_army->get_position();
	t_adv_artifact_pile::is_good_creation_point(point, pile, m_main_army->get_map());
}

// 1: the first army is in sight, 2: the last one is.
VA(0x00529bf0, 0x32)
void t_army_dialog::update_scroll_buttons(int limits)
{
	assert(m_army_up_button && m_army_down_button);
	m_army_up_button->set_visible(!(limits & 1));
	m_army_down_button->set_visible(!(limits & 2));
}

VA(0x00529c30, 0x17f)
void t_army_dialog::drop_graveyard_artifacts()
{
	t_player* player = &m_frame->get_map()->get_local_player();

	if (m_main_army.get() != 0 && m_main_army->is_graveyard())
		t_adv_artifact_pile::drop_graveyard_artifacts(*m_main_army, player);
	if (m_army != 0 && m_army->is_graveyard())
		t_adv_artifact_pile::drop_graveyard_artifacts(*m_army, player);
	for (t_army_map::iterator it = m_other_armies.begin(); it != m_other_armies.end(); it++)
	{
		if (it->first.get() != 0 && it->first->is_graveyard())
			t_adv_artifact_pile::drop_graveyard_artifacts(*it->first, player);
		if (it->second.get() != 0 && it->second->is_graveyard())
			t_adv_artifact_pile::drop_graveyard_artifacts(*it->second, player);
	}
}

VA(0x00529db0, 0x6b)
void t_army_dialog::on_close()
{
	t_flag_guard guard(m_is_closing);

	t_army_dialog_base::on_close();
	if (m_frame != 0)
	{
		drop_graveyard_artifacts();
		m_frame->update();
	}
}

VA(0x00529e20, 0x159)
void t_army_dialog::trigger_events()
{
	t_counted_ptr<t_adventure_map> map(m_frame->get_map());
	t_army_map::iterator           it;

	for (it = m_other_armies.begin(); it != m_other_armies.end(); it++)
	{
		if (it->first.get() != 0)
			it->first->trigger_events();
		if (map->is_game_over())
			return;
		if (it->second.get() != 0)
			it->second->trigger_events();
		if (map->is_game_over())
			return;
	}
}

VA(0x00529f80, 0x7b)
void t_army_dialog::set_enemy_attack_handler(t_handler handler)
{
	m_enemy_attack_handler = handler;
}

VA(0x0052a000, 0x21)
void t_army_dialog::enemy_attack_handler()
{
	m_enemy_attack_handler();
	close();
}

// The adventure frame tells that an army changed.
VA(0x0052a030, 0x7b)
void t_army_dialog::on_armies_changed()
{
	if (!is_open() || m_is_closing || m_is_closing_creature_windows)
		return;
	if (m_main_army != 0 && m_main_army->is_on_map() && m_main_army->get_information_level() >= k_mastery_grandmaster)
	{
		t_army_dialog_base::on_armies_changed();
		m_army_list->update();
	}
	else
		close();
}
