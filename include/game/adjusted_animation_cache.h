// The animation of another cache with another brightness. The copy exists as
// long as something uses it.
#ifndef ADJUSTED_ANIMATION_CACHE_H
#define ADJUSTED_ANIMATION_CACHE_H

#include "fixed_ints.h"
#include "animation.h"
#include "cached_ptr.h"

class t_adjusted_animation_cache_data : public t_abstract_cache_data<t_animation>
{
public:
	t_adjusted_animation_cache_data(t_abstract_cache<t_animation> const& source, i32 brightness);
	virtual ~t_adjusted_animation_cache_data();

protected:
	virtual void         add_reference();
	virtual t_animation* do_get(t_progress_handler* handler);
	virtual void         remove_reference();

	t_abstract_cache<t_animation> m_source;
	i32                           m_brightness;
	i32                           m_reference_count;
	t_animation*                  m_data;
};

class t_adjusted_animation_cache : public t_abstract_cache<t_animation>
{
public:
	t_adjusted_animation_cache()
		: t_abstract_cache<t_animation>(NULL)
	{
	}
	t_adjusted_animation_cache(t_abstract_cache<t_animation> const& source, i32 brightness);
};

inline t_adjusted_animation_cache::t_adjusted_animation_cache(t_abstract_cache<t_animation> const& source, i32 brightness)
	: t_abstract_cache<t_animation>(new t_adjusted_animation_cache_data(source, brightness))
{
}

#endif
