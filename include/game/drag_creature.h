// Creatures or a hero that hang on the mouse.
#ifndef DRAG_CREATURE_H
#define DRAG_CREATURE_H

#include "bitmap_group.h"
#include "bitmap_layer.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "creature_stack.h"
#include "drag_object.h"

class t_creature_array_window;

class t_drag_creature : public t_drag_object
{
public:
	t_drag_creature(t_creature_stack* stack, t_creature_array_window* source, int slot, int transfer_charge,
	                bool use_split_dialog);
	virtual ~t_drag_creature();

	virtual void      accepted(t_window* window);
	t_creature_stack* get_data() const
	{
		return m_stack;
	}
	int get_transfer_charge() const
	{
		return m_transfer_charge;
	}
	virtual t_window*        get_drag_source() const;
	t_creature_array_window* get_source_window() const
	{
		return m_source_window;
	}
	int get_slot() const
	{
		return m_slot;
	}
	void swap(t_counted_ptr<t_creature_stack>& stack, int transfer_charge);
	bool use_split_dialog() const // the creatures are still in the army
	{
		return m_use_split_dialog;
	}

protected:
	bool                                   m_use_split_dialog;
	t_cached_ptr<t_bitmap_group>           m_rings;
	t_cached_ptr<t_bitmap_layer>           m_portrait;
	t_counted_ptr<t_creature_stack>        m_stack;
	t_counted_ptr<t_creature_array_window> m_source_window;
	int                                    m_slot;
	int                                    m_transfer_charge;
}; // SIZE(t_drag_creature, 0xf0)

#endif
