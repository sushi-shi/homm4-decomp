#include "precompiled.h"
#include "combat_actor_model_cache.h"

#include <map>

#include "battlefield_size.h"
#include "cache_base.h"
#include "combat_actor_model.h"
#include "enum_operators.h"
#include "hero_class_properties.h"
#include "owned_ptr.h"
#include "pointer_cache.h"
#include "string_insensitive_compare.h"

namespace
{
	class t_combat_actor_model_cache_data : public t_abstract_cache_data<t_combat_actor_model>, public t_cache_base
	{
	public:
		t_combat_actor_model_cache_data(std::string const& name, double scale);

		virtual int get_size();

	private:
		virtual void                  add_reference();
		virtual t_combat_actor_model* do_get(t_progress_handler* handler);
		virtual void                  release_memory();
		virtual void                  remove_reference();

		double                                           m_scale;
		t_pointer_cache<t_combat_actor_model_definition> m_definition;
		t_owned_ptr<t_combat_actor_model>                m_model;
	};
}

t_combat_actor_model_cache::t_combat_actor_model_cache()
	: t_abstract_cache<t_combat_actor_model>(NULL)
{
}

t_combat_actor_model_cache::t_combat_actor_model_cache(std::string const& name, double scale)
	: t_abstract_cache<t_combat_actor_model>(new t_combat_actor_model_cache_data(name, scale))
{
}

namespace
{
	t_combat_actor_model_cache_data::t_combat_actor_model_cache_data(std::string const& name, double scale)
		: m_scale(scale), m_definition(name), m_model(NULL)
	{
	}

	void t_combat_actor_model_cache_data::add_reference()
	{
		t_cache_base::add_reference();
	}

	t_combat_actor_model* t_combat_actor_model_cache_data::do_get(t_progress_handler* handler)
	{
		if (m_model.get() == NULL)
		{
			t_cached_ptr<t_combat_actor_model_definition> definition = m_definition.get();

			if (definition.get() == NULL)
				return NULL;
			m_model.reset(new t_combat_actor_model(definition, m_scale));
		}
		return m_model.get();
	}

	// The sequences of the model are in caches of their own.
	int t_combat_actor_model_cache_data::get_size()
	{
		return sizeof(t_combat_actor_model);
	}

	void t_combat_actor_model_cache_data::remove_reference()
	{
		t_cache_base::remove_reference();
	}

	void t_combat_actor_model_cache_data::release_memory()
	{
		m_model.reset();
	}

	class t_named_caches
	{
	public:
		t_named_caches(double scale);

		t_cached_ptr<t_combat_actor_model> get(std::string const& name);

	private:
		typedef std::map<std::string, t_combat_actor_model_cache, t_string_insensitive_less> t_cache_map;

		t_cache_map m_caches;
		double      m_scale;
	};

	class t_creature_caches
	{
	public:
		t_creature_caches(double scale);

		t_cached_ptr<t_combat_actor_model> get(t_creature_type type) const
		{
			return m_caches[type].get();
		}

	private:
		t_combat_actor_model_cache m_caches[k_creature_count];
	};

	t_creature_caches::t_creature_caches(double scale)
	{
		t_creature_type type;

		for (type = t_creature_type(0); type != k_creature_count; enum_incr(type))
			m_caches[type] = t_combat_actor_model_cache(get_keyword(type), scale);
	}
}

// A creature without a model looks like a mage.
t_cached_ptr<t_combat_actor_model> get_combat_actor_model(t_creature_type type, double scale)
{
	typedef std::map<double, t_creature_caches> t_cache_map;

	static t_cache_map caches;

	t_cache_map::iterator position;

	position = caches.find(scale);
	if (position == caches.end())
		position = caches.insert(t_cache_map::value_type(scale, t_creature_caches(scale))).first;

	t_cached_ptr<t_combat_actor_model> result;

	result = position->second.get(type);
	if (result.get() == NULL && type != k_creature_mage)
		result = get_combat_actor_model(k_creature_mage, scale);
	return result;
}

namespace
{
	class t_hero_caches
	{
	public:
		t_hero_caches(double scale);

		t_cached_ptr<t_combat_actor_model> get(t_town_type alignment, bool is_male, t_hero_combat_model_type type) const
		{
			return m_caches[alignment][is_male][type].get();
		}

	private:
		t_combat_actor_model_cache m_caches[k_town_type_count][2][k_hero_model_count];
	};

