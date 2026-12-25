// A small part of the mini map in a frame.
#include "precompiled.h"

#include "micro_map_window.h"

#include "abstract_tile.h"
#include "convert_16_bit.h"
#include "map_rect_2d.h"
#include "paint_surface.h"
#include "tile_size.h"
#include "va.h"

#include <assert.h>

VA(0x0079b910, 0x1cd)
t_micro_map_renderer::t_micro_map_renderer(t_abstract_adventure_map const& adventure_map, int level, int team,
                                           t_screen_point const& size, t_cached_ptr<t_bitmap_layer> frame,
                                           t_map_rect_2d const& cells)
	: t_mini_map_renderer(adventure_map, team), m_frame(frame), m_window(0)
{
	assert(m_frame.get() != 0);
	set_view_level(level);
	resize(size);

	t_screen_rect        rect = get_extent(get_tile_rect(cells.top_left), get_tile_rect(cells.bottom_right - t_map_point_2d(1, 1)));
	t_screen_rect const& frame_rect = m_frame->get_rect();

	m_frame_position = rect.top_left() + (rect.size() - frame_rect.size()) / 2 - frame_rect.top_left();
}

VA(0x0079bb00, 0xef)
t_micro_map_renderer::~t_micro_map_renderer()
{
	if (m_window != 0)
		m_window->set_renderer(0);
}

VA(0x0079bbf0, 0x1b1)
t_shared_ptr<t_abstract_bitmap<unsigned short> > t_micro_map_renderer::create_back_buffer(t_screen_point const& size)
{
	m_back_buffer = new t_dib_section<unsigned short>(size.x, size.y, g_red_16_bit_mask, g_green_16_bit_mask, g_blue_16_bit_mask);
	return m_back_buffer;
}

VA(0x0079bdb0, 0x14)
void t_micro_map_renderer::on_rect_dirtied(t_screen_rect const& rect)
{
	if (m_window != 0)
		m_window->on_rect_dirtied(rect);
}

void t_micro_map_renderer::on_view_level_changed(int level)
{
}

void t_micro_map_renderer::on_view_resized(t_screen_point const& size)
{
}

void t_micro_map_renderer::update(t_screen_rect const& rect)
{
	t_mini_map_renderer::update(rect);

	t_screen_rect frame_rect = m_frame_position + m_frame->get_rect();

	if (intersect(frame_rect, rect))
	{
		frame_rect = intersection(frame_rect, rect);
		m_frame->draw_to(frame_rect - m_frame_position, *m_back_buffer, frame_rect.top_left());
	}
}

VA(0x0079bdd0, 0x4b)
t_micro_map_window::t_micro_map_window(t_screen_point const& position, t_window* parent)
	: t_window(t_screen_rect(position, t_screen_point(0, 0)), k_opaque, parent)
{
}

VA(0x0079be40, 0x79)
t_micro_map_window::~t_micro_map_window()
{
	if (m_renderer != 0)
		set_renderer(0);
}

VA(0x0079bec0, 0x1a5)
void t_micro_map_window::paint(t_paint_surface& surface)
{
	if (m_renderer != 0)
	{
		t_screen_rect const& rect = surface.get_rect();

		m_renderer->update(rect);
		surface.draw_direct(rect.top_left(), *m_renderer->m_back_buffer, rect);
	}
}

VA(0x0079c070, 0x124)
void t_micro_map_window::set_renderer(t_micro_map_renderer* new_renderer)
{
	t_counted_ptr<t_micro_map_renderer> renderer = new_renderer;

	if (new_renderer == m_renderer)
		return;
	if (m_renderer != 0)
		m_renderer->m_window = 0;
	m_renderer = new_renderer;

	t_screen_point size;

	if (m_renderer != 0)
	{
		if (m_renderer->m_window != 0)
		{
			assert(m_renderer->m_window->m_renderer == m_renderer);
			m_renderer->m_window->set_renderer(0);
		}
		m_renderer->m_window = this;
		size = m_renderer->get_view_size();
	}
	else
		size = t_screen_point(0, 0);
	move_screen_rect(t_screen_rect(get_screen_rect().top_left(), size), true);
	invalidate();
}

void t_micro_map_window::on_rect_dirtied(t_screen_rect const& rect)
{
	invalidate(rect);
}
