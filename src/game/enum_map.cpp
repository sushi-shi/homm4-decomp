#include "precompiled.h"

#include "enum_map.h"

#include <assert.h>

#include "va.h"

// Dead in retail (never called).
t_enum_map_base::t_enum_map_base(t_string_pair const* begin, t_string_pair const* end, int size)
{
	m_names.resize(size);
	while (begin != end)
	{
		assert(begin->value >= 0 && begin->value < size);

		std::string& name = m_names[begin->value] = begin->name;

		m_values[name] = begin->value;
		begin++;
	}
	for (int i = 0; i < size; i++)
		assert(!m_names[i].empty());
}

VA(0x00712220, 0x1df)
t_enum_map_base::t_enum_map_base(t_char_ptr_pair const* begin, t_char_ptr_pair const* end, int size)
{
	m_names.resize(size);
	while (begin != end)
	{
		assert(begin->value >= 0 && begin->value < size);

		std::string& name = m_names[begin->value] = begin->name;

		m_values[name] = begin->value;
		begin++;
	}
	for (int i = 0; i < size; i++)
		assert(!m_names[i].empty());
}

VA(0x00712400, 0x122)
t_enum_map_base::~t_enum_map_base()
{
}
