// Pictures without transparency that are read from the resource files.
#ifndef BITMAP_RAW_CACHE_H
#define BITMAP_RAW_CACHE_H

#include <string>

#include "abstract_resource_cache.h"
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

class t_bitmap_raw_cache_data : public t_abstract_resource_cache_data<t_bitmap_raw_16>
{
public:
	t_bitmap_raw_cache_data(std::string const& name)
		: t_abstract_resource_cache_data<t_bitmap_raw_16>(name)
	{
	}

protected:
	virtual char const*      get_prefix() const;
	virtual t_bitmap_raw_16* do_read(std::streambuf& stream, t_progress_handler* handler);
};

#endif
