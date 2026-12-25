#include "precompiled.h"

#include "adv_actor_model_cache.h"

#include <map>

#include "adv_actor_model.h"
#include "cache_base.h"
#include "enum_operators.h"
#include "hero_class_properties.h"
#include "owned_ptr.h"
#include "pointer_cache.h"
#include "resource_directory.h"
#include "shared_ptr.h"
#include "string_insensitive_compare.h"
#include "va.h"

// Evidence: the places of the asserts and the lengths of their conditions are those of the debug
// build, the words are ours.

namespace
{
	class t_cache_data : public t_abstract_cache_data<t_adv_actor_model>, public t_cache_base
	{
	public:
		t_cache_data(std::string const& name);

		virtual int get_size();

	private:
		virtual void               add_reference();
		virtual t_adv_actor_model* do_get(t_progress_handler* handler);
		virtual void               release_memory();
		virtual void               remove_reference();

		t_pointer_cache<t_adv_actor_model_definition> m_definition;
		t_owned_ptr<t_adv_actor_model>                m_model;
	}; // SIZE(t_cache_data, 0x30)

	VA(0x0042a870, 0xd9)
	t_cache_data::t_cache_data(std::string const& name)
		: m_definition(name), m_model(0)
	{
	}

	void t_cache_data::add_reference()
	{
		t_cache_base::add_reference();
	}

	VA(0x0042aaf0, 0x193)
	t_adv_actor_model* t_cache_data::do_get(t_progress_handler* handler)
	{
		if (m_model.get() == 0)
		{
			t_cached_ptr<t_adv_actor_model_definition> definition = m_definition.get();

			if (definition.get() == 0)
				return 0;
			m_model.reset(new t_adv_actor_model(definition));
		}
		return m_model.get();
	}

	// The sequences of the model are in caches of their own.
	VA(0x0042ac90, 0x6)
	int t_cache_data::get_size()
	{
		return sizeof(t_adv_actor_model);
	}

	VA(0x0042aca0, 0x19)
	void t_cache_data::remove_reference()
	{
		t_cache_base::remove_reference();
	}

	VA(0x0042acc0, 0x17)
	void t_cache_data::release_memory()
	{
		m_model.reset();
	}

	class t_cache : public t_abstract_cache<t_adv_actor_model>
	{
	public:
		t_cache(std::string const& name)
			: t_abstract_cache<t_adv_actor_model>(new t_cache_data(name))
		{
		}
	}; // SIZE(t_cache, 0x8)

	typedef std::map<std::string, t_shared_ptr<t_cache>, t_string_insensitive_less> t_cache_ptr_map;

	inline t_cache_ptr_map& get_cache_ptr_map()
	{
		static t_cache_ptr_map cache_ptr_map;

		return cache_ptr_map;
	}
}

namespace adv_actor_model_cache_details
{
	VA(0x0042adf0, 0x40)
	t_initializer::t_initializer()
	{
		get_cache_ptr_map();
	}
}

VA(0x0042ae30, 0x21b)
t_abstract_cache<t_adv_actor_model>& get_adv_actor_model_cache(std::string const& name)
{
	t_cache_ptr_map&          cache_ptr_map = get_cache_ptr_map();
	t_cache_ptr_map::iterator position = cache_ptr_map.find(name);

	if (position == cache_ptr_map.end())
	{
		t_shared_ptr<t_cache> cache_ptr(new t_cache(name));

		position = cache_ptr_map.insert(std::make_pair(name, cache_ptr)).first;
	}
	return *position->second;
}

// The name behind an alias of the model file, or the name itself.
//
// Dead in retail (never called).
std::string map_adv_actor_model_name(std::string const& name)
{
	static std::string const k_prefix = "adv_actor";
	static std::string const k_extension = ".h4d";
	static int const         k_prefix_size = k_prefix.size();
	static int const         k_extension_size = k_extension.size();

	std::string file_name(k_prefix);

	file_name += '.';
	file_name += name;
	file_name += k_extension;

	t_resource_entry const* resource = find_resource(file_name);

	if (resource == 0 || string_insensitive_compare(file_name, resource->m_name) == 0)
		return name;
	file_name = resource->m_name;

	int size = file_name.size();

	if (file_name.size() <= k_prefix_size + k_extension_size + 1 || file_name.c_str()[k_prefix_size] != '.'
	    || string_insensitive_compare(k_prefix, std::string(file_name, 0, k_prefix_size)) != 0
	    || string_insensitive_compare(k_extension, std::string(file_name, size - k_extension_size, k_extension_size)) != 0)
		return name;
	file_name.erase(size - k_extension_size, k_extension_size);
	file_name.erase(0, k_prefix_size + 1);
	return file_name;
}

VA(0x0042b1b0, 0x21)
std::string get_adv_model_name(t_creature_type type)
{
	assert(type >= 0 && type < k_creature_count);
	return get_keyword(type);
}

// Evidence: 48 bytes of .bss at 0x00a8dea8, between k_tile_size of the header and the variables of
// the next function, belong to a variable, or to several, that stood above this place and that
// nothing left in the game uses.
VA(0x0042b1e0, 0x11e)
t_cached_ptr<t_adv_actor_model> get_adv_model(t_creature_type type)
{
	assert(type >= 0 && type < k_creature_count);

	static t_abstract_cache<t_adv_actor_model> caches[k_creature_count];
	static bool                                is_initialized = false;

	if (!is_initialized)
	{
		for (t_creature_type i = t_creature_type(0); i != k_creature_count; enum_incr(i))
			caches[i] = get_adv_actor_model_cache(get_adv_model_name(i));
		is_initialized = true;
	}
	return caches[type].get();
}

VA(0x0042b320, 0x9c)
std::string get_adv_model_name(t_town_type alignment, bool is_male, bool is_spellcaster)
{
	return "hero." + get_type_keyword(alignment, is_male, is_spellcaster);
}

VA(0x0042b3c0, 0x1fc)
t_cached_ptr<t_adv_actor_model> get_adv_model(t_town_type alignment, bool is_male, bool is_spellcaster)
{
	static t_abstract_cache<t_adv_actor_model> caches[k_town_type_count][2][2];
	static bool                                is_initialized = false;

	if (!is_initialized)
	{
		std::string name;

		for (t_town_type town_type = t_town_type(0); town_type < k_town_type_count; enum_incr(town_type))
		{
			for (int i = 0; i < 2; i++)
			{
				for (int j = 0; j < 2; j++)
				{
					get_adv_model_name(town_type, i != 0, j != 0).swap(name);
					caches[town_type][i][j] = get_adv_actor_model_cache(name);
				}
			}
		}
		is_initialized = true;
	}
	return caches[alignment][is_male][is_spellcaster].get();
}
