#include "precompiled.h"

#include "bitmap_group_cache.h"

#include "bitmap_group.h"
#include "scale_bitmap.h"

char const* t_bitmap_group_cache_data::get_prefix() const
{
	return t_resource_traits<t_bitmap_group_24>::prefix;
}

t_bitmap_group* t_bitmap_group_cache_data::do_read(std::streambuf& stream, t_progress_handler* handler)
{
	t_bitmap_group*   result = NULL;
	t_bitmap_group_24 group;

	if (group.read(stream, handler))
		result = new t_bitmap_group(group);
	return result;
}

namespace
{
	class t_scaled_bitmap_group_cache_data : public t_bitmap_group_cache_data
	{
	public:
		t_scaled_bitmap_group_cache_data(std::string const& name, double scale)
			: t_bitmap_group_cache_data(name)
		{
			m_scale = scale;
		}

	protected:
		virtual t_bitmap_group* do_read(std::streambuf& stream, t_progress_handler* handler);

		double m_scale;
	};

	t_bitmap_group* t_scaled_bitmap_group_cache_data::do_read(std::streambuf& stream, t_progress_handler* handler)
	{
		t_bitmap_group*   result = NULL;
		t_bitmap_group_24 group;

		if (!group.read(stream, handler))
			return NULL;
		result = new t_bitmap_group;
		scale_group(group, *result, m_scale);
		return result;
	}
}

t_bitmap_group_cache::t_bitmap_group_cache(std::string const& name, double scale)
	: t_abstract_cache<t_bitmap_group>(NULL)
{
	if (scale == 1.0)
		set(new t_bitmap_group_cache_data(name));
	else
		set(new t_scaled_bitmap_group_cache_data(name, scale));
}
