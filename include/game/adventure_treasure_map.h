// The part of the adventure map around a buried treasure, in gray, as the dialog
// of the puzzle shows it.
#ifndef ADVENTURE_TREASURE_MAP_H
#define ADVENTURE_TREASURE_MAP_H

#include "adv_map_point.h"
#include "adventure_map_window.h"

class t_path_arrow;

class t_adventure_treasure_map : public t_adventure_map_window_base
{
public:
	t_adventure_treasure_map(t_screen_rect const& rect, t_adventure_frame* frame, t_window* parent, t_level_map_point_2d point);

	void         draw_grayscale();
	virtual void on_close();
	virtual void paint(t_paint_surface& surface);

protected:
	virtual t_shared_ptr<t_abstract_bitmap<unsigned short> > create_back_buffer(t_screen_point const& size);
	virtual void                                             left_button_up(t_mouse_event const& event);
	virtual void                                             on_rects_dirtied(std::vector<t_screen_rect> const& rects);
	virtual void on_view_moved(int level, t_screen_point const& pos, t_screen_point const& size);

	t_path_arrow*                                m_marker; // at the place of the treasure
	t_shared_ptr<t_dib_section<unsigned short> > m_gray_buffer;
}; // SIZE(t_adventure_treasure_map, 0xf4)

#endif
