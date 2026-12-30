// The animation of another cache with another brightness. The copy exists as
// long as something uses it.
//
// Evidence: the debug build has the constructor of t_adjusted_animation_cache as an inline
// function of town_window.
#ifndef ADJUSTED_ANIMATION_CACHE_H
#define ADJUSTED_ANIMATION_CACHE_H

#include "animation.h"
#include "cached_ptr.h"

class t_adjusted_animation_cache_data : public t_abstract_cache_data<t_animation>
{
public:
	t_adjusted_animation_cache_data(t_abstract_cache<t_animation> const& source, int brightness);
	virtual ~t_adjusted_animation_cache_data();

protected:
	virtual void         add_reference();
	virtual t_animation* do_get(t_progress_handler* handler);
	virtual void         remove_reference();

	t_abstract_cache<t_animation> m_source;
	int                           m_brightness;
	int                           m_reference_count;
	t_animation*                  m_data;
}; // SIZE(t_adjusted_animation_cache_data, 0x20)

class t_adjusted_animation_cache : public t_abstract_cache<t_animation>
{
public:
	t_adjusted_animation_cache()
		: t_abstract_cache<t_animation>(NULL)
	{
	}
	t_adjusted_animation_cache(t_abstract_cache<t_animation> const& source, int brightness);
}; // SIZE(t_adjusted_animation_cache, 0x8)

inline t_adjusted_animation_cache::t_adjusted_animation_cache(t_abstract_cache<t_animation> const& source, int brightness)
	: t_abstract_cache<t_animation>(new t_adjusted_animation_cache_data(source, brightness))
{
}

#endif
