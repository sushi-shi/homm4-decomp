#include "precompiled.h"

#include "abstract_grail_data_source.h"

#include <assert.h>

// In percent. Might has no spells, and no entry.
static int const k_grail_spell_bonus[] = { 50, 50, 50, 50, 25 };

int t_abstract_grail_data_source::get_grail_spell_bonus(t_town_type town_type) const
{
	assert(town_type >= 0 && town_type < k_town_type_count);
	if (gets_global_grail_effects(town_type))
		return k_grail_spell_bonus[town_type];
	return 0;
}
