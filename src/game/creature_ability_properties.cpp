#include "precompiled.h"

#include "creature_ability_properties.h"

#include "bitmap_group_cache.h"
#include "elements_of.h"
#include "enum_map.h"
#include "pointer_cache.h"
#include "table.h"

namespace
{
	// The columns of the table of the abilities.
	enum t_ability_column
	{
		k_column_keyword,
		k_column_name,
		k_column_help_text
	};

	DATA_AT(0x00a63c80)
	t_char_ptr_pair k_ability_keywords[] = {
		{ k_ability_3_headed_attack, "3_headed_attack" },
		{ k_ability_aging, "aging" },
		{ k_ability_area_effect, "area_effect" },
		{ k_ability_berserk, "berserk" },
		{ k_ability_binding, "binding" },
		{ k_ability_blind, "blind" },
		{ k_ability_blinding, "blinding" },
		{ k_ability_block, "block" },
		{ k_ability_bloodlust, "bloodlust" },
		{ k_ability_breath_attack, "breath_attack" },
		{ k_ability_chaos_protection, "chaos_protection" },
		{ k_ability_charging, "charging" },
		{ k_ability_cold_attack, "cold_attack" },
		{ k_ability_cold_resistance, "cold_resistance" },
		{ k_ability_curse, "curse" },
		{ k_ability_death_protection, "death_protection" },
		{ k_ability_devouring, "devouring" },
		{ k_ability_elemental, "elemental" },
		{ k_ability_extra_melee_attack, "extra_melee_attack" },
		{ k_ability_extra_ranged_attack, "extra_ranged_attack" },
		{ k_ability_fire_attack, "fire_attack" },
		{ k_ability_fire_resistance, "fire_resistance" },
		{ k_ability_fire_shield, "fire_shield" },
		{ k_ability_first_strike, "first_strike" },
		{ k_ability_first_strike_immunity, "first_strike_immunity" },
		{ k_ability_flying, "flying" },
		{ k_ability_fortune, "fortune" },
		{ k_ability_freeze, "freeze" },
		{ k_ability_taxpayer, "taxpayer" },
		{ k_ability_giantslayer, "giantslayer" },
		{ k_ability_ignore_magic_resistance, "ignore_magic_resistance" },
		{ k_ability_ignore_wards, "ignore_wards" },
		{ k_ability_ignore_zones_of_control, "ignore_zones_of_control" },
		{ k_ability_insubstantial, "insubstantial" },
		{ k_ability_hydra_strike, "hydra_strike" },
		{ k_ability_hypnotize, "hypnotize" },
		{ k_ability_magic_immunity, "magic_immunity" },
		{ k_ability_melee_giantslayer, "melee_giantslayer" },
		{ k_ability_life_protection, "life_protection" },
		{ k_ability_lightning, "lightning" },
		{ k_ability_long_range, "long_range" },
		{ k_ability_long_weapon, "long_weapon" },
		{ k_ability_magic_mirror, "magic_mirror" },
		{ k_ability_magic_resistance, "magic_resistance" },
		{ k_ability_mana_leech, "mana_leech" },
		{ k_ability_mechanical, "mechanical" },
		{ k_ability_mirth, "mirth" },
		{ k_ability_negate_mind_immunity, "negate_mind_immunity" },
		{ k_ability_no_retaliation, "no_retaliation" },
		{ k_ability_normal_melee, "normal_melee" },
		{ k_ability_panic, "panic" },
		{ k_ability_poison, "poison" },
		{ k_ability_random_curse, "random_curse" },
		{ k_ability_ranged, "ranged" },
		{ k_ability_ranged_first_strike, "ranged_first_strike" },
		{ k_ability_ranged_giantslayer, "ranged_giantslayer" },
		{ k_ability_ranged_stun, "ranged_stun" },
		{ k_ability_rebirth, "rebirth" },
		{ k_ability_regeneration, "regeneration" },
		{ k_ability_resurrection, "resurrection" },
		{ k_ability_sea_bonus, "sea_bonus" },
		{ k_ability_shoots_twice, "shoots_twice" },
		{ k_ability_short_range, "short_range" },
		{ k_ability_siege_machine, "siege_machine" },
		{ k_ability_skeletal, "skeletal" },
		{ k_ability_spell_vulnerability, "spell_vulnerability" },
		{ k_ability_spellcaster, "spellcaster" },
		{ k_ability_stealth, "stealth" },
		{ k_ability_stone_skin, "stone_skin" },
		{ k_ability_stone_gaze, "stone_gaze" },
		{ k_ability_strength, "strength" },
		{ k_ability_strike_and_return, "strike_and_return" },
		{ k_ability_strikes_twice, "strikes_twice" },
		{ k_ability_stunning, "stunning" },
		{ k_ability_summons_demons, "summons_demons" },
		{ k_ability_teleport, "teleport" },
		{ k_ability_terror, "terror" },
		{ k_ability_toughness, "toughness" },
		{ k_ability_undead, "undead" },
		{ k_ability_unlimited_retaliation, "unlimited_retaliation" },
		{ k_ability_unlimited_shots, "unlimited_shots" },
		{ k_ability_vampire, "vampire" },
		{ k_ability_weakness, "weakness" },
		{ k_ability_large_area_effect, "large_area_effect" },
		{ k_ability_arc_breath_attack, "arc_breath_attack" },
		{ k_ability_no_ranged_penalties, "no_ranged_penalties" },
	};
	int const k_ability_keyword_count = ELEMENTS_OF(k_ability_keywords);

