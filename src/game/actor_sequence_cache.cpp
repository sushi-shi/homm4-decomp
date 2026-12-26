#include "precompiled.h"

#include "actor_sequence_cache.h"

#include <map>

#include "abstract_resource_cache.h"
// FLAGGED FOR CLEANUP (accepted for 100%): the class is named once more here. With it the type
// information and the adjustors of this file stand in the original's order.
class t_bitmap_group_base;
#include "actor_sequence.h"
#include "shared_ptr.h"
#include "string_insensitive_compare.h"

namespace
{
	class t_sequence_cache_data : public t_conversion_cache_data<t_actor_sequence_24, t_actor_sequence>
	{
	public:
		t_sequence_cache_data(std::string const& name, t_screen_point const& offset);

	private:
		virtual t_actor_sequence* do_read(std::streambuf& stream, t_progress_handler* handler);

		t_screen_point m_offset;
	}; // SIZE(t_sequence_cache_data, 0x50)

	VA(0x0041ea50, 0x9b)
	t_sequence_cache_data::t_sequence_cache_data(std::string const& name, t_screen_point const& offset)
		: t_conversion_cache_data<t_actor_sequence_24, t_actor_sequence>(name), m_offset(offset)
	{
	}

	VA(0x0041ebf0, 0x9c)
	t_actor_sequence* t_sequence_cache_data::do_read(std::streambuf& stream, t_progress_handler* handler)
	{
		t_actor_sequence*   result = 0;
		t_actor_sequence_24 sequence;

		if (::read(stream, sequence))
			result = new t_actor_sequence(sequence, m_offset);
		return result;
	}

	class t_sequence_cache : public t_conversion_cache<t_actor_sequence_24, t_actor_sequence>
	{
	public:
		t_sequence_cache(std::string const& name, t_screen_point const& offset);
	}; // SIZE(t_sequence_cache, 0xc)

	t_sequence_cache::t_sequence_cache(std::string const& name, t_screen_point const& offset)
		: t_conversion_cache<t_actor_sequence_24, t_actor_sequence>(new t_sequence_cache_data(name, offset))
	{
	}

	struct t_sequence_cache_key
	{
		t_sequence_cache_key(std::string const& new_name, t_screen_point const& new_offset)
			: name(new_name), offset(new_offset)
		{
		}

		std::string    name;
		t_screen_point offset;
	}; // SIZE(t_sequence_cache_key, 0x18)

	VA(0x0041ed00, 0x2d)
	int compare_sequence_cache_key(t_sequence_cache_key const& left, t_sequence_cache_key const& right)
	{
		int result = string_insensitive_compare(left.name, right.name);

		if (result != 0)
			return result;
		result = left.offset.x - right.offset.x;
		if (result != 0)
			return result;
		return left.offset.y - right.offset.y;
	}

	struct t_sequence_cache_key_less
	{
		bool operator()(t_sequence_cache_key const& left, t_sequence_cache_key const& right) const
		{
			return compare_sequence_cache_key(left, right) < 0;
		}
	};

	class t_scaled_sequence_cache_data : public t_conversion_cache_data<t_actor_sequence_24, t_actor_sequence>
	{
	public:
		t_scaled_sequence_cache_data(std::string const& name, t_screen_point const& offset, double scale);

	private:
		virtual t_actor_sequence* do_read(std::streambuf& stream, t_progress_handler* handler);

		t_screen_point m_offset;
		double         m_scale;
	}; // SIZE(t_scaled_sequence_cache_data, 0x58)

	VA(0x0041ed30, 0xa9)
	t_scaled_sequence_cache_data::t_scaled_sequence_cache_data(std::string const& name, t_screen_point const& offset,
	                                                           double scale)
		: t_conversion_cache_data<t_actor_sequence_24, t_actor_sequence>(name), m_offset(offset), m_scale(scale)
	{
	}

	VA(0x0041eee0, 0xb7)
	t_actor_sequence* t_scaled_sequence_cache_data::do_read(std::streambuf& stream, t_progress_handler* handler)
	{
		t_actor_sequence*   result = 0;
		t_actor_sequence_24 sequence;

		if (::read(stream, sequence))
			result = new t_actor_sequence(sequence, m_scale, m_offset);
		return result;
	}

