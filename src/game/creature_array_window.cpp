#include "precompiled.h"
#include "creature_array_window.h"
#include "abbreviate_number.h"
#include "artifact.h"
#include "basic_dialog.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "bitmap_layer_window.h"
#include "creature.h"
#include "creature_rings.h"
#include "creature_stack.h"
#include "drag_artifact.h"
#include "drag_creature.h"
#include "external_string.h"
#include "font.h"
#include "format_string.h"
#include "hero.h"
#include "mouse_event.h"
#include "portrait_size.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "split_creatures_dialog.h"
#include "standard_fonts.h"

DATA_AT(0x00aafcb8)
t_bitmap_group_cache g_divide_cursor("cursor.split");
DATA_AT(0x00aafcb0)
t_bitmap_group_cache g_creature_rings("creature_rings");

namespace
{
	// The place of a creature: it takes what is dropped there and starts to drag.
	class t_drop_target : public t_window
	{
	public:
		t_drop_target(t_screen_rect const& rect, t_creature_array_window* window, int slot);

		virtual bool accept_drag(t_drag_object* object, t_mouse_event const& event);
		virtual void drag_event(t_mouse_event const& event);
		virtual void left_button_down(t_mouse_event const& event);
		virtual void left_button_up(t_mouse_event const& event);
		virtual void left_double_click(t_mouse_event const& event);
		virtual void mouse_leaving(t_window* old_window, t_window* new_window, t_mouse_event const& event);
		virtual void mouse_move(t_mouse_event const& event);

	protected:
		void select();

		t_creature_array_window* m_window;
		int                      m_slot;
	}; // SIZE(t_drop_target, 0xcc)
}

t_drop_target::t_drop_target(t_screen_rect const& rect, t_creature_array_window* window, int slot)
	: t_window(rect, k_transparent, window)
{
	assert(window != NULL);
	m_window = window;
	m_slot = slot;
}

VA(0x00642f80, 0x29d)
bool t_drop_target::accept_drag(t_drag_object* object, t_mouse_event const& event)
{
	t_counted_ptr<t_drag_creature> creature = dynamic_cast<t_drag_creature*>(object);

	if (creature != NULL)
	{
		if (m_window->is_valid_drag_drop(creature, m_slot))
		{
			m_window->accept_creature_drag(creature, m_slot);
			return true;
		}
		return false;
	}

	t_counted_ptr<t_drag_artifact> artifact = dynamic_cast<t_drag_artifact*>(object);

	if (artifact != NULL)
	{
		if (m_window->is_valid_drag_drop(artifact, m_slot))
		{
			m_window->accept_artifact_drag(artifact, m_slot);
			return true;
		}
		return false;
	}
	return t_window::accept_drag(object, event);
}

VA(0x00643220, 0x153)
void t_drop_target::left_button_down(t_mouse_event const& event)
{
	select();
}

void t_drop_target::left_button_up(t_mouse_event const& event)
{
}

VA(0x00643380, 0x6f)
void t_drop_target::left_double_click(t_mouse_event const& event)
{
	if (dynamic_cast<t_drag_creature*>(get_drag_object()) != NULL)
		return;

	t_creature_array* army = m_window->get_army();

	if (army == NULL || (*army)[m_slot].get_number() == 0)
		return;
	m_window->double_click(m_slot);
}

void t_drop_target::select()
{
	if (dynamic_cast<t_drag_creature*>(get_drag_object()) != NULL)
		return;

	t_creature_array* army = m_window->get_army();

	if (army == NULL || (*army)[m_slot].get_number() == 0)
		return;
	m_window->select_creature(m_slot);
}

VA(0x006433f0, 0x6f)
void t_drop_target::mouse_move(t_mouse_event const& event)
{
	t_drag_creature* creature = dynamic_cast<t_drag_creature*>(get_drag_object());

	if (creature != NULL && m_window->is_valid_drag_drop(creature, m_slot))
		m_window->set_highlight(m_slot, true);
}

// Retail bug: it darkens the ring that the dragged creature came from, too. If the creature goes
// back there, it is still selected, but its ring stays dark.
VA(0x00643460, 0x6f)
void t_drop_target::mouse_leaving(t_window* old_window, t_window* new_window, t_mouse_event const& event)
{
	t_drag_creature* creature = dynamic_cast<t_drag_creature*>(get_drag_object());

	if (creature != NULL && m_window->is_valid_drag_drop(creature, m_slot))
		m_window->set_highlight(m_slot, false);
}