	DATA_AT(0x00aafc30)
	t_enum_map<t_creature_ability> const k_ability_map(
		k_ability_keywords, k_ability_keywords + k_ability_keyword_count, k_ability_count, k_ability_none);

	DATA_AT(0x00aafc28)
	t_bitmap_group_cache const k_ability_icons("icons.skills.creature.52");

	struct t_ability_property
	{
		std::string name;
		std::string help;
	}; // SIZE(t_ability_property, 0x20)

	class t_property_table
	{
	public:
		t_property_table();

		t_ability_property const& operator[](t_creature_ability ability) const
		{
			return m_properties[ability];
		}

	private:
		t_ability_property m_properties[k_ability_count];
	};

	// Each row has a keyword, a name and a help text. The row with the headings
	// has no known keyword.
	//
	// Evidence: the debug build has the same calls at the same places with the first two statements
	// about the row, which the second begin() makes useless.
	VA(0x0063ec70, 0x213)
	t_property_table::t_property_table()
	{
		t_pointer_cache<t_table> cache("creature_abilities");
		t_cached_ptr<t_table>    table = cache.get();
		t_table::const_iterator  row = table->begin();

		row++;
		for (row = table->begin(); row != table->end(); row++)
		{
			if ((*row)[k_column_keyword].empty())
				continue;

			t_creature_ability ability = k_ability_map[(*row)[k_column_keyword]];

			if (ability < 0)
				continue;

			t_ability_property& property = m_properties[ability];

			property.name = (*row)[k_column_name];
			property.help = (*row)[k_column_help_text];
		}
	}

}

static t_ability_property const& get_properties(t_creature_ability ability)
{
	DATA_AT(0x00aaf160)
	static t_property_table const table;

	return table[ability];
}

VA(0x0063ee90, 0x23)
std::string get_ability_keyword(t_creature_ability ability)
{
	return k_ability_map[ability];
}

VA(0x0063eec0, 0x156)
std::string get_ability_name(t_creature_ability ability)
{
	return get_properties(ability).name;
}

VA(0x0063f040, 0x155)
std::string get_ability_help(t_creature_ability ability)
{
	return get_properties(ability).help;
}

VA(0x0063f1a0, 0x20)
t_cached_ptr<t_bitmap_group> get_ability_icons(int size)
{
	return k_ability_icons.get();
}
