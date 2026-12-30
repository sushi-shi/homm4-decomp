// Which class of the editor stands for a type of the map: the table that the factories of the
// classes enter themselves into, and the look into it.
//
// A type has a factory, and below it one for each major subtype that has a class of its own, and
// below that one for each minor subtype. The most exact one that is there makes the object.
//
// Evidence: the functions of the table and the shapes of its maps. All names are ours.
#include "stdafx.h"

#include "editor_adv_object_type_factory.h"

#include <map>
#include <utility>

#include "adv_object_model.h"
#include "editor_stationary_adv_object.h"

typedef t_abstract_editor_adv_object_type_factory const* t_factory_ptr;

// The entry of a minor subtype, and the first part of the other two.
struct t_factory_entry
{
	t_factory_entry(t_abstract_editor_adv_object_type_factory const& factory)
		: m_factory(&factory)
	{
	}

	void set(t_abstract_editor_adv_object_type_factory const& factory)
	{
		m_factory = &factory;
	}

	t_factory_ptr m_factory;
};

struct t_major_subtype_entry : public t_factory_entry
{
	t_major_subtype_entry(t_abstract_editor_adv_object_type_factory const& factory)
		: t_factory_entry(factory)
	{
	}

	t_factory_entry const* find(int minor_subtype) const
	{
		std::map<int, t_factory_entry>::const_iterator entry = m_minor_subtypes.find(minor_subtype);

		if (entry == m_minor_subtypes.end())
			return NULL;
		return &entry->second;
	}

	t_factory_entry const* get_entry(int minor_subtype) const
	{
		t_factory_entry const* entry = find(minor_subtype);

		if (entry == NULL)
			return this;
		return entry;
	}

	std::map<int, t_factory_entry> m_minor_subtypes;
};

struct t_type_entry : public t_factory_entry
{
	t_type_entry(t_abstract_editor_adv_object_type_factory const& factory)
		: t_factory_entry(factory)
	{
	}

	t_major_subtype_entry& add(int major_subtype, t_abstract_editor_adv_object_type_factory const& factory);

	t_major_subtype_entry const* find(int major_subtype) const
	{
		std::map<int, t_major_subtype_entry>::const_iterator entry = m_major_subtypes.find(major_subtype);

		if (entry == m_major_subtypes.end())
			return NULL;
		return &entry->second;
	}

	std::map<int, t_major_subtype_entry> m_major_subtypes;
};

// Evidence: with a typedef add_type costs so little that the first constructor of the entry gets a
// copy of it, and the program calls it.
class t_type_table : public std::map<t_adv_object_type, t_type_entry>
{
};

// How many entries there are, and the table that they share.
//
// Evidence: the two stand first in the unit's .bss at a place that is no multiple of 8. A struct of
// both would have one that is, and without the zeros they would stand behind the maps' nodes. The
// destructor reads the pointer as VC6 does it for a variable with a public name.
namespace
{
	DATA_AT(0x0083a224)
	int           g_entry_count = 0;
	DATA_AT(0x0083a228)
	t_type_table* g_type_table = NULL;

	// The factory of all types that have no class of their own.
	//
	// Evidence: its variables stand behind those of all units (0x85aa30), so it is inline.
	inline t_abstract_editor_adv_object_type_factory const& get_default_factory()
	{
		static t_editor_adv_object_type_factory<t_editor_stationary_adv_object> factory;

		return factory;
	}
}

VA(0x005406c0, 0x108)
t_major_subtype_entry& t_type_entry::add(int major_subtype, t_abstract_editor_adv_object_type_factory const& factory)
{
	std::map<int, t_major_subtype_entry>::iterator entry = m_major_subtypes.find(major_subtype);

	if (entry == m_major_subtypes.end())
		entry = m_major_subtypes.insert(std::make_pair(major_subtype, t_major_subtype_entry(factory))).first;
	else
		entry->second.set(factory);
	return entry->second;
}

VA(0x005409d0, 0x120)
t_type_entry& add_type(t_adv_object_type type, t_abstract_editor_adv_object_type_factory const& factory)
{
	t_type_table::iterator entry = g_type_table->find(type);

	if (entry == g_type_table->end())
		entry = g_type_table->insert(std::make_pair(type, t_type_entry(factory))).first;
	else
		entry->second.set(factory);
	return entry->second;
}

namespace
{
	// The entry of a type that has classes for its major subtypes.
	t_type_entry& get_type_entry(t_adv_object_type type)
	{
		t_type_table::iterator entry = g_type_table->find(type);

		if (entry == g_type_table->end())
			entry = g_type_table->insert(std::make_pair(type, t_type_entry(get_default_factory()))).first;
		return entry->second;
	}
}

VA(0x00540b00, 0x11e)
t_editor_adv_object_type_entry::t_editor_adv_object_type_entry(t_abstract_editor_adv_object_type_factory const& factory,
                                                               t_adv_object_type type)
{
	if (g_entry_count++ == 0)
		g_type_table = new t_type_table;
	add_type(type, factory);
}

VA(0x00540c20, 0x241)
t_editor_adv_object_type_entry::t_editor_adv_object_type_entry(t_abstract_editor_adv_object_type_factory const& factory,
                                                               t_adv_object_type type, int major_subtype)
{
	if (g_entry_count++ == 0)
		g_type_table = new t_type_table;
	get_type_entry(type).add(major_subtype, factory);
}

VA(0x00540e70, 0x34)
t_editor_adv_object_type_entry::~t_editor_adv_object_type_entry()
{
	if (--g_entry_count == 0)
	{
		delete g_type_table;
		g_type_table = NULL;
	}
}

// The table is not there before the first class has entered itself.
static t_type_entry const* find_type_entry(t_qualified_adv_object_type const& type)
{
	if (g_type_table == NULL)
		return NULL;

	t_type_table::const_iterator entry = g_type_table->find(type.get());

	if (entry == g_type_table->end())
		return NULL;
	return &entry->second;
}

static t_abstract_editor_adv_object_type_factory const& find_factory(t_qualified_adv_object_type const& type)
{
	t_type_entry const* type_entry = find_type_entry(type);

	if (type_entry == NULL)
		return get_default_factory();

	t_factory_entry const*       entry;
	t_major_subtype_entry const* major_entry = type_entry->find(type.major_subtype());

	if (major_entry != NULL)
		entry = major_entry->get_entry(type.minor_subtype());
	else
		entry = type_entry;
	return *entry->m_factory;
}

VA(0x00540fb0, 0xf0)
std::auto_ptr<t_editor_stationary_adv_object> create_editor_adv_object(t_qualified_adv_object_type const& type,
                                                                       t_resource_cache<t_adv_object_model> const& model)
{
	return find_factory(type).create(model);
}
