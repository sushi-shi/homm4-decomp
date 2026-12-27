#include "precompiled.h"

#include "scaled_adventure_map_drawer.h"

#include <algorithm>
#include <assert.h>

#include "map_renderer.h"
#include "tile_size.h"

namespace
{
	struct t_scale_info
	{
		i32 factor;
		i32 shift;
	};
}

static t_scale_info const k_scale_info[t_scaled_adventure_map_drawer::k_scale_count] = {
	{ 1, 0 },
	{ 2, 1 },
	{ 4, 2 },
	{ 8, 3 },
	{ 16, 4 }
};

// The map is drawn in squares of this size.
static t_screen_point const k_buffer_size(256, 256);

class t_scaled_adventure_map_drawer::t_impl : public t_map_renderer_client
{
public:
	t_impl(t_abstract_adventure_map const& adventure_map, i32 level, i32 team);

	virtual t_shared_ptr<t_abstract_bitmap<u16> > create_back_buffer(t_screen_point const& size);
	virtual void                                             on_rects_dirtied(std::vector<t_screen_rect> const& rects);

	t_map_renderer                                   map_renderer;
	t_shared_ptr<t_abstract_bitmap<u16> > back_buffer;
};

namespace
{
	void scaled_blt(t_abstract_bitmap<u16> const& source, t_screen_point const& source_pos,
                 t_abstract_bitmap<u16>& dest, t_screen_point const& dest_pos, t_screen_point const& size,
                 t_scaled_adventure_map_drawer::t_scale scale)
	{
		assert(scale >= 0 && scale < t_scaled_adventure_map_drawer::k_scale_count);

		i32                   factor = k_scale_info[scale].factor;
		u16 const* source_row = source.advance_line(source.get_data_ptr(), source_pos.y) + source_pos.x;
		u16*       dest_row = dest.advance_line(dest.get_data_ptr(), dest_pos.y) + dest_pos.x;

		for (i32 y = 0; y < size.y; y++)
		{
			u16 const* source_ptr = source_row;
			u16*       dest_ptr = dest_row;

			for (i32 x = 0; x < size.x; x++)
			{
				*dest_ptr = *source_ptr;
				source_ptr += factor;
				dest_ptr++;
			}
			source_row = source.advance_line(source_row, factor);
			dest_row = dest.advance_line(dest_row);
		}
	}
}

t_scaled_adventure_map_drawer::t_impl::t_impl(t_abstract_adventure_map const& adventure_map, i32 level, i32 team)
	: map_renderer(*this, adventure_map), back_buffer(new t_memory_bitmap<u16>(k_buffer_size.x, k_buffer_size.y))
{
	map_renderer.enable_animation(false);
	map_renderer.set_view_level(level);
	map_renderer.set_team_view(team);
}

// Always the same buffer, so t_map_renderer::move_view copies it onto itself if a block
// overlaps the one drawn before it and has another size. bit_blt cannot do that; the blocks of
// one picture never overlap.
t_shared_ptr<t_abstract_bitmap<u16> >
t_scaled_adventure_map_drawer::t_impl::create_back_buffer(t_screen_point const& size)
{
	assert(size.x <= k_buffer_size.x);
	assert(size.y <= k_buffer_size.y);
	return back_buffer;
}

void t_scaled_adventure_map_drawer::t_impl::on_rects_dirtied(std::vector<t_screen_rect> const& rects)
{
	std::vector<t_screen_rect>::const_iterator stop = rects.end();
	std::vector<t_screen_rect>::const_iterator rect;

	for (rect = rects.begin(); rect != stop; rect++)
		map_renderer.update(*rect);
}

t_scaled_adventure_map_drawer::t_scaled_adventure_map_drawer(t_abstract_adventure_map const& adventure_map, i32 level, i32 team)
	: m_impl(new t_impl(adventure_map, level, team))
{
}

t_scaled_adventure_map_drawer::~t_scaled_adventure_map_drawer()
{
}