// With Shift, or in divide mode, a copy of the stack is dragged, and the creatures stay where they
// are until the player has said how many of them go. Otherwise the stack itself leaves its place,
// as a single creature always does.
VA(0x006434d0, 0x29d)
void t_drop_target::drag_event(t_mouse_event const& event)
{
	if (!m_window->get_allow_drags())
		return;

	t_creature_array* army = m_window->get_army();

	if (army == NULL)
		return;

	t_creature_stack& stack = (*army)[m_slot];

	if (stack.get_number() == 0)
		return;

	bool                            split = (event.shift_key || m_window->in_divide_mode()) && stack.get_number() > 1;
	t_counted_ptr<t_creature_stack> dragged;

	if (split)
	{
		dragged = new t_creature(stack.get_creature()->get_creature_type(), stack.get_number());
		dragged->copy_bonuses(stack);
		dragged->set_raw_adventure_movement(stack.get_raw_adventure_movement_left());
	}
	else
	{
		dragged = new t_creature_stack;
		army->swap(dragged, m_slot);
		m_window->update(true);
		m_window->changed(k_creature_array_change_dragged);
	}

	t_drag_creature* drag =
		new t_drag_creature(dragged, m_window, m_slot, m_window->get_transfer_charge(m_slot), split);

	m_window->cancel_divide_mode();
	begin_drag(drag);
}

t_creature_array_window::t_linked_windows::t_linked_windows(t_creature_array_window* window)
{
	m_windows.push_back(window);
}

VA(0x00643810, 0x108)
void t_creature_array_window::t_linked_windows::merge_window_into_list(t_creature_array_window* window)
{
	t_counted_ptr<t_linked_windows> other = window->m_linked_windows;
	t_list::iterator                i = other->m_windows.begin();

	while (i != other->m_windows.end())
	{
		assert((*i)->m_linked_windows == other);
		(*i)->m_linked_windows = this;
		m_windows.push_back(*i);
		i = other->m_windows.erase(i);
	}
}

void t_creature_array_window::t_linked_windows::on_destroy_window(t_creature_array_window* window)
{
	t_list::iterator i;

	for (i = m_windows.begin(); i != m_windows.end(); i++)
	{
		assert((*i)->m_linked_windows.get() == this);
		if (*i == window)
		{
			m_windows.erase(i);
			return;
		}
	}
	assert(false);
}

VA(0x00643920, 0x94)
void t_creature_array_window::t_linked_windows::unselect_all_linked(t_creature_array_window* window)
{
	t_list::iterator i;

	for (i = m_windows.begin(); i != m_windows.end(); i++)
	{
		assert((*i)->m_linked_windows.get() == this);
		if (*i != window)
			(*i)->select_creature(t_creature_array::k_no_slot);
	}
}

DATA_AT(0x00a64428)
static char const* k_ring_names[k_ring_rows][k_ring_columns] = {
	{ "top_left", "top", "top_right" },
	{ "left", "middle", "right" },
	{ "bottom_left", "bottom", "bottom_right" }
};

// The picture around each place, for the four layouts. The places stand so:
//
//   single, upper, lower    0 1 2 3 4 5 6
//
//   columns                 0 2 4 6
//                           1 3 5
//
DATA_AT(0x00984b50)
static t_ring_place const k_ring_places[][t_creature_array::k_size] = {
	{ { 1, 0 }, { 1, 1 }, { 1, 1 }, { 1, 1 }, { 1, 1 }, { 1, 1 }, { 1, 2 } },
	{ { 0, 0 }, { 0, 1 }, { 0, 1 }, { 0, 1 }, { 0, 1 }, { 0, 1 }, { 0, 2 } },
	{ { 2, 0 }, { 2, 1 }, { 2, 1 }, { 2, 1 }, { 2, 1 }, { 2, 1 }, { 2, 2 } },
	{ { 0, 0 }, { 2, 0 }, { 0, 1 }, { 2, 1 }, { 0, 1 }, { 2, 2 }, { 1, 2 } }
};

