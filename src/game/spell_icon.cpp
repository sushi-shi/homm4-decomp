#include "precompiled.h"

#include "spell_icon.h"

#include <string>
#include <vector>

#include "bitmap_group_cache.h"
#include "bitmap_pool.h"
#include "enum_operators.h"
#include "spell_properties.h"
#include "string_pair.h"
#include "town_type.h"
#include "va.h"

namespace
{
	// The keywords of the spells are the names of their images. The images of each alignment have a group of their own.
	class t_spell_definitions : public std::vector<t_string_pair>
	{
	public:
		t_spell_definitions();
	};
}

DATA(0x00ac72b8)
static t_bitmap_group_cache k_spell_icons_52[k_town_type_count - 1] = {
	t_bitmap_group_cache("icons.spells.life.52"),
	t_bitmap_group_cache("icons.spells.order.52"),
	t_bitmap_group_cache("icons.spells.death.52"),
	t_bitmap_group_cache("icons.spells.chaos.52"),
	t_bitmap_group_cache("icons.spells.nature.52"),
};

DATA(0x00ac7290)
static t_bitmap_group_cache k_spell_icons_180[k_town_type_count - 1] = {
	t_bitmap_group_cache("icons.spells.life.180"),
	t_bitmap_group_cache("icons.spells.order.180"),
	t_bitmap_group_cache("icons.spells.death.180"),
	t_bitmap_group_cache("icons.spells.chaos.180"),
	t_bitmap_group_cache("icons.spells.nature.180"),
};

VA(0x00862e90, 0x1a7)
t_spell_definitions::t_spell_definitions()
{
	t_spell       spell;
	t_string_pair pair;

	reserve(k_spell_count);
	for (spell = k_spell_acid; spell < k_spell_effect_count; enum_incr(spell))
	{
		pair.name = get_spell_keyword(spell);
		pair.value = get_spell_alignment(spell);
		push_back(pair);
	}
}

static t_spell_definitions const& get_definitions()
{
	DATA(0x00ac7278)
	static t_spell_definitions s_definitions;

	return s_definitions;
}

VA(0x00863040, 0x2ee)
t_cached_ptr<t_bitmap_layer> get_spell_icon(t_spell spell, int size)
{
	DATA(0x00ac7250)
	static t_bitmap_pool s_icons_52(k_spell_icons_52, get_definitions().begin(), get_definitions().end());
	DATA(0x00ac7230)
	static t_bitmap_pool s_icons_180(k_spell_icons_180, get_definitions().begin(), get_definitions().end());

	if (size < 100)
		return s_icons_52.get(spell);
	return s_icons_180.get(spell);
}