	t_hero_caches::t_hero_caches(double scale)
	{
		std::string name;

		for (t_town_type alignment = t_town_type(0); alignment < k_town_type_count; enum_incr(alignment))
		{
			for (int sex = 0; sex < 2; sex++)
			{
				for (t_hero_combat_model_type type = t_hero_combat_model_type(0); type < k_hero_model_count; enum_incr(type))
				{
					name = get_combat_type_keyword(alignment, type, sex == 1);
					m_caches[alignment][sex][type] = t_combat_actor_model_cache(name, scale);
				}
			}
		}
	}
}

// A hero without a model looks like a mage too.
t_cached_ptr<t_combat_actor_model> get_combat_actor_model(t_town_type alignment, bool is_male, bool is_ranged,
                                                          bool is_spellcaster, double scale)
{
	typedef std::map<double, t_hero_caches> t_cache_map;

	static t_cache_map caches;

	t_cache_map::iterator    position;
	t_hero_combat_model_type type;

	// The heroes of might have no mages.
	if (is_spellcaster && alignment != k_town_might)
		type = k_hero_model_mage;
	else if (is_ranged)
		type = k_hero_model_archer;
	else
		type = k_hero_model_fighter;
	position = caches.find(scale);
	if (position == caches.end())
		position = caches.insert(t_cache_map::value_type(scale, t_hero_caches(scale))).first;

	t_cached_ptr<t_combat_actor_model> result;

	result = position->second.get(alignment, is_male, type);
	if (result.get() == NULL)
		result = get_combat_actor_model(k_creature_mage, scale);
	return result;
}

namespace
{
	t_named_caches::t_named_caches(double scale)
		: m_scale(scale)
	{
	}

	t_cached_ptr<t_combat_actor_model> t_named_caches::get(std::string const& name)
	{
		t_cache_map::iterator position = m_caches.find(name);

		if (position == m_caches.end())
			position = m_caches.insert(t_cache_map::value_type(name, t_combat_actor_model_cache(name, m_scale))).first;
		return position->second.get();
	}
}

t_cached_ptr<t_combat_actor_model> get_combat_actor_model(std::string const& name, double scale)
{
	typedef std::map<double, t_named_caches> t_cache_map;

	static t_cache_map caches;

	t_cache_map::iterator position;

	position = caches.find(scale);
	if (position == caches.end())
		position = caches.insert(t_cache_map::value_type(scale, t_named_caches(scale))).first;
	return position->second.get(name);
}

namespace
{
	class t_missile_caches
	{
	public:
		t_missile_caches(double scale);

		t_cached_ptr<t_combat_actor_model> get(t_missile_type type) const
		{
			return m_caches[type].get();
		}
		double get_scale() const
		{
			return m_scale;
		}

	private:
		t_combat_actor_model_cache m_caches[k_missile_type_count];
		double                     m_scale;
	};

	t_missile_caches::t_missile_caches(double scale)
	{
		std::string name;

		m_scale = scale;
		for (t_missile_type type = t_missile_type(0); type < k_missile_type_count; enum_incr(type))
		{
			name = "missile.";
			name += get_keyword(type);
			m_caches[type] = t_combat_actor_model_cache(name, scale);
		}
	}
}

// A missile without a model looks like magic.
t_cached_ptr<t_combat_actor_model> get_combat_actor_model(t_missile_type type, double scale)
{
	static std::vector<t_missile_caches> caches;

	int i;

	for (i = 0; i < caches.size(); i++)
	{
		if (caches[i].get_scale() == scale)
			break;
	}
	if (i == caches.size())
		caches.push_back(t_missile_caches(scale));

	t_cached_ptr<t_combat_actor_model> result;

	result = caches[i].get(type);
	if (result == NULL && type != k_missile_magic)
		return get_combat_actor_model(k_missile_magic, scale);
	return result;
}

t_combat_actor_model_cache_set::t_combat_actor_model_cache_set(std::string const& name)
	: m_name(name)
{
}

t_cached_ptr<t_combat_actor_model> t_combat_actor_model_cache_set::get(double scale)
{
	int i;

	for (i = 0; i < m_scales.size(); i++)
	{
		if (m_scales[i] == scale)
			break;
	}
	if (i == m_scales.size())
	{
		m_caches.push_back(t_combat_actor_model_cache(m_name, scale));
		m_scales.push_back(scale);
	}
	return m_caches[i].get();
}

t_cached_ptr<t_combat_actor_model> get_adam_model(double scale)
{
	static t_combat_actor_model_cache_set cache("hero.tattooed_white_trash");

	return cache.get(scale);
}

t_cached_ptr<t_combat_actor_model> get_jack_model(double scale)
{
	static t_combat_actor_model_cache_set cache("hero.jack");

	return cache.get(scale);
}