// Evidence: `ring_position` stands in front of the rectangle. Only then is the first operator+ the
// one that calls the other, so that its operator+= stays a call while that of `ring_offset` is
// copied, as in the game and in the program 1.0, where this function has 15 tuples less. The names
// of the locals are ours; they put every local where the debug build has it in the frame, and the
// last loop has a counter of its own there.
VA(0x006439c0, 0xf78)
t_creature_array_window::t_creature_array_window(t_screen_point const& point, t_creature_array* army, t_layout layout,
                                                 int transfer_cost, t_window* parent, t_adventure_frame* frame,
                                                 bool accepts_others, bool allow_drags)
	: t_window(t_screen_rect(point.x, point.y, point.x, point.y), k_invisible, parent), m_army(army)
{
	m_rings = g_creature_rings.get();
	m_transfer_cost = transfer_cost;
	m_in_divide_mode = false;
	m_selected_slot = t_creature_array::k_no_slot;
	m_accepts_others = accepts_others;
	m_allow_drags = allow_drags;
	m_selects_many = false;
	m_split_can_be_interrupted = true;
	m_frame = frame;
	m_linked_windows = new t_linked_windows(this);

	t_screen_point        ring_position;
	std::string           ring_name;
	t_bitmap_layer const* ring_images[k_ring_rows][k_ring_columns];
	t_bitmap_layer const* highlight_images[k_ring_rows][k_ring_columns];
	t_bitmap_layer const* disabled_images[k_ring_rows][k_ring_columns];
	int                   row;
	int                   column;

	for (row = 0; row < k_ring_rows; row++)
	{
		for (column = 0; column < k_ring_columns; column++)
		{
			ring_name = k_ring_names[row][column];
			ring_images[row][column] = m_rings->find(ring_name);
			ring_name += "_highlight";
			highlight_images[row][column] = m_rings->find(ring_name);
			ring_name = k_ring_names[row][column];
			ring_name += "_disabled";
			disabled_images[row][column] = m_rings->find(ring_name);
		}
	}

	t_screen_rect         portrait_rect = m_rings->find("portrait")->get_rect();
	t_screen_point        portrait_position = portrait_rect.top_left(); // Dead in retail (never read)
	t_screen_point        ring_offset;
	t_bitmap_layer const* inset = m_rings->find("inset");
	t_bitmap_layer const* inset_text = m_rings->find("inset_text");
	t_bitmap_layer const* mana_bar = m_rings->find("mana_bar");
	t_bitmap_layer const* mana_bar_border = m_rings->find("mana_bar_border");
	t_bitmap_layer const* health_bar = m_rings->find("health_bar");
	t_bitmap_layer const* health_bar_border = m_rings->find("health_bar_border");
	t_screen_point        inset_origin = inset->get_rect().top_left();
	t_screen_rect         text_rect = inset_text->get_rect() - inset_origin;
	t_cached_ptr<t_font>  number_font = get_font(text_rect.height());
	int                   slot;
	int                   i;

	ring_position.x = 0;
	ring_position.y = 0;
	for (slot = 0; slot < t_creature_array::k_size; slot++)
	{
		row = k_ring_places[layout][slot].row;
		column = k_ring_places[layout][slot].column;

		t_creature_windows&   window = m_windows[slot];
		t_bitmap_layer const* ring = ring_images[row][column];
		t_window*             target;

		ring_offset = -ring->get_rect().top_left();
		target = new t_drop_target(ring_position + portrait_rect + ring_offset, this, slot);

		window.m_portrait =
			new t_bitmap_layer_cache_window(t_cached_ptr<t_bitmap_layer>(), t_screen_point(0, 0), target, true);
		window.m_ring = new t_bitmap_layer_window(ring, ring_position + ring_offset, this);
		window.m_highlight =
			new t_bitmap_layer_window(highlight_images[row][column], ring_position + ring_offset, this);
		window.m_highlight->set_visible(false);
		window.m_disabled =
			new t_bitmap_layer_window(disabled_images[row][column], ring_position + ring_offset, this);
		window.m_disabled->set_visible(false);
		window.m_inset = new t_bitmap_layer_window(inset, ring_position + ring_offset, this);
		window.m_inset->set_visible(false);
		window.m_number =
			new t_text_window(number_font, text_rect, window.m_inset, "", t_pixel_24(0, 0, 0));
		window.m_number->set_center_horizontal();
		window.m_number->set_drop_shadow(true, t_pixel_24(200, 200, 200));
		window.m_mana.create(mana_bar, mana_bar_border, -inset_origin, window.m_inset);
		window.m_health.create(health_bar, health_bar_border, -inset_origin, window.m_inset);
		window.m_transfer_charge = 0;
		if (layout != k_layout_columns)
			ring_position.x += ring->get_width();
		else if (row == 0)
			ring_position.y += ring->get_rect().height();
		else
		{
			ring_position.x += m_windows[slot - 1].m_ring->get_width();
			ring_position.y -= ring_images[0][0]->get_rect().height();
		}
	}
	for (i = 0; i < t_creature_array::k_size; i++)
		m_windows[i].m_inset->move_to_front();
	set_size_from_children();
	update();
}

VA(0x00644a60, 0x24e)
t_creature_array_window::~t_creature_array_window()
{
	if (m_linked_windows.get() != NULL)
		m_linked_windows->on_destroy_window(this);
}

// Evidence: folded with t_army_dialog_base::on_close.
void t_creature_array_window::on_close()
{
	cancel_drag();
}

VA(0x00644cb0, 0x15)
int t_creature_array_window::get_frame_height() const
{
	return m_windows[0].m_ring->get_height();
}

