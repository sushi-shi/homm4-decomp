// The names of the values of an enumeration, for files that hold the names.
#ifndef ENUM_MAP_H
#define ENUM_MAP_H

#include <map>
#include <string>
#include <vector>

#include "fixed_ints.h"
#include "string_insensitive_compare.h"
#include "string_pair.h"

class t_enum_map_base
{
public:
	t_enum_map_base(t_char_ptr_pair const* begin, t_char_ptr_pair const* end, i32 size);
	t_enum_map_base(t_string_pair const* begin, t_string_pair const* end, i32 size);
	~t_enum_map_base();

protected:
	typedef std::map<std::string, i32, t_string_insensitive_less> t_value_map;

	t_value_map              m_values;
	std::vector<std::string> m_names;
};

template <class t_enum>
class t_enum_map : public t_enum_map_base
{
public:
	t_enum_map(t_char_ptr_pair const* begin, t_char_ptr_pair const* end, t_enum size, t_enum default_value);

	// The name itself, not a copy: get_keyword() gives out a pointer to its letters.
	std::string const& operator[](t_enum value) const;
	// The default if no value has that name. Case does not matter.
	t_enum operator[](std::string name) const;
	bool   find(std::string name, t_enum& value) const;

private:
	t_enum m_default;
};

template <class t_enum>
t_enum_map<t_enum>::t_enum_map(t_char_ptr_pair const* begin, t_char_ptr_pair const* end, t_enum size, t_enum default_value)
	: t_enum_map_base(begin, end, size)
{
	m_default = default_value;
}

template <class t_enum>
t_enum t_enum_map<t_enum>::operator[](std::string name) const
{
	t_enum value;

	if (!find(name, value))
		return m_default;
	return value;
}

template <class t_enum>
std::string const& t_enum_map<t_enum>::operator[](t_enum value) const
{
	return m_names[value];
}

template <class t_enum>
bool t_enum_map<t_enum>::find(std::string name, t_enum& value) const
{
	t_value_map::const_iterator place = m_values.find(name);

	if (place == m_values.end())
		return false;
	value = t_enum(place->second);
	return true;
}

#endif