i32 t_scaled_adventure_map_drawer::get_team_view() const
{
	return m_impl->map_renderer.get_team_view();
}

i32 t_scaled_adventure_map_drawer::get_view_level() const
{
	return m_impl->map_renderer.get_view_level();
}

// Never called.
void t_scaled_adventure_map_drawer::set_team_view(i32 team)
{
	m_impl->map_renderer.set_team_view(team);
}

void t_scaled_adventure_map_drawer::set_view_level(i32 level)
{
	m_impl->map_renderer.set_view_level(level);
}

void t_scaled_adventure_map_drawer::operator()(t_scale scale, t_screen_rect const& rect,
                                               t_abstract_bitmap<u16>& dest, t_screen_point const& dest_pos) const
{
	assert(scale >= 0 && scale < k_scale_count);

	t_impl&             impl = *m_impl;
	t_scale_info const& info = k_scale_info[scale];
	i32                 shift = info.shift;
	t_screen_rect       unscaled_rect = rect << shift;
	t_screen_rect       block_rect;

	block_rect.top = unscaled_rect.top;
	block_rect.bottom = block_rect.top + k_buffer_size.y;

	t_screen_point dest_point;

	dest_point.y = dest_pos.y;
	while (block_rect.top < unscaled_rect.bottom)
	{
		block_rect.left = unscaled_rect.left;
		block_rect.right = block_rect.left + k_buffer_size.x;
		dest_point.x = dest_pos.x;
		while (block_rect.left < unscaled_rect.right)
		{
			assert(intersect(unscaled_rect, block_rect));

			t_screen_rect draw_rect = intersection(unscaled_rect, block_rect);

			impl.map_renderer.move_view(draw_rect.top_left(), draw_rect.size());
			scaled_blt(*impl.back_buffer, t_screen_point(0, 0), dest, dest_point, draw_rect.size() >> shift, scale);
			block_rect.left = block_rect.right;
			block_rect.right += k_buffer_size.x;
			dest_point.x += k_buffer_size.x >> shift;
		}
		block_rect.top = block_rect.bottom;
		block_rect.bottom += k_buffer_size.y;
		dest_point.y += k_buffer_size.y >> shift;
	}
	impl.map_renderer.move_view(t_screen_point(0, 0), t_screen_point(0, 0));
}

// Never called.
i32 get_factor(t_scaled_adventure_map_drawer::t_scale scale)
{
	assert(scale >= 0 && scale < t_scaled_adventure_map_drawer::k_scale_count);
	return k_scale_info[scale].factor;
}

// Never called.
i32 get_shift(t_scaled_adventure_map_drawer::t_scale scale)
{
	assert(scale >= 0 && scale < t_scaled_adventure_map_drawer::k_scale_count);
	return k_scale_info[scale].shift;
}

t_screen_point scale(t_screen_point const& point, t_scaled_adventure_map_drawer::t_scale scale)
{
	assert(scale >= 0 && scale < t_scaled_adventure_map_drawer::k_scale_count);
	return point >> k_scale_info[scale].shift;
}

// Never called.
t_screen_rect scale(t_screen_rect const& rect, t_scaled_adventure_map_drawer::t_scale scale)
{
	assert(scale >= 0 && scale < t_scaled_adventure_map_drawer::k_scale_count);
	return rect >> k_scale_info[scale].shift;
}

t_screen_point unscale(t_screen_point const& point, t_scaled_adventure_map_drawer::t_scale scale)
{
	assert(scale >= 0 && scale < t_scaled_adventure_map_drawer::k_scale_count);
	return point << k_scale_info[scale].shift;
}

// Never called.
t_screen_rect unscale(t_screen_rect const& rect, t_scaled_adventure_map_drawer::t_scale scale)
{
	assert(scale >= 0 && scale < t_scaled_adventure_map_drawer::k_scale_count);
	return rect << k_scale_info[scale].shift;
}