// Refreshes the seven slots from the army. A hero shows health and mana bars and "name, hit points,
// spell points" in the balloon, creatures show their count, shortened to fit. In divide mode only
// stacks of two or more get the divide cursor. A selection left on an emptied slot is dropped,
// except while dragging.
VA(0x00644cd0, 0x9fc)
void t_creature_array_window::update(bool dragging)
{
	std::string text;
	int         i;

	if (m_army == NULL)
	{
		for (i = 0; i < t_creature_array::k_size; i++)
		{
			t_creature_windows& window = m_windows[i];

			window.m_portrait->set_bitmap(t_cached_ptr<t_bitmap_layer>(), false);
			window.m_inset->set_visible(false);
			window.m_portrait->set_help_balloon_text("");
			window.m_portrait->set_right_click_text("");
		}
		set_cursor(get_cursor(false));
		select_creature(t_creature_array::k_no_slot);
		return;
	}
	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_windows& window = m_windows[i];
		t_creature_stack&   stack = (*m_army)[i];
		std::string         help = stack.get_right_click_text();

		window.m_portrait->set_bitmap(stack.get_portrait(k_small_portrait_size, false), false);
		if (stack.get_number() == 0)
		{
			window.m_inset->set_visible(false);
			window.m_portrait->set_help_balloon_text("");
			window.m_portrait->set_right_click_text(help);
		}
		else
		{
			window.m_inset->set_visible(true);
			if (stack.get_creature() == NULL)
			{
				int hit_points = stack.get_hit_points() - stack.get_wounds();

				text = stack.get_name(false);
				text += format_string("\n%i/%i %s\n%i/%i %s", hit_points, stack.get_hit_points(), k_text_hit_points.c_str(),
				                      stack.get_spell_points(), stack.get_maximum_spell_points(),
				                      k_text_spell_points.c_str());
				window.m_mana.set_visible(true);
				window.m_health.set_visible(true);
				window.m_health.set(stack.get_hit_points() - stack.get_wounds(), stack.get_hit_points());
				window.m_mana.set(stack.get_spell_points(), stack.get_maximum_spell_points());
				window.m_number->set_visible(false);
			}
			else
			{
				text = format_string("%i ", stack.get_number()) + stack.get_name(false);
				window.m_mana.set_visible(false);
				window.m_health.set_visible(false);
				window.m_number->set_visible(true);
				window.m_number->set_text(abbreviate_number(stack.get_number(), *window.m_number->get_font(),
				                                                  window.m_number->get_width()));
			}
			window.m_portrait->set_help_balloon_text(text);
			window.m_portrait->set_right_click_text(help);
			window.m_inset->set_help_balloon_text(text);
			window.m_inset->set_right_click_text(help);
		}
	}
	if (m_in_divide_mode)
	{
		if (m_divide_cursor == NULL)
		{
			m_divide_cursor_bitmaps = g_divide_cursor.get();

			t_bitmap_layer const* layer = m_divide_cursor_bitmaps->front().get();
			t_screen_rect         rect = layer->get_rect();
			t_screen_point        hot_spot(rect.right / 2, rect.bottom / 2);

			m_divide_cursor = new t_mouse_window(hot_spot);
			m_divide_cursor->set_visible(false);
			new t_bitmap_layer_window(layer, t_screen_point(0, 0), m_divide_cursor);
		}
		for (i = 0; i < t_creature_array::k_size; i++)
		{
			t_creature_windows& window = m_windows[i];

			if ((*m_army)[i].get_number() > 1)
				window.m_portrait->set_cursor(m_divide_cursor);
		}
	}
	else
		set_cursor(get_cursor(false));
	if (!dragging && m_selected_slot >= 0 && (*m_army)[m_selected_slot].get_number() == 0)
		select_creature(t_creature_array::k_no_slot);
}

VA(0x006456d0, 0x32)
void t_creature_array_window::cancel_divide_mode()
{
	if (!m_in_divide_mode)
		return;
	m_in_divide_mode = false;
	m_cancel_divide_mode_handler();
	update();
}

VA(0x00645710, 0x4f)
void t_creature_array_window::set_divide_mode(t_handler const& handler)
{
	if (m_in_divide_mode)
		return;
	m_in_divide_mode = true;
	m_cancel_divide_mode_handler = handler;
	update();
}

VA(0x00645760, 0x33)
void t_creature_array_window::set_highlight(int slot, bool highlighted)
{
	t_creature_windows& windows = m_windows[slot];

	windows.m_ring->set_visible(!highlighted);
	windows.m_highlight->set_visible(highlighted);
}

// Retail bug: 7 is no slot, but it gets through. Nobody asks for it.
VA(0x006457a0, 0x5a)
void t_creature_array_window::toggle_highlight(int slot)
{
	if (slot < 0 || slot > t_creature_array::k_size)
		return;

	t_creature_windows& windows = m_windows[slot];

	if (windows.m_disabled->is_visible())
		return;

	bool highlighted = windows.m_highlight->is_visible();

	windows.m_ring->set_visible(highlighted);
	windows.m_highlight->set_visible(!highlighted);
}

