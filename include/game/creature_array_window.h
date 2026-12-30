// The rings of an army with its creatures. The user can drag the creatures from one to another.
#ifndef CREATURE_ARRAY_WINDOW_H
#define CREATURE_ARRAY_WINDOW_H

#include "bitmap_group.h"
#include "bitmap_layer_cache_window.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "creature_array.h"
#include "handler.h"
#include "mouse_window.h"
#include "screen_point.h"
#include "text_window.h"
#include "uncopyable.h"
#include "window.h"

#include <list>

class t_adventure_frame;
class t_drag_artifact;
class t_drag_creature;
class t_drag_object;

// What the change handler gets.
enum t_creature_array_window_change_type
{
	k_creature_array_change_dragged,
	k_creature_array_change_dropped,
	k_creature_array_change_artifact,
	k_creature_array_change_added
};

class t_creature_array_window : public t_window
{
public:
	enum t_layout
	{
		k_layout_single, // a row that stands alone
		k_layout_upper,  // the upper one of two rows
		k_layout_lower,
		k_layout_columns // two rings above each other in every column but the last
	};

	struct t_drag_drop_validate_data
	{
		t_creature_array_window const* window;
		int                            slot;
		t_drag_object*                 object;
	};

	struct t_split_min_max_data
	{
		t_creature_array_window* window;
		t_creature_array*        source;
		int                      source_slot;
		t_creature_array*        dest;
		int                      dest_slot;
		int*                     source_minimum;
		int*                     dest_minimum;
	};

	t_creature_array_window(t_screen_point const& point, t_creature_array* army, t_layout layout, int transfer_cost,
	                        t_window* parent, t_adventure_frame* frame, bool accepts_others, bool allow_drags = true);
	virtual ~t_creature_array_window();

	void accept_artifact_drag(t_drag_artifact* drag, int slot);
	void accept_creature_drag(t_drag_creature* drag, int slot);
	void add(t_counted_ptr<t_creature_stack> stack, int slot, int cost, int transfer_charge);
	void cancel_divide_mode();
	void changed(t_creature_array_window_change_type change);
	void clear_slot(int slot);
	void double_click(int slot);
	bool in_divide_mode() const;
	t_creature_array const* get_army() const;
	t_creature_array* get_army();
	t_handler_2<t_drag_drop_validate_data const&, bool&> get_drag_validate_handler() const;
	int get_frame_height() const;
	int get_selected_slot() const; // k_no_slot without a selection
	bool get_allow_drags() const;
	int  get_transfer_cost(t_creature_stack const& stack, t_creature_array const& other_army) const;
	int  get_transfer_charge(int slot) const;
	bool is_valid_drag_drop(t_drag_artifact* drag, int slot);
	bool is_valid_drag_drop(t_drag_creature* drag, int slot);
	void link_selection(t_creature_array_window* other);
	void merge(t_creature_array_window* other, bool take_creatures, bool take_heroes, bool take_dead_heroes);
	void select_creature(int slot);
	void select_first();
	void select_first_valid(int slot, bool backwards);
	void select_leader();
	bool select_next(); // true if the end of the row was passed or no other place has creatures
	bool select_prev();
	void set_allow_drags(bool allow_drags);
	void set_split_can_be_interrupted(bool can_be_interrupted);
	void set_army(t_creature_array* army);
	void set_change_handler(t_handler handler);
	void set_change_handler(t_handler_1<t_creature_array_window_change_type> handler);
	void set_divide_mode(t_handler const& handler); // the handler learns of the end
	void set_double_click_handler(t_handler_2<t_creature_array_window*, int> handler);
	void set_drag_validate_handler(t_handler_2<t_drag_drop_validate_data const&, bool&> handler);
	bool is_slot_highlighted(int slot);
	// Dead in retail (never called), so its body is not known. Only this can have shown m_disabled.
	//
	// Evidence: the debug build has it. It shows or hides three windows of the slot, of
	// which m_disabled and m_ring are two. Complete still asks in toggle_highlight()
	// whether m_disabled is visible.
	void set_disabled(int slot, bool disabled);
	void set_highlight(int slot, bool highlighted);
	void set_select_handler(t_handler_2<t_creature_array_window*, int> handler);
	void set_split_min_max_handler(t_handler_1<t_split_min_max_data&> handler);
	void swap(t_creature_array_window* other);
	void toggle_highlight(int slot);
	void update(bool dragging = false); // while dragging the slot keeps the selection, though it is empty

protected:
	virtual void on_close();

	// A bar with a border.
	struct t_bar_graph
	{
		void create(t_bitmap_layer const* bar, t_bitmap_layer const* border, t_screen_point const& point,
		            t_window* parent);
		void set(int value, int maximum);
		void set_visible(bool visible);

		t_bitmap_layer_window* m_border;
		t_bitmap_layer_window* m_bar;
		char                   m_unknown_8[8]; // Dead in retail (never used): the size of the class shows them
	};

