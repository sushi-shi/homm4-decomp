#include "precompiled.h"

#include "spell_ai_importance_map.h"

#include "streambuf_operators.h"
#include "va.h"

DATA(0x009948d4)
static unsigned short const k_spell_map_version = 0;

VA(0x0085e790, 0x213)
bool t_spell_ai_importance_map::read(std::streambuf& stream)
{
	unsigned short version = get<unsigned short>(stream);

	if (version > k_spell_map_version)
		return false;

	unsigned short count = get<unsigned short>(stream);

	while (count != 0)
	{
		t_spell spell = t_spell(get<unsigned short>(stream));

		if (spell < 0 || spell >= k_spell_count)
			return false;

		t_ai_importance importance = t_ai_importance(get<unsigned char>(stream));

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

VA(0x0085e9b0, 0xfc)
bool t_spell_ai_importance_map::write(std::streambuf& stream) const
{
	put(stream, k_spell_map_version);
	put<unsigned short>(stream, size());

	const_iterator i;


	for (i = begin(); i != end(); ++i)
	{
		put<unsigned short>(stream, i->first);
		put<unsigned char>(stream, i->second);
	}
	return true;
}
