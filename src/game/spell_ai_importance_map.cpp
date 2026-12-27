#include "precompiled.h"

#include "spell_ai_importance_map.h"

#include "streambuf_operators.h"

static u16 const k_spell_map_version = 0;

bool t_spell_ai_importance_map::read(std::streambuf& stream)
{
	u16 version = get<u16>(stream);

	if (version > k_spell_map_version)
		return false;

	u16 count = get<u16>(stream);

	while (count != 0)
	{
		t_spell spell = t_spell(get<u16>(stream));

		if (spell < 0 || spell >= k_spell_count)
			return false;

		t_ai_importance importance = t_ai_importance(get<u8>(stream));

		if (importance < 0 || importance >= k_ai_importance_count)
			return false;
		if (importance == k_ai_importance_normal)
			return false;

		std::pair<iterator, bool> result = insert(value_type(spell, importance));

		if (!result.second)
			return false;
		count--;
	}
	return true;
}

bool t_spell_ai_importance_map::write(std::streambuf& stream) const
{
	put(stream, k_spell_map_version);
	put<u16>(stream, size());

	const_iterator i;

	for (i = begin(); i != end(); i++)
	{
		put<u16>(stream, i->first);
		put<u8>(stream, i->second);
	}
	return true;
}
