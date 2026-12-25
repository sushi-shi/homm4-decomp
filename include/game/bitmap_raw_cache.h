// Pictures without transparency that are read from the resource files.
#ifndef BITMAP_RAW_CACHE_H
#define BITMAP_RAW_CACHE_H

#include <string>

#include "bitmap_raw.h"
#include "cached_ptr.h"

class t_bitmap_raw_cache : public t_abstract_cache<t_bitmap_raw_16>
{
public:
	// Never called.
	t_bitmap_raw_cache()
	{
	}
	t_bitmap_raw_cache(std::string const& name);
};

#endif
