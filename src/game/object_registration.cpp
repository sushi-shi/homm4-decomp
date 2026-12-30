#include "precompiled.h"

#include "object_registration.h"

#include <vector>

#include "adv_object_model.h"
#include "owned_adv_object.h"

namespace
{
	// What makes the objects of one major subtype.
	class t_subtype_table
	{
	public:
		t_subtype_table()
		{
			m_default = NULL;
		}

		void add(t_object_factory_base const* factory)
		{
			m_default = factory;
		}
		void                         add(int minor_subtype, t_object_factory_base const* factory);
		t_object_factory_base const* get(t_qualified_adv_object_type const& type) const;

	private:
		t_object_factory_base const*              m_default; // for the subtypes that have none of their own
		std::vector<t_object_factory_base const*> m_factories;
	};

	// What makes the objects of one type.
	class t_function_entry
	{
	public:
		t_function_entry();

		void                         add(t_object_factory_base const* factory);
		void                         add(int major_subtype, t_object_factory_base const* factory);
		void                         add(int major_subtype, int minor_subtype, t_object_factory_base const* factory);
		t_object_factory_base const* get(t_qualified_adv_object_type const& type) const;

	private:
		t_object_factory_base const* m_default;
		std::vector<t_subtype_table> m_subtypes;
	};

	class t_object_creator
	{
	public:
		t_stationary_adventure_object* create(std::string const&                 model_name,
		                                      t_qualified_adv_object_type const& type) const;
		void                           add(t_adv_object_type type, t_object_factory_base const* factory);
		void                           add(t_adv_object_type type, int major_subtype, t_object_factory_base const* factory);
		void add(t_adv_object_type type, int major_subtype, int minor_subtype, t_object_factory_base const* factory);

	private:
		t_function_entry m_entries[k_adv_object_type_count];
	};

	t_object_factory<t_stationary_adventure_object> const k_default_factory;

	// Never called: no class registers itself for a minor subtype. Retail bug: the operands of the
	// difference stand the wrong way round. That is right for the next free minor subtype alone;
	// for a later one the count is zero or less.
	void t_subtype_table::add(int minor_subtype, t_object_factory_base const* factory)
	{
		if (minor_subtype >= m_factories.size())
			m_factories.insert(m_factories.end(), m_factories.size() - minor_subtype + 1, NULL);
		m_factories[minor_subtype] = factory;
	}

	t_object_factory_base const* t_subtype_table::get(t_qualified_adv_object_type const& type) const
	{
		int minor_subtype = type.minor_subtype();

		if (minor_subtype >= m_factories.size())
			return m_default;
		if (m_factories[minor_subtype] == NULL)
			return m_default;
		return m_factories[minor_subtype];
	}

	t_function_entry::t_function_entry()
	{
		m_default = &k_default_factory;
	}

	void t_function_entry::add(t_object_factory_base const* factory)
	{
		m_default = factory;
	}

	void t_function_entry::add(int major_subtype, t_object_factory_base const* factory)
	{
		if (major_subtype >= m_subtypes.size())
			m_subtypes.insert(m_subtypes.end(), major_subtype - m_subtypes.size() + 1, t_subtype_table());
		m_subtypes[major_subtype].add(factory);
	}

	void t_function_entry::add(int major_subtype, int minor_subtype, t_object_factory_base const* factory)
	{
		if (major_subtype >= m_subtypes.size())
			m_subtypes.insert(m_subtypes.end(), major_subtype - m_subtypes.size() + 1, t_subtype_table());
		m_subtypes[major_subtype].add(minor_subtype, factory);
	}

	t_object_factory_base const* t_function_entry::get(t_qualified_adv_object_type const& type) const
	{
		int                          major_subtype = type.major_subtype();
		t_object_factory_base const* result;

		if (major_subtype >= m_subtypes.size())
			return m_default;
		result = m_subtypes[major_subtype].get(type);
		if (result == NULL)
			return m_default;
		return result;
	}

	t_stationary_adventure_object* t_object_creator::create(std::string const&                 model_name,
	                                                        t_qualified_adv_object_type const& type) const
	{
		return m_entries[type.get()].get(type)->create(model_name, type);
	}

	void t_object_creator::add(t_adv_object_type type, t_object_factory_base const* factory)
	{
		m_entries[type].add(factory);
	}

	void t_object_creator::add(t_adv_object_type type, int major_subtype, t_object_factory_base const* factory)
	{
		m_entries[type].add(major_subtype, factory);
	}

	void t_object_creator::add(t_adv_object_type type, int major_subtype, int minor_subtype,
	                           t_object_factory_base const* factory)
	{
		m_entries[type].add(major_subtype, minor_subtype, factory);
	}
}

// The classes register themselves before main, in any order, so the table is
// made for the first of them.
static t_object_creator& get_object_creator()
{
	static t_object_creator s_creator;

	return s_creator;
}

t_object_registration_base::t_object_registration_base(t_adv_object_type type, t_object_factory_base const* factory)
{
	t_object_creator& creator = get_object_creator();

	creator.add(type, factory);
}

t_object_registration_base::t_object_registration_base(t_adv_object_type type, int major_subtype,
                                                       t_object_factory_base const* factory)
{
	t_object_creator& creator = get_object_creator();

	creator.add(type, major_subtype, factory);
}

t_object_registration_base::t_object_registration_base(t_adv_object_type type, int major_subtype, int minor_subtype,
                                                       t_object_factory_base const* factory)
{
	t_object_creator& creator = get_object_creator();

	creator.add(type, major_subtype, minor_subtype, factory);
}

t_stationary_adventure_object* create_adv_object(std::string const& model_name)
{
	t_stationary_adventure_object      object(model_name);
	t_adv_object_model const&          model = object.get_model();
	t_qualified_adv_object_type const& type = model.get_qualified_type();

	return get_object_creator().create(model_name, type);
}

t_stationary_adventure_object* create_adv_object(std::string const& model_name, t_qualified_adv_object_type const& type)
{
	return get_object_creator().create(model_name, type);
}
