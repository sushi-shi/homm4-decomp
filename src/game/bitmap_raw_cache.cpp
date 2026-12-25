#include "precompiled.h"

#include "bitmap_raw_cache.h"

#include "abstract_resource_cache.h"
#include "va.h"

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

VA(0x00599a40, 0x6)
char const* t_bitmap_raw_cache_data::get_prefix() const
{
	return t_resource_traits<t_bitmap_raw_24>::prefix;
}

VA(0x00599a50, 0x8d)
t_bitmap_raw_16* t_bitmap_raw_cache_data::do_read(std::streambuf& stream, t_progress_handler* handler)
{
	t_bitmap_raw_16* result = 0;
	t_bitmap_raw_24  bitmap;

	if (bitmap.read(stream, handler))
		result = new t_bitmap_raw_16(bitmap);
	return result;
}

VA(0x00599ae0, 0xc4)
t_bitmap_raw_cache::t_bitmap_raw_cache(std::string const& name)
	: t_abstract_cache<t_bitmap_raw_16>(0)
{
	set(new t_bitmap_raw_cache_data(name));
}
