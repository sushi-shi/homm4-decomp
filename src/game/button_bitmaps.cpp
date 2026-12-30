#include "precompiled.h"

#include "button_bitmaps.h"

VA(0x005a2470, 0x50a)
t_button_bitmaps::t_button_bitmaps(t_bitmap_group_24 const& group)
	: t_bitmap_group(group)
{
	t_bitmap_layer const* layer = NULL;

	m_up_bitmap = find("released");
	layer = find("released_text");
	if (layer != NULL)
		m_up_rect = layer->get_rect();
	m_down_bitmap = find("pressed");
	layer = find("pressed_text");
	if (layer != NULL)
		m_down_rect = layer->get_rect();
	m_disabled_bitmap = find("disabled");
	layer = find("disabled_text");
	if (layer != NULL)
		m_disabled_rect = layer->get_rect();
	m_highlighted_bitmap = find("highlighted");
	layer = find("highlighted_text");
	if (layer != NULL)
		m_highlighted_rect = layer->get_rect();
	m_highlighted_pressed_bitmap = find("highlighted_pressed");
	layer = find("highlighted_pressed_text");
	if (layer != NULL)
		m_highlighted_pressed_rect = layer->get_rect();
}
