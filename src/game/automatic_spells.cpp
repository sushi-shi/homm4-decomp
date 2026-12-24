#include "precompiled.h"

#include "automatic_spells.h"

#include "spell_properties.h"

#include "va.h"

DATA(0x0097c9dc)
static t_spell const k_chaos_spells[] =
{
	k_spell_bloodlust, k_spell_burning_hands, k_spell_firebreathing, k_spell_haste, k_spell_magic_arrow
};
DATA(0x0097c9f0)
static t_spell const k_death_spells[] =
{
	k_spell_curse, k_spell_poison, k_spell_raise_skeletons, k_spell_ray_of_suffering
};
DATA(0x0097ca00)
static t_spell const k_life_spells[] =
{
	k_spell_bind_wound, k_spell_bless, k_spell_holy_armor
};
DATA(0x0097ca0c)
static t_spell const k_nature_spells[] =
{
	k_spell_nature_haste, k_spell_stoneskin, k_spell_summon_leprechaun, k_spell_summon_sprite, k_spell_summon_wolf
};
DATA(0x0097ca20)
static t_spell const k_order_spells[] =
{
	k_spell_blur, k_spell_precision, k_spell_magic_fist
};
DATA(0x0097ca2c)
static t_spell const k_demon_spells[] =
{
	k_spell_summon_imps, k_spell_summon_cerberus, k_spell_summon_ice_demon, k_spell_summon_venom_spawn, k_spell_summon_devils
};

// A hero who learns the first level of the school of magic gets one of the spells.
static void add_spells(std::vector<t_automatic_spell_set>& sets, t_skill_type type, t_spell const* spells, int count)
{
	t_automatic_spell_set set;
	t_skill               skill(type, k_mastery_basic);
	int                   i;

	set.skills.push_back(skill);
	for (i = 0; i < count; i++)
		set.spells.push_back(spells[i]);
	sets.push_back(set);
}

VA(0x00556d80, 0x3c3)
std::vector<t_automatic_spell_set> const& get_automatic_spells()
{
	DATA(0x00aa0c30)
	static std::vector<t_automatic_spell_set> sets;
	DATA(0x00aa0c41)
	static bool                               is_initialized = false;

	if (!is_initialized)
	{
		add_spells(sets, k_skill_chaos, k_chaos_spells, sizeof(k_chaos_spells) / sizeof(k_chaos_spells[0]));
		add_spells(sets, k_skill_death, k_death_spells, sizeof(k_death_spells) / sizeof(k_death_spells[0]));
		add_spells(sets, k_skill_life, k_life_spells, sizeof(k_life_spells) / sizeof(k_life_spells[0]));
		add_spells(sets, k_skill_nature, k_nature_spells, sizeof(k_nature_spells) / sizeof(k_nature_spells[0]));
		add_spells(sets, k_skill_order, k_order_spells, sizeof(k_order_spells) / sizeof(k_order_spells[0]));

		// The demons come with demonology, each as soon as the hero could learn it.
		for (int i = 0; i < sizeof(k_demon_spells) / sizeof(k_demon_spells[0]); i++)
		{
			t_spell               spell = k_demon_spells[i];
			int                   level = get_spell_level(spell);
			t_automatic_spell_set set;
			t_skill               skill;

			skill.type = k_skill_nature;
			skill.mastery = static_cast<t_skill_mastery>(level - 1);
			set.skills.push_back(skill);
			skill.type = k_skill_demonology;
			set.skills.push_back(skill);
			set.spells.push_back(spell);
			sets.push_back(set);
		}
		is_initialized = true;
	}
	return sets;
}
