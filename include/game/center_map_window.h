// A small map that shows a place without the frame around the view.
//
// Evidence: the name of the file is ours. The windows of the kingdom and of the quests both use the
// class, and kingdom_overview_window.cpp has the bodies.
#ifndef CENTER_MAP_WINDOW_H
#define CENTER_MAP_WINDOW_H

#include "counted_ptr.h"
#include "dib_section.h"
#include "mini_map_renderer.h"
#include "window.h"

class t_adventure_map_window;

class t_center_map_window : public t_window, public t_mini_map_renderer
{
public:
	t_center_map_window(t_abstract_adventure_map const& adventure_map, t_screen_rect const& rect,
	                    t_adventure_map_window* adventure_map_window, t_window* parent);

	virtual void paint(t_paint_surface& surface);

protected:
	virtual t_shared_ptr<t_abstract_bitmap<unsigned short> > create_back_buffer(t_screen_point const& size);
	virtual void                                             on_rect_dirtied(t_screen_rect const& rect);
	virtual void                                             on_size_change(t_screen_rect const& rect);
	virtual void                                             on_view_level_changed(int level);
	virtual void                                             on_view_resized(t_screen_point const& size);

	void center_view(t_screen_point point);

	t_counted_ptr<t_adventure_map_window>        m_adventure_map_window;
	t_shared_ptr<t_dib_section<unsigned short> > m_back_buffer;
	bool                                         m_is_dragging;
}; // SIZE(t_center_map_window, 0xe4)

#endif
