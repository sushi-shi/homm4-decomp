#include "precompiled.h"
#include "combat_object_model_cache.h"

#include <map>
#include <string.h>

#include "combat_object_model.h"
#include "compound_object_model.h"
// FLAGGED FOR CLEANUP (accepted for 100%): nothing here needs this header. With it the type
// information calls t_abstract_resource_cache_data<t_compound_object_model> ambiguous, as the
// original does.
#include "copy_on_write_ptr.h"
#include "resource_traits.h"

namespace
{
	class t_combat_object_model_cache_data : public t_abstract_resource_cache_data<t_compound_object_model>
	{
	public:
		t_combat_object_model_cache_data(std::string const& name, double scale);

	private:
		virtual char const*              get_prefix() const;
		virtual t_compound_object_model* do_read(std::streambuf& stream, t_progress_handler* handler);

		double m_scale;
	}; // SIZE(t_combat_object_model_cache_data, 0x50)
}

t_combat_object_model_cache::t_combat_object_model_cache(std::string const& name, double scale)
{
	set(new t_combat_object_model_cache_data(name, scale));
}

VA(0x00606f00, 0x8e)
t_combat_object_model_cache_data::t_combat_object_model_cache_data(std::string const& name, double scale)
	: t_abstract_resource_cache_data<t_compound_object_model>(name), m_scale(scale)
{
}

VA(0x006070a0, 0x6)
char const* t_combat_object_model_cache_data::get_prefix() const
{
	return t_resource_traits<t_combat_object_model_24>::prefix;
}

VA(0x006070b0, 0x1e9)
t_compound_object_model* t_combat_object_model_cache_data::do_read(std::streambuf& stream, t_progress_handler* handler)
{
	t_combat_object_model_24 model;

	if (!model.read(stream))
		return 0;
	return new t_compound_object_model(model, m_scale);
}

namespace
{
	struct t_key
	{
		VA(0x00607a40, 0x5c)
		bool operator<(t_key const& other) const
		{
			int result = stricmp(name.c_str(), other.name.c_str());

			if (result < 0)
				return true;
			if (result > 0)
				return false;
			return scale < other.scale;
		}

		std::string name;
		double      scale;
	};

	typedef std::map<t_key, t_combat_object_model_cache> t_cache_map;
}

VA(0x00607360, 0x213)
t_combat_object_model_cache get_combat_object_model_cache(std::string const& name, double scale)
{
	static t_cache_map caches;

	t_cache_map::iterator position;
	t_key                 key;

	key.name = name;
	key.scale = scale;
	position = caches.find(key);
	if (position != caches.end())
		return position->second;

	t_combat_object_model_cache cache(name, scale);

	caches.insert(t_cache_map::value_type(key, cache));
	return cache;
}
