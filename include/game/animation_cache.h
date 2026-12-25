// An animation of the resource files, with the colors of the screen.
#ifndef ANIMATION_CACHE_H
#define ANIMATION_CACHE_H

#include "abstract_resource_cache.h"
#include "animation.h"

class t_animation_cache : public t_conversion_cache<t_animation_24, t_animation>
{
public:
	t_animation_cache()
	{
	}
	t_animation_cache(std::string const& name)
		: t_conversion_cache<t_animation_24, t_animation>(name)
	{
	}

protected:
	t_animation_cache(t_conversion_cache_data<t_animation_24, t_animation>* data)
		: t_conversion_cache<t_animation_24, t_animation>(data)
	{
	}
}; // SIZE(t_animation_cache, 0xc)

#endif
