// A small part of the mini map in a frame, for the lists of adventure objects and the dialogs
// that let one choose a place.
//
// Evidence: the debug map has the names.
#ifndef MICRO_MAP_WINDOW_H
#define MICRO_MAP_WINDOW_H

#include "bitmap_layer.h"
#include "cached_ptr.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "dib_section.h"
#include "mini_map_renderer.h"
#include "window.h"

class t_micro_map_window;
struct t_map_rect_2d;

class t_micro_map_renderer : public t_counted_object, private t_mini_map_renderer
{
public:
	// The frame is laid around the middle of the cells.
	t_micro_map_renderer(t_abstract_adventure_map const& adventure_map, int level, int team, t_screen_point const& size,
	                     t_cached_ptr<t_bitmap_layer> frame, t_map_rect_2d const& cells);
	virtual ~t_micro_map_renderer();

private:
	friend class t_micro_map_window;

	virtual t_shared_ptr<t_abstract_bitmap<unsigned short> > create_back_buffer(t_screen_point const& size);
	virtual void                                             on_rect_dirtied(t_screen_rect const& rect);
	virtual void                                             on_view_level_changed(int level);
	virtual void                                             on_view_resized(t_screen_point const& size);
	void                                                     update(t_screen_rect const& rect);

	t_shared_ptr<t_dib_section<unsigned short> > m_back_buffer;
	t_cached_ptr<t_bitmap_layer>                 m_frame;
	t_screen_point                               m_frame_position;
	t_micro_map_window*                          m_window;
}; // SIZE(t_micro_map_renderer, 0x30)

class t_micro_map_window : public t_window
{
public:
	t_micro_map_window(t_screen_point const& position, t_window* parent);
	virtual ~t_micro_map_window();

	virtual void paint(t_paint_surface& surface);
	void         set_renderer(t_micro_map_renderer* new_renderer);

private:
	friend class t_micro_map_renderer;

	void on_rect_dirtied(t_screen_rect const& rect);

	t_counted_ptr<t_micro_map_renderer> m_renderer;
}; // SIZE(t_micro_map_window, 0xc8)

#endif
