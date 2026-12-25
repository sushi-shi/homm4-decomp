#include "precompiled.h"

#include "bitmap_group_cache.h"

#include "abstract_resource_cache.h"
#include "bitmap_group.h"
#include "bitmap_group_24.h"
#include "scale_bitmap.h"
#include "va.h"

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
};

VA(0x0058f850, 0x6)
char const* t_bitmap_group_cache_data::get_prefix() const
{
	return t_resource_traits<t_bitmap_group_24>::prefix;
}

VA(0x0058f860, 0xbe)
t_bitmap_group* t_bitmap_group_cache_data::do_read(std::streambuf& stream, t_progress_handler* handler)
{
	t_bitmap_group*   result = 0;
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

	VA(0x0058f920, 0x11a)
	t_bitmap_group* t_scaled_bitmap_group_cache_data::do_read(std::streambuf& stream, t_progress_handler* handler)
	{
		t_bitmap_group*   result = 0;
		t_bitmap_group_24 group;

		if (!group.read(stream, handler))
			return 0;
		result = new t_bitmap_group;
		scale_group(group, *result, m_scale);
		return result;
	}
}

VA(0x0058fa40, 0x151)
t_bitmap_group_cache::t_bitmap_group_cache(std::string const& name, double scale)
{
	if (scale == 1.0)
		set(new t_bitmap_group_cache_data(name));
	else
		set(new t_scaled_bitmap_group_cache_data(name, scale));
}
