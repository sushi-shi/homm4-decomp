#include "precompiled.h"

#include "battlefield_metrics.h"
#include "screen_resolution.h"

#include <assert.h>

t_battlefield_view_size::t_battlefield_view_size(t_screen_point const& new_size)
	: size(new_size),
	  ratio(t_rational<int>(new_size.x, k_battlefield_width), t_rational<int>(new_size.y, k_battlefield_height))
{
}

// Each view is as high as the screen, and as wide as the shape of the battlefield asks for, 1180
// to 1024.
VA(0x005840e0, 0x16d)
t_battlefield_view_size const& get_battlefield_view_size(t_battlefield_view_size_id id)
{
	assert(id >= 0 && id < k_battlefield_view_size_count);
	static t_battlefield_view_size sizes[k_battlefield_view_size_count] = {
		t_screen_point(691, k_low_resolution_height),
		t_screen_point(885, k_medium_resolution_height),
		t_screen_point(k_battlefield_width, k_battlefield_height)
	};

	return sizes[id];
}

VA(0x00584260, 0x35)
t_battlefield_view_size_id compute_view_size_id(t_screen_point const& screen_size)
{
	if (screen_size == t_screen_point(k_low_resolution_width, k_low_resolution_height))
		return k_battlefield_view_800;
	if (screen_size == t_screen_point(k_medium_resolution_width, k_medium_resolution_height))
		return k_battlefield_view_1024;
	assert(screen_size == t_screen_point(k_high_resolution_width, k_high_resolution_height));
	return k_battlefield_view_1280;
}
