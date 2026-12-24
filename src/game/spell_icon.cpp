#include "precompiled.h"

#include "spell_icon.h"

#include "bitmap_group_cache.h"
#include "bitmap_pool.h"
#include "enum_operators.h"
#include "spell_properties.h"
#include "string_pair.h"
#include "va.h"

#include <vector>

// In the order of the towns.
DATA(0x00ac72b8)
static t_bitmap_group_cache const k_icons_52[] =
{
	t_bitmap_group_cache("icons.spells.life.52"),
	t_bitmap_group_cache("icons.spells.order.52"),
	t_bitmap_group_cache("icons.spells.death.52"),
	t_bitmap_group_cache("icons.spells.chaos.52"),
	t_bitmap_group_cache("icons.spells.nature.52"),
};

DATA(0x00ac7290)
static t_bitmap_group_cache const k_icons_180[] =
{
	t_bitmap_group_cache("icons.spells.life.180"),
	t_bitmap_group_cache("icons.spells.order.180"),
	t_bitmap_group_cache("icons.spells.death.180"),
	t_bitmap_group_cache("icons.spells.chaos.180"),
	t_bitmap_group_cache("icons.spells.nature.180"),
};

namespace
{
	// For each spell the group and the name of its icon.
	class t_spell_definitions
	{
	public:
		t_spell_definitions();

		std::vector<t_string_pair> m_definitions;
	};
}

VA(0x00862e90, 0x1a7)
t_spell_definitions::t_spell_definitions()
{
	t_string_pair definition;

	m_definitions.reserve(k_spell_count);
	for (t_spell spell = t_spell(0); spell < k_spell_effect_count; enum_incr(spell))
	{
		definition.name = get_spell_keyword(spell);
		definition.value = get_spell_alignment(spell);
		m_definitions.push_back(definition);
	}
}

static t_spell_definitions const& get_definitions()
{
	DATA(0x00ac7278)
	static t_spell_definitions const s_definitions;

	return s_definitions;
}

VA(0x00863040, 0x2ee)
t_cached_ptr<t_bitmap_layer> get_spell_icon(t_spell spell, int size)
{
	DATA(0x00ac7250)
	static t_bitmap_pool s_icons_52(k_icons_52, get_definitions().m_definitions.begin(),
	                                get_definitions().m_definitions.end());
	DATA(0x00ac7230)
	static t_bitmap_pool s_icons_180(k_icons_180, get_definitions().m_definitions.begin(),
	                                 get_definitions().m_definitions.end());

	if (size < 100)
		return s_icons_52.get(spell);
	return s_icons_180.get(spell);
}