// Dead in retail (never called).
bool t_creature_array_window::is_slot_highlighted(int slot)
{
	if (slot < 0 || slot > t_creature_array::k_size)
		return false;

	t_creature_windows& windows = m_windows[slot];

	return windows.m_highlight->is_visible();
}

VA(0x00645800, 0x160)
void t_creature_array_window::set_army(t_creature_array* army)
{
	if (army == m_army)
		return;

	t_drag_object* drag = get_drag_object();

	if (drag != NULL && drag->get_drag_source() == this)
		cancel_drag();
	m_army = army;
	select_first();
	update();
}

VA(0x00645960, 0x12d)
void t_creature_array_window::select_first()
{
	if (m_army == NULL)
		return;

	int slot;

	for (slot = 0; slot < t_creature_array::k_size; slot++)
	{
		if ((*m_army)[slot].get_number() > 0)
			break;
	}
	if (slot == t_creature_array::k_size)
		slot = t_creature_array::k_no_slot;
	select_creature(slot);
}

VA(0x00645a90, 0x11b)
void t_creature_array_window::select_leader()
{
	if (m_army == NULL)
		return;

	int slot;

	if (m_army->empty())
		slot = t_creature_array::k_no_slot;
	else
		slot = m_army->get_leader_index();
	select_creature(slot);
}

VA(0x00645bb0, 0x154)
void t_creature_array_window::select_first_valid(int slot, bool backwards)
{
	if (m_army == NULL)
		return;

	int i;
	int place;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (backwards)
		{
			place = (slot - i) % t_creature_array::k_size;
			if (place < 0)
				place += t_creature_array::k_size;
		}
		else
			place = (slot + i) % t_creature_array::k_size;
		if ((*m_army)[place].get_number() > 0)
			break;
	}
	if (i == t_creature_array::k_size)
		place = t_creature_array::k_no_slot;
	select_creature(place);
}

// Retail bug: without a selection the search begins behind the first place, so a creature that
// stands there is passed over. select_prev has the same.
VA(0x00645d10, 0x19e)
bool t_creature_array_window::select_next()
{
	bool wrapped = false;

	if (m_army == NULL)
		return false;
	if (m_selected_slot < 0)
		m_selected_slot = 0;

	int i;
	int slot = 0;

	for (i = 1; i < t_creature_array::k_size; i++)
	{
		slot = (m_selected_slot + i) % t_creature_array::k_size;
		if (m_selected_slot + i >= t_creature_array::k_size)
			wrapped = true;
		if ((*m_army)[slot].get_number() > 0)
			break;
	}
	if (slot != m_selected_slot && i != t_creature_array::k_size)
		select_creature(slot);
	return wrapped || i == t_creature_array::k_size;
}

VA(0x00645eb0, 0x1a4)
bool t_creature_array_window::select_prev()
{
	bool wrapped = false;

	if (m_army == NULL)
		return false;
	if (m_selected_slot < 0)
		m_selected_slot = 0;

	int i;
	int slot = 0;

	for (i = 1; i < t_creature_array::k_size; i++)
	{
		slot = (m_selected_slot - i) % t_creature_array::k_size;
		if (slot < 0)
			slot += t_creature_array::k_size;
		if (m_selected_slot - i < 0)
			wrapped = true;
		if ((*m_army)[slot].get_number() > 0)
			break;
	}
	if (slot != m_selected_slot && i != t_creature_array::k_size)
		select_creature(slot);
	return wrapped || i == t_creature_array::k_size;
}

VA(0x00646060, 0xfa)
void t_creature_array_window::select_creature(int slot)
{
	// Dead in retail (never reached): nobody sets m_selects_many.
	if (m_selects_many)
		toggle_highlight(slot);
	else
	{
		if (slot >= 0)
			m_linked_windows->unselect_all_linked(this);
		for (int i = 0; i < t_creature_array::k_size; i++)
			set_highlight(i, i == slot);
	}
	m_selected_slot = slot;
	m_select_handler(this, slot);
}

void t_creature_array_window::double_click(int slot)
{
	m_double_click_handler(this, slot);
}

DATA_AT(0x00aafc98)
static t_external_string const k_text_needs_movement_does("needs_movement.does.dialog");
DATA_AT(0x00aafc80)
static t_external_string const k_text_needs_movement_do("needs_movement.do.dialog");

