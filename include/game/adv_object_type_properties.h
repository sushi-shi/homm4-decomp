// The keywords of the objects on the adventure map: a type has major subtypes, and those have minor
// ones. Files name an object by all three, and the editor lists them.
//
// Evidence: the debug map has the names of the classes and functions.
#ifndef ADV_OBJECT_TYPE_PROPERTIES_H
#define ADV_OBJECT_TYPE_PROPERTIES_H

#include "adv_object_type.h"
#include "string_insensitive_compare.h"

#include <assert.h>
#include <map>
#include <string>

typedef std::map<std::string, int, t_string_insensitive_less> t_adv_object_subtype_map;

int const k_no_subtype = -1; // the type has none of that keyword; the name is ours

class t_adv_object_minor_subtype_properties
{
public:
	t_adv_object_minor_subtype_properties(std::string const& keyword)
		: m_keyword(keyword)
	{
	}

	std::string const& get_keyword() const
	{
		return m_keyword;
	}

private:
	std::string m_keyword;
};

class t_adv_object_major_subtype_properties
{
public:
	t_adv_object_major_subtype_properties()
	{
	}
	t_adv_object_major_subtype_properties(std::string const& keyword)
		: m_keyword(keyword), m_subtype_count(0), m_subtypes(NULL)
	{
	}
	t_adv_object_major_subtype_properties(std::string const& keyword, int subtype_count,
	                                      t_adv_object_minor_subtype_properties const* subtypes);

	std::string const& get_keyword() const
	{
		return m_keyword;
	}
	bool has_subtypes() const
	{
		return m_subtype_count > 0;
	}
	t_adv_object_minor_subtype_properties const& get_subtype_properties(int subtype) const
	{
		assert(subtype >= 0 && subtype < m_subtype_count);
		return m_subtypes[subtype];
	}
	int get_subtype_value(std::string const& keyword) const; // or k_no_subtype
	int get_subtype_count() const
	{
		return m_subtype_count;
	}

private:
	std::string                                  m_keyword;
	int                                          m_subtype_count;
	t_adv_object_subtype_map                     m_subtype_map;
	t_adv_object_minor_subtype_properties const* m_subtypes; // a static array of adv_object_type.cpp
}; // SIZE(t_adv_object_major_subtype_properties, 0x28)

class t_adv_object_type_properties
{
public:
	t_adv_object_type_properties(); // k_adv_object_nothing
	t_adv_object_type_properties(t_adv_object_type type, std::string const& keyword)
		: m_keyword(keyword), m_subtype_count(0), m_subtypes(NULL), m_type(type)
	{
	}
	t_adv_object_type_properties(t_adv_object_type type, std::string const& keyword, int subtype_count,
	                             t_adv_object_major_subtype_properties const* subtypes);

	std::string const& get_keyword() const
	{
		return m_keyword;
	}
	bool has_subtypes() const
	{
		return m_subtype_count > 0;
	}
	t_adv_object_major_subtype_properties const& get_subtype_properties(int subtype) const
	{
		assert(subtype >= 0 && subtype < m_subtype_count);
		return m_subtypes[subtype];
	}
	int               get_subtype_value(std::string const& keyword) const; // or k_no_subtype
	t_adv_object_type get_type() const
	{
		return m_type;
	}
	int get_subtype_count() const
	{
		return m_subtype_count;
	}

private:
	std::string                                  m_keyword;
	int                                          m_subtype_count;
	t_adv_object_subtype_map                     m_subtype_map; // the numbers of the subtypes by their keywords
	t_adv_object_major_subtype_properties const* m_subtypes; // a static array of adv_object_type.cpp
	t_adv_object_type                            m_type;
}; // SIZE(t_adv_object_type_properties, 0x2c)

t_adv_object_type_properties const& get_adv_object_type_properties(t_adv_object_type type);
t_adv_object_type                   get_adv_object_type(std::string const& keyword); // k_adv_object_nothing without one

#endif
