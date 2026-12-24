// The size of the view of the battlefield for each resolution of the screen.
#include "precompiled.h"

#include "battlefield_metrics.h"

#include "va.h"

#include <assert.h>

inline t_battlefield_view_size::t_battlefield_view_size(t_screen_point const& new_size)
	: size(new_size),
	  ratio(t_rational<int>(new_size.x, k_battlefield_width), t_rational<int>(new_size.y, k_battlefield_height))
{
}

VA(0x005840e0, 0x16d)
t_battlefield_view_size const& get_battlefield_view_size(t_battlefield_view_size_id id)
{
	assert(id >= 0 && id < k_battlefield_view_size_count);
	static t_battlefield_view_size sizes[k_battlefield_view_size_count] = {
		t_battlefield_view_size(t_screen_point(691, 600)),
		t_battlefield_view_size(t_screen_point(885, 768)),
		t_battlefield_view_size(t_screen_point(1180, 1024))
	};

	return sizes[id];
}

VA(0x00584260, 0x35)
t_battlefield_view_size_id compute_view_size_id(t_screen_point const& screen_size)
{
	if (screen_size == t_screen_point(800, 600))
		return k_battlefield_view_800;
	if (screen_size == t_screen_point(1024, 768))
		return k_battlefield_view_1024;
	assert(screen_size == t_screen_point(1280, 1024));
	return k_battlefield_view_1280;
}