VA(0x00646380, 0x2f1)
bool t_creature_array_window::check_transfer_cost(t_creature_stack const& stack, int slot, int cost)
{
	if (stack.is_dead())
		return true;
	if (stack.get_raw_adventure_movement_left() < cost)
	{
		std::string text;
		std::string name;

		if (stack.get_number() == 1)
			text = k_text_needs_movement_does;
		else
			text = k_text_needs_movement_do;
		name = stack.get_name(true);
		text = replace_keywords(text, "%the_creature", name, "%the_creatures", name);
		show_popup_text(text, m_windows[slot].m_portrait);
		set_highlight(slot, false);
		return false;
	}
	return true;
}

// The creature pays `cost`, or gets it back if it is below 0. If it is 0, the creature keeps
// `transfer_charge`, what it paid before.
VA(0x00646680, 0x170)
void t_creature_array_window::add(t_counted_ptr<t_creature_stack> stack, int slot, int cost, int transfer_charge)
{
	t_creature_stack& dest = (*m_army)[slot];

	stack->change_raw_adventure_movement(-cost);
	if (dest.get_number() == 0)
	{
		if (cost < 0)
			m_windows[slot].m_transfer_charge = 0;
		else if (cost == 0)
			m_windows[slot].m_transfer_charge = transfer_charge;
		else
			m_windows[slot].m_transfer_charge = cost;
	}
	else
	{
		int charge = m_windows[slot].m_transfer_charge;

		if (cost < 0)
			m_windows[slot].m_transfer_charge = 0;
		else if (cost == 0)
		{
			if (transfer_charge < charge)
				m_windows[slot].m_transfer_charge = transfer_charge;
		}
		else
		{
			// Retail bug: this is the movement of a whole day; what dest has left is meant. So
			// creatures without movement that a rested one joins get the price of the step for
			// nothing when they go to the other army.
			int new_charge = dest.get_raw_adventure_movement() + charge - stack->get_raw_adventure_movement_left();

			if (new_charge < 0)
				new_charge = 0;
			if (new_charge > cost)
				new_charge = cost;
			m_windows[slot].m_transfer_charge = new_charge;
		}
	}
	m_army->add(stack, slot);
	m_change_handler(k_creature_array_change_added);
}

// Asks how many creatures shall stand in the slot, and moves the difference, one way or the other.
VA(0x006467f0, 0x43a)
bool t_creature_array_window::split_dialog(t_drag_creature* drag, int slot, int cost, int other_cost)
{
	t_creature_array_window*                source = drag->get_source_window();
	int                                     source_slot = drag->get_slot();
	t_creature_stack&                       stack = (*source->m_army)[source_slot];
	t_creature_stack&                       dest = (*m_army)[slot];
	t_creature_type                         type = stack.get_creature_type();
	t_counted_ptr<t_split_creatures_dialog> dialog;

	cancel_drag();
	if (stack.get_creature() == NULL)
		return false;

	int                  source_minimum = 1;
	int                  dest_minimum = 1;
	t_split_min_max_data data;

	data.window = this;
	data.source = source->get_army();
	data.source_slot = drag->get_slot();
	data.dest = m_army;
	data.dest_slot = slot;
	data.source_minimum = &source_minimum;
	data.dest_minimum = &dest_minimum;
	m_split_min_max_handler(data);
	dialog = new t_split_creatures_dialog(type, stack.get_number(), dest.get_number(), m_frame, source_minimum,
	                                      dest_minimum);
	dialog->set_cursor(get_cursor(false));
	dialog->set_can_be_interrupted(m_split_can_be_interrupted);
	if (!dialog->run_modal())
		return false;

	int moved = dialog->get_amount() - dest.get_number();

	if (moved == 0)
		return false;
	if (moved > 0)
	{
		if (!check_transfer_cost(stack, slot, cost))
			return false;

		t_counted_ptr<t_creature_stack> creatures = new t_creature(type, moved);

		creatures->set_raw_adventure_movement(stack.get_raw_adventure_movement_left());
		creatures->copy_bonuses(stack);
		add(creatures, slot, cost, drag->get_transfer_charge());
		source->m_army->remove(moved, source_slot);
	}
	else
	{
		if (!check_transfer_cost(dest, slot, other_cost))
			return false;

		t_counted_ptr<t_creature_stack> creatures = new t_creature(type, -moved);

		creatures->set_raw_adventure_movement(dest.get_raw_adventure_movement_left());
		creatures->copy_bonuses(stack);
		// The bonuses, too, are those of the stack that they go to, and not their own (dest).
		//
		// Retail bug: this is the slot in this window, not the one in the window that they go back
		// to (source_slot). In the other army they come to the opposite place. If other creatures
		// stand there, those that go back are lost. Inside of one army nothing changes at all.
		source->add(creatures, slot, other_cost, m_windows[slot].m_transfer_charge);
		m_army->remove(-moved, slot);
	}
	source->update();
	return true;
}

