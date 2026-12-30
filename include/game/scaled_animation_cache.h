// An animation of the resource files that is made larger or smaller when it is read.
//
// Evidence: the constructor (0x00810990) and set_origin (0x00810b90) have the data.
#ifndef SCALED_ANIMATION_CACHE_H
#define SCALED_ANIMATION_CACHE_H

#include "animation_cache.h"
#include "screen_point.h"

class t_scaled_animation_cache_data;

class t_scaled_animation_cache : public t_animation_cache
{
public:
	t_scaled_animation_cache()
		: t_animation_cache(NULL)
	{
		m_data = NULL;
	}
	t_scaled_animation_cache(std::string const& name, double scale);

	void set_origin(t_screen_point origin);

private:
	t_scaled_animation_cache_data* m_data;
}; // SIZE(t_scaled_animation_cache, 0x10)

class t_scaled_animation_cache_data : public t_conversion_cache_data<t_animation_24, t_animation>
{
public:
	t_scaled_animation_cache_data(std::string const& name, double scale)
		: t_conversion_cache_data<t_animation_24, t_animation>(name), m_origin(0, 0)
	{
		m_scale = scale;
	}

	void set_origin(t_screen_point origin)
	{
		m_origin = origin;
	}

private:
	virtual t_animation* do_read(std::streambuf& stream, t_progress_handler* handler);

	t_screen_point m_origin; // the point of the pictures that keeps its place
	double         m_scale;
}; // SIZE(t_scaled_animation_cache_data, 0x58)

#endif
