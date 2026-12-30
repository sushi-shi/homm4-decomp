// Images that are read from the resource files.
#ifndef BITMAP_GROUP_CACHE_H
#define BITMAP_GROUP_CACHE_H

#include <string>

#include "abstract_resource_cache.h"
#include "cached_ptr.h"

class t_bitmap_group;

class t_bitmap_group_cache : public t_abstract_cache<t_bitmap_group>
{
public:
	t_bitmap_group_cache()
		: t_abstract_cache<t_bitmap_group>(NULL)
	{
	}
	t_bitmap_group_cache(std::string const& name, double scale = 1.0);
}; // SIZE(t_bitmap_group_cache, 0x8)

// Evidence: t_layout_cache_data of town_window.cpp has this class among its bases
// in the type information.
class t_bitmap_group_cache_data : public t_abstract_resource_cache_data<t_bitmap_group>
{
public:
	t_bitmap_group_cache_data(std::string const& name)
		: t_abstract_resource_cache_data<t_bitmap_group>(name)
	{
	}

protected:
	virtual char const*     get_prefix() const;
	virtual t_bitmap_group* do_read(std::streambuf& stream, t_progress_handler* handler);
}; // SIZE(t_bitmap_group_cache_data, 0x48)

#endif
