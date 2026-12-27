#include "precompiled.h"

#include "combat_castle.h"

#include "resource_traits.h"
#include "streambuf_operators.h"
#include "strip_resource_name.h"

char const t_resource_traits<t_combat_castle>::prefix[] = "castle";
char const t_resource_traits<t_combat_castle>::extension[] = "cst";

// Version 0 has the names of the files, type.name.extension, instead of those of the models.
bool t_combat_castle::read(std::streambuf& stream)
{
	i32 version = get<u8>(stream);

	if (version > 1)
		return false;

	m_items.clear();

	i32 count = get<u16>(stream);

	m_items.resize(count);

	for (i32 i = 0; i < count; i++)
	{
		t_combat_castle_item& item = m_items[i];

		read_string16(stream, item.model_name);
		if (version == 0)
			item.model_name = strip_type_and_extension(item.model_name);
		::read(stream, &item.position, sizeof(item.position));
	}
	return true;
}

// Never called.
bool t_combat_castle::write(std::streambuf& stream) const
{
	put<u8>(stream, 1);
	put<u16>(stream, m_items.size());

	for (i32 i = 0; i < m_items.size(); i++)
	{
		write_string16(stream, m_items[i].model_name);
		::write(stream, &m_items[i].position, sizeof(m_items[i].position));
	}
	return true;
}