	struct t_creature_windows
	{
		t_counted_ptr<t_bitmap_layer_cache_window> m_portrait;
		t_counted_ptr<t_bitmap_layer_window>       m_ring;
		t_counted_ptr<t_bitmap_layer_window>       m_highlight;
		t_counted_ptr<t_bitmap_layer_window>       m_disabled;
		t_counted_ptr<t_bitmap_layer_window>       m_inset;
		t_counted_ptr<t_text_window>               m_number;
		t_bar_graph                                m_health;
		t_bar_graph                                m_mana;
		int                                        m_transfer_charge; // what it paid to come here, and gets back if it leaves
	}; // SIZE(t_creature_windows, 0x3c)

	// The windows of which only one can have a selection.
	class t_linked_windows : public t_counted_object, public t_uncopyable
	{
	public:
		t_linked_windows(t_creature_array_window* window);

		void merge_window_into_list(t_creature_array_window* window); // and all that are linked with it
		void on_destroy_window(t_creature_array_window* window);
		void unselect_all_linked(t_creature_array_window* window); // but not the window itself

	protected:
		typedef std::list<t_creature_array_window*> t_list;

		t_list m_windows;
	}; // SIZE(t_linked_windows, 0x14)
	friend class t_linked_windows;

	bool check_transfer_cost(t_creature_stack const& stack, int slot, int cost); // tells the player if the stack cannot pay
	bool split_dialog(t_drag_creature* drag, int slot, int cost, int other_cost);

	bool                                                 m_accepts_others; // creatures of other windows
	t_adventure_frame*                                   m_frame;
	bool                                                 m_allow_drags;
	bool                                                 m_split_can_be_interrupted; // for the dialog that divides a stack
	t_creature_array*                                    m_army;
	int                                                  m_transfer_cost; // movement that a creature pays to come into this army
	t_handler                                            m_cancel_divide_mode_handler;
	t_handler_1<t_creature_array_window_change_type>     m_change_handler;
	t_counted_ptr<t_mouse_window>                        m_divide_cursor;
	t_cached_ptr<t_bitmap_group>                         m_divide_cursor_bitmaps;
	t_handler_2<t_creature_array_window*, int>           m_double_click_handler;
	t_handler_2<t_drag_drop_validate_data const&, bool&> m_drag_validate_handler;
	t_cached_ptr<t_bitmap_group>                         m_unknown_f4; // Dead in retail (never used): only the constructor shows it
	bool                                                 m_in_divide_mode;
	t_counted_ptr<t_linked_windows>                      m_linked_windows;
	t_cached_ptr<t_bitmap_group>                         m_rings;
	t_handler_2<t_creature_array_window*, int>           m_select_handler;
	int                                                  m_selected_slot;
	t_handler_1<t_split_min_max_data&>                   m_split_min_max_handler;
	bool                                                 m_selects_many; // a click changes only its own slot; nobody sets it
	t_creature_windows                                   m_windows[t_creature_array::k_size];
}; // SIZE(t_creature_array_window, 0x2c0)

inline void t_creature_array_window::changed(t_creature_array_window_change_type change)
{
	m_change_handler(change);
}

inline bool t_creature_array_window::in_divide_mode() const
{
	return m_in_divide_mode;
}

inline t_creature_array const* t_creature_array_window::get_army() const
{
	return m_army;
}

inline t_creature_array* t_creature_array_window::get_army()
{
	return m_army;
}

inline t_handler_2<t_creature_array_window::t_drag_drop_validate_data const&, bool&>
t_creature_array_window::get_drag_validate_handler() const
{
	return m_drag_validate_handler;
}

inline int t_creature_array_window::get_selected_slot() const
{
	return m_selected_slot;
}

inline bool t_creature_array_window::get_allow_drags() const
{
	return m_allow_drags;
}

inline int t_creature_array_window::get_transfer_charge(int slot) const
{
	return m_windows[slot].m_transfer_charge;
}

inline void t_creature_array_window::set_allow_drags(bool allow_drags)
{
	m_allow_drags = allow_drags;
}

inline void t_creature_array_window::set_split_can_be_interrupted(bool can_be_interrupted)
{
	m_split_can_be_interrupted = can_be_interrupted;
}

inline void t_creature_array_window::set_change_handler(t_handler_1<t_creature_array_window_change_type> handler)
{
	m_change_handler = handler;
}

inline void t_creature_array_window::set_double_click_handler(t_handler_2<t_creature_array_window*, int> handler)
{
	m_double_click_handler = handler;
}

inline void t_creature_array_window::set_drag_validate_handler(
	t_handler_2<t_drag_drop_validate_data const&, bool&> handler)
{
	m_drag_validate_handler = handler;
}

inline void t_creature_array_window::set_select_handler(t_handler_2<t_creature_array_window*, int> handler)
{
	m_select_handler = handler;
}

inline void t_creature_array_window::set_split_min_max_handler(t_handler_1<t_split_min_max_data&> handler)
{
	m_split_min_max_handler = handler;
}

#endif
