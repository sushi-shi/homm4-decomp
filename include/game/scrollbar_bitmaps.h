// The image of a scrollbar: a layer for each of its parts.
#ifndef SCROLLBAR_BITMAPS_H
#define SCROLLBAR_BITMAPS_H

#include "bitmap_group.h"

// For a horizontal scrollbar "up" is the left button and "down" the right one.
class t_scrollbar_bitmaps : public t_bitmap_group
{
public:
	t_scrollbar_bitmaps(t_bitmap_group_24 const& group);

	t_bitmap_layer const* get_background() const
	{
		return m_background;
	}
	t_bitmap_layer const* get_thumb() const
	{
		return m_thumb;
	}
	t_bitmap_layer const* get_down_pressed() const
	{
		return m_down_pressed;
	}
	t_bitmap_layer const* get_down_released() const
	{
		return m_down_released;
	}
	t_bitmap_layer const* get_up_released() const
	{
		return m_up_released;
	}
	t_bitmap_layer const* get_up_pressed() const
	{
		return m_up_pressed;
	}

protected:
	t_bitmap_layer const* m_background;
	t_bitmap_layer const* m_down_pressed;
	t_bitmap_layer const* m_down_released;
	t_bitmap_layer const* m_thumb;
	t_bitmap_layer const* m_up_pressed;
	t_bitmap_layer const* m_up_released;
}; // SIZE(t_scrollbar_bitmaps, 0x2c)

#endif
