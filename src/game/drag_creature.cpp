#include "precompiled.h"
#include "drag_creature.h"
#include "bitmap_layer_cache_window.h"
#include "bitmap_layer_window.h"
#include "creature_array_window.h"
#include "creature_rings.h"
#include "portrait_size.h"

VA(0x00706cc0, 0x31b)
t_drag_creature::t_drag_creature(t_creature_stack* stack, t_creature_array_window* source, int slot,
                                 int transfer_charge, bool use_split_dialog)
	: t_drag_object(t_screen_point(0, 0))
{
	m_stack = stack;
	m_source_window = source;
	m_slot = slot;
	m_use_split_dialog = use_split_dialog;
	m_transfer_charge = transfer_charge;
	m_rings = g_creature_rings.get();

	t_screen_point        offset = m_rings->find("portrait")->get_rect().top_left();
	t_bitmap_layer const* border = m_rings->find("drag_border");
	t_screen_rect         border_rect = border->get_rect();
	t_window*             window; // the parent keeps each of them

	set_hot_spot(t_screen_point(border_rect.right / 2, border_rect.bottom / 2));
	m_portrait = m_stack->get_portrait(k_small_portrait_size, false);
	window = new t_bitmap_layer_cache_window(m_portrait, t_screen_point(0, 0), this, true);
	window = new t_bitmap_layer_window(border, -offset, this);
}

VA(0x00707000, 0x171)
t_drag_creature::~t_drag_creature()
{
	if (m_source_window != NULL && !m_use_split_dialog)
	{
		m_source_window->add(m_stack, m_slot, 0, m_transfer_charge);
		m_source_window->update();
	}
}

t_window* t_drag_creature::get_drag_source() const
{
	return m_source_window;
}

VA(0x00707180, 0xb0)
void t_drag_creature::accepted(t_window* window)
{
	m_source_window = NULL;
	m_stack = new t_creature_stack;
	close();
}

VA(0x00707230, 0xdd)
void t_drag_creature::swap(t_counted_ptr<t_creature_stack>& stack, int transfer_charge)
{
	t_counted_ptr<t_creature_stack> old_stack = stack;

	stack = m_stack;
	m_stack = old_stack;
	m_transfer_charge = transfer_charge;
	if (m_use_split_dialog)
	{
		m_source_window->clear_slot(m_slot);
		m_use_split_dialog = false;
	}
}
