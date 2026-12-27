// The size of the view of the battlefield for each resolution of the screen.
#ifndef BATTLEFIELD_METRICS_H
#define BATTLEFIELD_METRICS_H

#include "fixed_ints.h"
#include "battlefield_size.h"
#include "point_2d.h"
#include "rational.h"
#include "screen_point.h"

// The width of the screen that a view of the battlefield is for.
enum t_battlefield_view_size_id : i32
{
	k_battlefield_view_800,
	k_battlefield_view_1024,
	k_battlefield_view_1280,

	k_battlefield_view_size_count
};

struct t_battlefield_view_size
{
	t_battlefield_view_size(t_screen_point const& new_size);

	t_screen_point               size;
	t_point_2d<t_rational<i32> > ratio; // to the whole battlefield
};

t_battlefield_view_size_id     compute_view_size_id(t_screen_point const& screen_size);
t_battlefield_view_size const& get_battlefield_view_size(t_battlefield_view_size_id id);

#endif
