// Images that are read from the resource files.
#ifndef BITMAP_GROUP_CACHE_H
#define BITMAP_GROUP_CACHE_H

#include "cached_ptr.h"
#include "bitmap_group.h"

#include <string>

class t_bitmap_group_cache : public t_abstract_cache<t_bitmap_group>
{
public:
	t_bitmap_group_cache()
		: t_abstract_cache<t_bitmap_group>(0)
	{
	}
	t_bitmap_group_cache(std::string const& name, double scale = 1.0);
};

#endif
