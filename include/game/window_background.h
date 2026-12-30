// A window with a frame around it.
//
// Nine pictures make it for every size. Those of the edges are repeated from the left or from the
// top, and the last one is cut off where the corner begins.
//
//      +-------------+--------+--------+----+--------------+
//      |  top_left   |  top   |  top   | to |  top_right   |
//      +-------------+--------+--------+----+--------------+
//      |    left     |                      |    right     |
//      +-------------+  background, across  +--------------+
//      |    left     |  and down            |    right     |
//      +-------------+--------+--------+----+--------------+
//      | bottom_left | bottom | bottom | bo | bottom_right |
//      +-------------+--------+--------+----+--------------+
#ifndef WINDOW_BACKGROUND_H
#define WINDOW_BACKGROUND_H

#include "cached_ptr.h"
#include "dialog_box_bitmaps.h"
#include "window.h"

class t_button;

class t_window_background : public t_window
{
public:
	enum t_result // of the buttons that a key presses; the names are ours
	{
		k_result_cancel, // Escape
		k_result_ok      // Enter
	};

	t_window_background(t_cached_ptr<t_dialog_box_bitmaps> const& bitmaps, t_window* parent);
	t_window_background(t_cached_ptr<t_dialog_box_bitmaps> const& bitmaps, t_screen_rect const& rect, t_window* parent);

	// The button closes the window with that result. Escape presses the button with k_result_cancel
	// and Enter the one with k_result_ok.
	void add_close_button(t_button* button, int result);
	void close_click(t_button* button);
	void close_click_result(t_button* button, int result);
	int  get_bottom_border() const
	{
		return m_border.bottom;
	}
	int get_left_border() const
	{
		return m_border.left;
	}
	int get_right_border() const
	{
		return m_border.right;
	}
	int get_top_border() const
	{
		return m_border.top;
	}
	// Puts the frame around the children that stand in the rectangle.
	void open_around(t_screen_rect const& rect);

protected:
	void construct();
	void init(t_screen_rect const& screen_rect);

	t_cached_ptr<t_dialog_box_bitmaps> m_bitmaps;
	t_screen_rect                      m_extent; // of all parts of the frame, in the coordinates of the image
	t_screen_rect                      m_border; // the widths of the frame
}; // SIZE(t_window_background, 0xec)

#endif
