#include "precompiled.h"

#include "scrollbar_bitmaps.h"

#include "va.h"

VA(0x0083caa0, 0x34b)
t_scrollbar_bitmaps::t_scrollbar_bitmaps(t_bitmap_group_24 const& group)
	: t_bitmap_group(group)
{
	m_background = find("background");
	m_thumb = find("thumb");
	m_up_pressed = find("up_pressed");
	m_up_released = find("up_released");
	m_down_pressed = find("down_pressed");
	m_down_released = find("down_released");
}
