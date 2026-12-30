// The image of another cache with another brightness. The copy exists as long as something uses it.
#ifndef ADJUSTED_BITMAP_CACHE_H
#define ADJUSTED_BITMAP_CACHE_H

#include "fixed_ints.h"
#include "bitmap_group.h"
#include "cached_ptr.h"

class t_adjusted_bitmap_cache_data : public t_abstract_cache_data<t_bitmap_group>
{
public:
	t_adjusted_bitmap_cache_data(t_abstract_cache<t_bitmap_group> const& source, i32 brightness);
	virtual ~t_adjusted_bitmap_cache_data();

protected:
	virtual void            add_reference();
	virtual t_bitmap_group* do_get(t_progress_handler* handler);
	virtual void            remove_reference();

	t_abstract_cache<t_bitmap_group> m_source;
	i32                              m_brightness;
	i32                              m_reference_count;
	t_bitmap_group*                  m_data;
};

class t_adjusted_bitmap_cache : public t_abstract_cache<t_bitmap_group>
{
public:
	t_adjusted_bitmap_cache()
		: t_abstract_cache<t_bitmap_group>(NULL)
	{
	}
	t_adjusted_bitmap_cache(t_abstract_cache<t_bitmap_group> const& source, i32 brightness);
};

inline t_adjusted_bitmap_cache::t_adjusted_bitmap_cache(t_abstract_cache<t_bitmap_group> const& source, i32 brightness)
	: t_abstract_cache<t_bitmap_group>(new t_adjusted_bitmap_cache_data(source, brightness))
{
}

#endif
