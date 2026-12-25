// Pictures without transparency that are read from the resource files.
#ifndef BITMAP_RAW_CACHE_H
#define BITMAP_RAW_CACHE_H

#include <string>

#include "bitmap_raw.h"
#include "cached_ptr.h"

class t_bitmap_raw_cache : public t_abstract_cache<t_bitmap_raw_16>
{
public:
	// Dead in retail (never called).
	//
	// Evidence: only with a constructor in the class does the compiler write its virtual members in
	// front of those of the data, as the executable and the debug build have them;
	// t_combat_object_model_cache has the same.
	t_bitmap_raw_cache()
	{
	}
	t_bitmap_raw_cache(std::string const& name);
};

#endif
