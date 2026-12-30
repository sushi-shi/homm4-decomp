// The dialog that divides a stack of creatures between two places.
#ifndef SPLIT_CREATURES_DIALOG_H
#define SPLIT_CREATURES_DIALOG_H

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "creature_type.h"
#include "dialog_box.h"

#include <string>

class t_scrollbar;
class t_text_window;

class t_split_creatures_dialog : public t_dialog_box, public t_adventure_frame_listener
{
public:
	// The minima are the numbers of creatures that have to stay behind and to arrive.
	t_split_creatures_dialog(t_creature_type type, int source_count, int dest_count, t_adventure_frame* frame,
	                         int source_minimum, int dest_minimum);

	virtual void close_dialog();
	int          get_amount() const
	{
		return m_dest_count;
	}
	void set_can_be_interrupted(bool can_be_interrupted)
	{
		m_can_be_interrupted = can_be_interrupted;
	}

protected:
	t_text_window* add_text(std::string const& text, std::string const& layer_name);
	void           slider_change(t_scrollbar* scrollbar, int position);

	bool                         m_can_be_interrupted; // by a message or the end of the turn: close_dialog does nothing without it
	t_creature_type              m_creature_type;
	int                          m_dest_count;
	int                          m_dest_maximum;
	int                          m_dest_minimum;
	int                          m_total;
	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_counted_ptr<t_text_window> m_source_text;
	t_counted_ptr<t_text_window> m_dest_text;
	t_counted_ptr<t_scrollbar>   m_scrollbar;
};

#endif