VA(0x00646c30, 0x17)
void t_creature_array_window::clear_slot(int slot)
{
	if (m_army != NULL)
		m_army->clear(slot);
}

bool t_creature_array_window::is_valid_drag_drop(t_drag_artifact* drag, int slot)
{
	t_creature_stack& stack = (*m_army)[slot];

	if (stack.get_number() == 0)
		return false;

	bool                      valid = true;
	t_drag_drop_validate_data data;

	data.window = this;
	data.slot = slot;
	data.object = drag;
	m_drag_validate_handler(data, valid);
	return valid;
}

void t_creature_array_window::accept_artifact_drag(t_drag_artifact* drag, int slot)
{
	assert(is_valid_drag_drop(drag, slot));

	t_artifact        artifact = drag->get_artifact();
	t_creature_stack& stack = (*m_army)[slot];

	stack.add(artifact, true);
	drag->accepted(this);
	m_change_handler(k_creature_array_change_artifact);
}

VA(0x00646c50, 0xe5)
bool t_creature_array_window::is_valid_drag_drop(t_drag_creature* drag, int slot)
{
	t_creature_array_window*        source = drag->get_source_window();
	int                             source_slot = drag->get_slot(); // Dead in retail (never read)
	t_counted_ptr<t_creature_stack> stack = drag->get_data();

	if (source != this && !m_accepts_others)
		return false;

	bool                      valid = true;
	t_drag_drop_validate_data data;

	data.window = this;
	data.slot = slot;
	data.object = drag;
	m_drag_validate_handler(data, valid);
	return valid;
}

// The stack joins what stands in the slot, or both change places. Whoever comes into another army
// pays for the way: `cost` is what the dragged stack pays, `other_cost` what the one in the slot
// pays. One that goes back to where it came from gets its charge back instead.
VA(0x00646d40, 0x538)
void t_creature_array_window::accept_creature_drag(t_drag_creature* drag, int slot)
{
	assert(is_valid_drag_drop(drag, slot));

	t_creature_array_window* source = drag->get_source_window();
	int                      source_slot = drag->get_slot();

	if (source_slot == slot && source == this)
		return;

	int                             cost = 0;
	int                             other_cost = 0;
	t_creature_stack&               dest = (*m_army)[slot];
	t_counted_ptr<t_creature_stack> stack;
	t_creature_array*               source_army = source->get_army();

	if (drag->use_split_dialog())
		stack = &(*source_army)[drag->get_slot()];
	else
		stack = drag->get_data();
	if (source != this && !stack->is_dead())
	{
		if (drag->get_transfer_charge() > 0)
			cost = -drag->get_transfer_charge();
		else
			cost = get_transfer_cost(*stack, *source_army);
		if (m_windows[slot].m_transfer_charge > 0)
			other_cost = -m_windows[slot].m_transfer_charge;
		else
			other_cost = source->get_transfer_cost(dest, *m_army);
	}
	if (drag->use_split_dialog() && dest.can_add(*stack))
	{
		if (!split_dialog(drag, slot, cost, other_cost))
		{
			set_highlight(slot, false);
			source->select_creature(source_slot);
			return;
		}
	}
	else
	{
		if (!check_transfer_cost(*stack, slot, cost))
			return;
		if (dest.can_add(*stack))
		{
			add(stack, slot, cost, drag->get_transfer_charge());
			drag->accepted(this);
		}
		else
		{
			if (!check_transfer_cost(dest, slot, other_cost))
				return;

			int old_charge = m_windows[slot].m_transfer_charge;

			stack->change_raw_adventure_movement(-cost);
			m_army->swap(stack, slot);
			stack->change_raw_adventure_movement(-other_cost);
			if (cost == 0)
				m_windows[slot].m_transfer_charge = drag->get_transfer_charge();
			else if (cost > 0)
				m_windows[slot].m_transfer_charge = cost;
			else
				m_windows[slot].m_transfer_charge = 0;
			if (other_cost == 0)
				drag->swap(stack, old_charge);
			else if (other_cost > 0)
				drag->swap(stack, other_cost);
			else
				drag->swap(stack, 0);
		}
	}
	set_highlight(slot, false);
	select_creature(slot);
	update();
	m_change_handler(k_creature_array_change_dropped);
}

