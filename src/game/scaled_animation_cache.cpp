#include "precompiled.h"

#include "animation.h"
#include "main_window.h"
#include "scale_bitmap.h"
// Ours, not proven: the place of this line among the others.
#include "scaled_animation_cache.h"

t_animation* t_scaled_animation_cache_data::do_read(std::streambuf& stream, t_progress_handler* handler)
{
	t_animation*   result = NULL;
	t_animation_24 animation;

	if (animation.read(stream, handler))
	{
		t_screen_rect  window_rect = get_main_window_rect(); // Never read
		t_screen_point origin = m_origin;

		if (animation.size() > 0)
			origin -= animation.front().get_rect().top_left();
		animation.offset(origin);
		if (m_scale == 1.0)
			result = new t_animation(animation);
		else
		{
			t_screen_point base_point = animation.get_base_point();

			base_point.x *= m_scale;
			base_point.y *= m_scale;
			result = new t_animation;
			result->set_frame_delay(animation.get_frame_delay());
			result->set_frame_order(animation.get_frame_order());
			result->set_base_point(base_point);
			result->set_is_valid(animation.x_is_valid(), animation.y_is_valid());
			scale_group(animation, *result, m_scale);
		}
	}
	return result;
}

t_scaled_animation_cache::t_scaled_animation_cache(std::string const& name, double scale)
	: t_animation_cache(NULL)
{
	m_data = new t_scaled_animation_cache_data(name, scale);
	set(m_data);
}

void t_scaled_animation_cache::set_origin(t_screen_point origin)
{
	m_data->set_origin(origin);
}
