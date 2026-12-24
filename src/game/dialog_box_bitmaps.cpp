#include "precompiled.h"

#include "dialog_box_bitmaps.h"

#include "va.h"

VA(0x006774d0, 0x417)
t_dialog_box_bitmaps::t_dialog_box_bitmaps(t_bitmap_group_24 const& group)
	: t_bitmap_group(group)
{
	m_top_left = find("top_left");
	m_top = find("top");
	m_top_right = find("top_right");
	m_left = find("left");
	m_background = find("background");
	m_right = find("right");
	m_bottom_left = find("bottom_left");
	m_bottom = find("bottom");
	m_bottom_right = find("bottom_right");
}
