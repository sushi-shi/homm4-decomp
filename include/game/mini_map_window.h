// The small map beside the view of the adventure map. A click moves the view.
//
// Evidence: the debug map has the names.
#ifndef MINI_MAP_WINDOW_H
#define MINI_MAP_WINDOW_H

#include "counted_ptr.h"
#include "dib_section.h"
#include "mini_map_renderer.h"
#include "window.h"

class t_adventure_map_window;

class t_mini_map_window : public t_window, public t_mini_map_renderer
{
public:
	t_mini_map_window(t_abstract_adventure_map const& adventure_map, t_screen_rect const& rect,
	                  t_adventure_map_window* adventure_map_window, t_window* parent);
	t_mini_map_window(t_abstract_adventure_map const& adventure_map, t_screen_rect const& rect,
	                  t_adventure_map_window* adventure_map_window, t_window* parent, int team);

	virtual void left_button_down(t_mouse_event const& event);
	virtual void left_button_up(t_mouse_event const& event);
	virtual void mouse_move(t_mouse_event const& event);
	virtual void paint(t_paint_surface& surface);
	// The rectangle is the part that the big view shows, in its points.
	virtual void resize_view(t_screen_rect const& rect);

protected:
	void                                                     center_view(t_screen_point point);
	virtual t_shared_ptr<t_abstract_bitmap<unsigned short> > create_back_buffer(t_screen_point const& size);
	virtual void                                             on_rect_dirtied(t_screen_rect const& rect);
	virtual void                                             on_size_change(t_screen_rect const& rect);
	virtual void                                             on_view_level_changed(int level);
	virtual void                                             on_view_resized(t_screen_point const& size);

private:
	t_counted_ptr<t_adventure_map_window>        m_adventure_map_window;
	t_shared_ptr<t_dib_section<unsigned short> > m_back_buffer;
	bool                                         m_is_dragging;
}; // SIZE(t_mini_map_window, 0xe4)

#endif