	class t_scaled_sequence_cache : public t_conversion_cache<t_actor_sequence_24, t_actor_sequence>
	{
	public:
		t_scaled_sequence_cache(std::string const& name, t_screen_point const& offset, double scale);
	}; // SIZE(t_scaled_sequence_cache, 0xc)

	t_scaled_sequence_cache::t_scaled_sequence_cache(std::string const& name, t_screen_point const& offset, double scale)
		: t_conversion_cache<t_actor_sequence_24, t_actor_sequence>(new t_scaled_sequence_cache_data(name, offset, scale))
	{
	}

	struct t_scaled_sequence_cache_key : public t_sequence_cache_key
	{
		t_scaled_sequence_cache_key(std::string const& new_name, t_screen_point const& new_offset, double new_scale)
			: t_sequence_cache_key(new_name, new_offset), scale(new_scale)
		{
		}

		double scale;
	};

	struct t_scaled_sequence_cache_key_less
	{
		bool operator()(t_scaled_sequence_cache_key const& left, t_scaled_sequence_cache_key const& right) const
		{
			int result = compare_sequence_cache_key(left, right);

			return result < 0 || (result == 0 && left.scale < right.scale);
		}
	};

	// Evidence: the debug build has this class. It keeps the name of the pair in the map short
	// enough for the compiler.
	class t_scaled_sequence_cache_ptr : public t_shared_ptr<t_scaled_sequence_cache>
	{
	public:
		t_scaled_sequence_cache_ptr(t_scaled_sequence_cache* cache)
			: t_shared_ptr<t_scaled_sequence_cache>(cache)
		{
		}
	};

	typedef std::map<t_sequence_cache_key, t_shared_ptr<t_sequence_cache>, t_sequence_cache_key_less> t_sequence_cache_ptr_map;
	typedef std::map<t_scaled_sequence_cache_key, t_scaled_sequence_cache_ptr, t_scaled_sequence_cache_key_less>
	    t_scaled_sequence_cache_ptr_map;

	inline t_sequence_cache_ptr_map& get_sequence_cache_ptr_map()
	{
		static t_sequence_cache_ptr_map sequence_cache_ptr_map;

		return sequence_cache_ptr_map;
	}

	inline t_scaled_sequence_cache_ptr_map& get_scaled_sequence_cache_ptr_map()
	{
		static t_scaled_sequence_cache_ptr_map scaled_sequence_cache_ptr_map;

		return scaled_sequence_cache_ptr_map;
	}
}

namespace actor_sequence_cache_details
{
	VA(0x0041f200, 0x72)
	t_initializer::t_initializer()
	{
		get_sequence_cache_ptr_map();
		get_scaled_sequence_cache_ptr_map();
	}
}

VA(0x0041f280, 0x25d)
t_abstract_cache<t_actor_sequence>& get_actor_sequence_cache(std::string const& name, t_screen_point const& offset)
{
	t_sequence_cache_ptr_map&          cache_ptr_map = get_sequence_cache_ptr_map();
	t_sequence_cache_key               key(name, offset);
	t_sequence_cache_ptr_map::iterator position = cache_ptr_map.find(key);

	if (position == cache_ptr_map.end())
	{
		t_shared_ptr<t_sequence_cache> cache_ptr(new t_sequence_cache(name, offset));

		position = cache_ptr_map.insert(std::make_pair(key, cache_ptr)).first;
	}
	return *position->second;
}

VA(0x0041f620, 0x24a)
t_abstract_cache<t_actor_sequence>& get_scaled_actor_sequence_cache(std::string const& name, t_screen_point const& offset,
                                                                    double scale)
{
	t_scaled_sequence_cache_ptr_map&          cache_ptr_map = get_scaled_sequence_cache_ptr_map();
	t_scaled_sequence_cache_key               key(name, offset, scale);
	t_scaled_sequence_cache_ptr_map::iterator position = cache_ptr_map.find(key);

	if (position == cache_ptr_map.end())
	{
		t_scaled_sequence_cache_ptr cache_ptr(new t_scaled_sequence_cache(name, offset, scale));

		position = cache_ptr_map.insert(std::make_pair(key, cache_ptr)).first;
	}
	return *position->second;
}