// Takes over the creatures of the other window that can pay for the way and find a place: the same
// slot if it is free or has the same creatures, else the first such slot.
VA(0x00647280, 0x3d6)
void t_creature_array_window::merge(t_creature_array_window* other, bool take_creatures, bool take_heroes,
                                    bool take_dead_heroes)
{
	t_creature_array& other_army = *other->m_army;

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		if (other_army[i].get_number() == 0)
			continue;

		t_hero const* hero = other_army[i].get_hero();

		if (hero != NULL)
		{
			if (hero->is_dead())
			{
				if (!take_dead_heroes)
					continue;
			}
			else if (!take_heroes)
				continue;
		}
		else if (!take_creatures)
			continue;

		int cost;

		if (other->m_windows[i].m_transfer_charge > 0)
			cost = -other->m_windows[i].m_transfer_charge;
		else
			cost = get_transfer_cost(other_army[i], other_army);
		// Retail bug: a dead hero without movement stays behind. accept_creature_drag() lets the
		// dead go for nothing. swap() has the same.
		if (other_army[i].get_raw_adventure_movement_left() < cost)
			continue;

		int slot;

		if ((*m_army)[i].can_add(other_army[i]))
			slot = i;
		else
		{
			for (slot = 0; slot < t_creature_array::k_size; slot++)
			{
				if ((*m_army)[slot].can_add(other_army[i]))
					break;
			}
			if (slot == t_creature_array::k_size)
				continue;
		}

		t_counted_ptr<t_creature_stack> stack = new t_creature_stack;

		other_army.swap(stack, i);
		// Retail bug: the last argument should be the charge. It does no harm: add looks at it only
		// when the cost is 0, and then it is 0 too.
		add(stack, slot, cost, cost > 0);
	}
	other->update();
	update();
	select_first();
}

// To go on board or ashore takes all the movement that is left, and at least the ordinary cost.
int t_creature_array_window::get_transfer_cost(t_creature_stack const& stack, t_creature_array const& other_army) const
{
	int cost = m_transfer_cost;

	if (m_army->is_boat() == other_army.is_boat())
		return cost;

	int movement = stack.get_raw_adventure_movement_left();

	if (cost < movement)
		cost = movement;
	return cost;
}

// The two armies change places, slot by slot. Where one of the two cannot pay both stay.
VA(0x00647660, 0x442)
void t_creature_array_window::swap(t_creature_array_window* other)
{
	t_creature_array& other_army = *other->m_army;
	t_creature_array& army = *m_army;
	int               i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (other_army[i].get_number() == 0 && army[i].get_number() == 0)
			continue;

		int cost = 0;
		int other_cost = 0;

		if (other_army[i].get_number() > 0)
		{
			if (other->m_windows[i].m_transfer_charge > 0)
				cost = -other->m_windows[i].m_transfer_charge;
			else
				cost = get_transfer_cost(other_army[i], other_army);
			if (other_army[i].get_raw_adventure_movement_left() < cost)
				continue;
		}
		if (army[i].get_number() > 0)
		{
			if (m_windows[i].m_transfer_charge > 0)
				other_cost = -m_windows[i].m_transfer_charge;
			else
				other_cost = other->get_transfer_cost(army[i], army);
			if (army[i].get_raw_adventure_movement_left() < other_cost)
				continue;
		}

		t_counted_ptr<t_creature_stack> stack = &other_army[i];

		army.swap(stack, i);
		other_army.swap(stack, i);
		if (cost > 0)
			m_windows[i].m_transfer_charge = cost;
		else
			m_windows[i].m_transfer_charge = 0;
		army[i].change_raw_adventure_movement(-cost);
		if (other_cost > 0)
			other->m_windows[i].m_transfer_charge = other_cost;
		else
			other->m_windows[i].m_transfer_charge = 0;
		other_army[i].change_raw_adventure_movement(-other_cost);
	}
	other->update();
	update();
	select_first();
}

VA(0x00647ab0, 0x13)
void t_creature_array_window::link_selection(t_creature_array_window* other)
{
	m_linked_windows->merge_window_into_list(other);
}

void t_creature_array_window::t_bar_graph::create(t_bitmap_layer const* bar, t_bitmap_layer const* border,
                                                  t_screen_point const& point, t_window* parent)
{
	m_bar = new t_bitmap_layer_window(bar, point, parent);
	m_bar->set_visible(false);
	m_border = new t_bitmap_layer_window(border, point, parent);
	m_border->set_visible(false);
}

void t_creature_array_window::t_bar_graph::set(int value, int maximum)
{
	t_screen_rect rect;

	if (maximum < 1)
	{
		maximum = 1;
		value = 0;
	}
	if (value < 0)
		value = 0;
	if (value > maximum)
		value = maximum;

	int width = m_bar->get_bitmap()->get_width();

	width = width * value / maximum;
	rect = m_bar->get_screen_rect();
	rect.right = rect.left + width;
	m_bar->move_screen_rect(rect, true);
}

void t_creature_array_window::t_bar_graph::set_visible(bool visible)
{
	m_bar->set_visible(visible);
	m_border->set_visible(visible);
}

VA(0x00647ad0, 0xb8)
void t_creature_array_window::set_change_handler(t_handler handler)
{
	m_change_handler = discard_argument<t_creature_array_window_change_type>(handler);
}
