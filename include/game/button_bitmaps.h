// The image of a button: a layer for each state, and for each a rectangle where the text goes.
#ifndef BUTTON_BITMAPS_H
#define BUTTON_BITMAPS_H

#include "bitmap_group.h"
#include "screen_rect.h"

class t_button_bitmaps : public t_bitmap_group
{
public:
	t_button_bitmaps(t_bitmap_group_24 const& group);

	t_bitmap_layer const* get_up_bitmap() const
	{
		return m_up_bitmap;
	}
	t_screen_rect const& get_up_rect() const
	{
		return m_up_rect;
	}
	t_bitmap_layer const* get_down_bitmap() const
	{
		return m_down_bitmap;
	}
	t_screen_rect const& get_down_rect() const
	{
		return m_down_rect;
	}
	t_bitmap_layer const* get_disabled_bitmap() const
	{
		return m_disabled_bitmap;
	}
	t_screen_rect const& get_disabled_rect() const
	{
		return m_disabled_rect;
	}
	t_bitmap_layer const* get_highlighted_bitmap() const
	{
		return m_highlighted_bitmap;
	}
	t_screen_rect const& get_highlighted_rect() const
	{
		return m_highlighted_rect;
	}
	t_bitmap_layer const* get_highlighted_pressed_bitmap() const
	{
		return m_highlighted_pressed_bitmap;
	}
	t_screen_rect const& get_highlighted_pressed_rect() const
	{
		return m_highlighted_pressed_rect;
	}

protected:
	// Each is NULL, and its rectangle empty, if the image lacks the layer.
	t_bitmap_layer const* m_up_bitmap;
	t_screen_rect         m_up_rect;
	t_bitmap_layer const* m_down_bitmap;
	t_screen_rect         m_down_rect;
	t_bitmap_layer const* m_disabled_bitmap;
	t_screen_rect         m_disabled_rect;
	t_bitmap_layer const* m_highlighted_bitmap;
	t_screen_rect         m_highlighted_rect;
	t_bitmap_layer const* m_highlighted_pressed_bitmap;
	t_screen_rect         m_highlighted_pressed_rect;
}; // SIZE(t_button_bitmaps, 0x78)

#endif
