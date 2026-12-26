#include "precompiled.h"

// Chosen for the match, not proven: the class is named here, in front of the header that uses it.
// Without it the type information does not call t_bitmap_raw_cache_data ambiguous, which the
// original does, and no table of the link can put that right.
class t_progress_handler;

#include "bitmap_raw_cache.h"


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

namespace
{
	class t_scaled_bitmap_raw_cache_data : public t_bitmap_raw_cache_data
	{
	public:
		t_scaled_bitmap_raw_cache_data(std::string const& name, double scale)
			: t_bitmap_raw_cache_data(name)
		{
			m_scale = scale;
		}

	protected:
		virtual t_bitmap_raw_16* do_read(std::streambuf& stream, t_progress_handler* handler);

		double m_scale;
	};

	// Dead in retail (never called): nothing makes a picture of this kind in a scale. The picture
	// stays empty, since the scaling was never written.
	t_bitmap_raw_16* t_scaled_bitmap_raw_cache_data::do_read(std::streambuf& stream, t_progress_handler* handler)
	{
		t_bitmap_raw_16* result = 0;
		t_bitmap_raw_24  bitmap;

		if (!bitmap.read(stream, handler))
			return 0;
		result = new t_bitmap_raw_16;
		return result;
	}
}

VA(0x00599ae0, 0xc4)
t_bitmap_raw_cache::t_bitmap_raw_cache(std::string const& name)
	: t_abstract_cache<t_bitmap_raw_16>(0)
{
	set(new t_bitmap_raw_cache_data(name));
}
