#include "precompiled.h"

#include "enum_map.h"

#include "va.h"

VA(0x00712220, 0x1df)
t_enum_map_base::t_enum_map_base(t_char_ptr_pair const* begin, t_char_ptr_pair const* end, int size)
{
	m_names.resize(size);
	while (begin != end)
	{
		std::string& name = m_names[begin->value];

		name = begin->name;
		m_values[name] = begin->value;
		begin++;
	}
}

VA(0x00712400, 0x122)
t_enum_map_base::~t_enum_map_base()
{
}
