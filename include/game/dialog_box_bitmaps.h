// The image of a dialog box: a layer for each part of the frame.
#ifndef DIALOG_BOX_BITMAPS_H
#define DIALOG_BOX_BITMAPS_H

#include "bitmap_group.h"

class t_dialog_box_bitmaps : public t_bitmap_group
{
public:
	t_dialog_box_bitmaps(t_bitmap_group_24 const& group);

	t_bitmap_layer const* get_top_left() const
	{
		return m_top_left;
	}
	t_bitmap_layer const* get_top() const
	{
		return m_top;
	}
	t_bitmap_layer const* get_top_right() const
	{
		return m_top_right;
	}
	t_bitmap_layer const* get_left() const
	{
		return m_left;
	}
	t_bitmap_layer const* get_right() const
	{
		return m_right;
	}
	t_bitmap_layer const* get_bottom_left() const
	{
		return m_bottom_left;
	}
	t_bitmap_layer const* get_bottom() const
	{
		return m_bottom;
	}
	t_bitmap_layer const* get_bottom_right() const
	{
		return m_bottom_right;
	}
	t_bitmap_layer const* get_background() const
	{
		return m_background;
	}

protected:
	t_bitmap_layer const* m_top_left;
	t_bitmap_layer const* m_top;
	t_bitmap_layer const* m_top_right;
	t_bitmap_layer const* m_left;
	t_bitmap_layer const* m_background;
	t_bitmap_layer const* m_right;
	t_bitmap_layer const* m_bottom_left;
	t_bitmap_layer const* m_bottom;
	t_bitmap_layer const* m_bottom_right;
}; // SIZE(t_dialog_box_bitmaps, 0x38)

#endif
