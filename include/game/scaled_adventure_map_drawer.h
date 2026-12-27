// Draws a part of the adventure map in a smaller size.
#ifndef SCALED_ADVENTURE_MAP_DRAWER_H
#define SCALED_ADVENTURE_MAP_DRAWER_H

#include "fixed_ints.h"
#include "abstract_bitmap.h"
#include "owned_ptr.h"
#include "screen_point.h"
#include "screen_rect.h"

class t_abstract_adventure_map;

class t_scaled_adventure_map_drawer
{
public:
	// Every n-th pixel of every n-th row is drawn.
	enum t_scale : i32
	{
		k_scale_1,
		k_scale_2,
		k_scale_4,
		k_scale_8,
		k_scale_16,
		k_scale_count
	};

	t_scaled_adventure_map_drawer(t_abstract_adventure_map const& adventure_map, i32 level, i32 team);
	~t_scaled_adventure_map_drawer();

	i32  get_team_view() const;
	i32  get_view_level() const;
	void set_team_view(i32 team);
	void set_view_level(i32 level);

	// The rectangle is given in the coordinates of the scaled map.
	void operator()(t_scale scale, t_screen_rect const& rect, t_abstract_bitmap<u16>& dest,
                 t_screen_point const& dest_pos) const;

private:
	class t_impl;

	t_owned_ptr<t_impl> m_impl;
};

i32            get_factor(t_scaled_adventure_map_drawer::t_scale scale);
i32            get_shift(t_scaled_adventure_map_drawer::t_scale scale);
t_screen_point scale(t_screen_point const& point, t_scaled_adventure_map_drawer::t_scale scale);
t_screen_rect  scale(t_screen_rect const& rect, t_scaled_adventure_map_drawer::t_scale scale);
t_screen_point unscale(t_screen_point const& point, t_scaled_adventure_map_drawer::t_scale scale);
t_screen_rect  unscale(t_screen_rect const& rect, t_scaled_adventure_map_drawer::t_scale scale);

#endif
