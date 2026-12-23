#include "precompiled.h"

#include "abstract_grail_data_source.h"
#include "va.h"

// In percent. Might has no spells, and no entry.
DATA(0x009708ec)
static int const k_grail_spell_bonus[] = { 50, 50, 50, 50, 25 };

VA(0x00410040, 0x20)
int t_abstract_grail_data_source::get_grail_spell_bonus(t_town_type town_type) const
{
	if (gets_global_grail_effects(town_type))
		return k_grail_spell_bonus[town_type];
	return 0;
}
