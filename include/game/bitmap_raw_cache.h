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

// Evidence: its name is a global one, where t_scaled_bitmap_raw_cache_data stands in the unnamed
// namespace of the source. So do the classes of all other caches that a source keeps for itself,
// and bitmap_group_cache.h, of which this is a copy, has its class in the header.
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
}; // SIZE(t_bitmap_raw_cache_data, 0x48)

#endif
