#include "precompiled.h"

#include "creature_traits.h"

#include <algorithm>
#include <assert.h>
#include <ctype.h>
#include <stdlib.h>

#include "bitmap_group_cache.h"
#include "bitmap_pool.h"
#include "elements_of.h"
#include "expansion_version.h"
#include "external_string.h"
#include "installed_expansion.h"
#include "pointer_cache.h"
#include "portrait_size.h"
#include "spell_properties.h"
#include "string_pair.h"
#include "table.h"

namespace
{
	// The columns of the table of creatures.
	enum t_creature_column
	{
		k_column_keyword,
		k_column_name,
		k_column_name_with_article,
		k_column_plural_name,
		k_column_plural_name_with_article,
		k_column_level,
		k_column_alignment,
		k_column_hit_points,
		k_column_damage_low,
		k_column_damage_high,
		k_column_offense,
		k_column_defense,
		k_column_combat_movement,
		k_column_speed,
		k_column_shots,
		k_column_spell_points,
		k_column_spell_power,
		k_column_growth,
		k_column_cost, // one for each material
		k_column_experience = k_column_cost + k_material_count,
		k_column_short_help_text,
		k_column_help_text
	};

	class t_abilities : public std::vector<t_creature_ability>
	{
	public:
		t_abilities(t_creature_type type, t_creature_ability ability);
		t_abilities(t_creature_type type, t_creature_ability ability_1, t_creature_ability ability_2);
		t_abilities(t_creature_type type, t_creature_ability ability_1, t_creature_ability ability_2,
		            t_creature_ability ability_3);
		t_abilities(t_creature_type type, t_creature_ability ability_1, t_creature_ability ability_2,
		            t_creature_ability ability_3, t_creature_ability ability_4);

		t_creature_type get_type() const
		{
			return m_type;
		}

	private:
		t_creature_type m_type;
	};

	struct t_dwelling_creature
	{
		t_town_building dwelling;
		t_creature_type creature;
	};

	// The creatures of the six kinds of towns.
	DATA_AT(0x009853d0)
	t_dwelling_creature const k_dwelling_creatures[] = {
		{ k_building_dwelling_1, k_creature_squire },
		{ k_building_dwelling_2, k_creature_crossbowman },
		{ k_building_dwelling_3, k_creature_pikeman },
		{ k_building_dwelling_4, k_creature_ballista },
		{ k_building_dwelling_5, k_creature_crusader },
		{ k_building_dwelling_6, k_creature_monk },
		{ k_building_dwelling_7, k_creature_champion },
		{ k_building_dwelling_8, k_creature_archangel },
		{ k_building_dwelling_1, k_creature_dwarf },
		{ k_building_dwelling_2, k_creature_halfling },
		{ k_building_dwelling_3, k_creature_gold_golem },
		{ k_building_dwelling_4, k_creature_mage },
		{ k_building_dwelling_5, k_creature_naga },
		{ k_building_dwelling_6, k_creature_genie },
		{ k_building_dwelling_7, k_creature_dragon_golem },
		{ k_building_dwelling_8, k_creature_titan },
		{ k_building_dwelling_1, k_creature_skeleton },
		{ k_building_dwelling_2, k_creature_imp },
		{ k_building_dwelling_3, k_creature_ghost },
		{ k_building_dwelling_4, k_creature_cerberus },
		{ k_building_dwelling_5, k_creature_vampire },
		{ k_building_dwelling_6, k_creature_venom_spawn },
		{ k_building_dwelling_7, k_creature_bone_dragon },
		{ k_building_dwelling_8, k_creature_archdevil },
		{ k_building_dwelling_1, k_creature_bandit },
		{ k_building_dwelling_2, k_creature_orc },
		{ k_building_dwelling_3, k_creature_medusa },
		{ k_building_dwelling_4, k_creature_minotaur },
		{ k_building_dwelling_5, k_creature_nightmare },
		{ k_building_dwelling_6, k_creature_efreet },
		{ k_building_dwelling_7, k_creature_hydra },
		{ k_building_dwelling_8, k_creature_black_dragon },
		{ k_building_dwelling_1, k_creature_wolf },
		{ k_building_dwelling_2, k_creature_sprite },
		{ k_building_dwelling_3, k_creature_white_tiger },
		{ k_building_dwelling_4, k_creature_elf },
		{ k_building_dwelling_5, k_creature_griffin },
		{ k_building_dwelling_6, k_creature_unicorn },
		{ k_building_dwelling_7, k_creature_phoenix },
		{ k_building_dwelling_8, k_creature_faerie_dragon },
		{ k_building_dwelling_1, k_creature_berserker },
		{ k_building_dwelling_2, k_creature_centaur },
		{ k_building_dwelling_3, k_creature_nomad },
		{ k_building_dwelling_4, k_creature_harpy },
		{ k_building_dwelling_5, k_creature_ogre_mage },
		{ k_building_dwelling_6, k_creature_cyclops },
		{ k_building_dwelling_7, k_creature_thunderbird },
		{ k_building_dwelling_8, k_creature_behemoth },
	};
	int const                 k_dwelling_creature_count = ELEMENTS_OF(k_dwelling_creatures);

	DATA_AT(0x00985550)
	t_creature_type const k_gathering_storm_creatures[] = {
		k_creature_goblin_knight,
		k_creature_evil_sorceress,
		k_creature_gargantuan,
		k_creature_dark_champion,
	};
	int const             k_gathering_storm_count = ELEMENTS_OF(k_gathering_storm_creatures);

	DATA_AT(0x00985560)
	t_creature_type const k_winds_of_war_creatures[] = {
		k_creature_catapult,
		k_creature_frenzied_gnasher,
		k_creature_mega_dragon,
	};
	int const             k_winds_of_war_count = ELEMENTS_OF(k_winds_of_war_creatures);

	DATA_AT(0x00ab1f30)
	t_creature_traits k_creature_traits[k_creature_count];

	DATA_AT(0x00ab1f28)
	t_pointer_cache<t_table> g_creature_table("creatures");

	DATA_AT(0x00ab1960)
	t_abilities const k_abilities[] = {
		t_abilities(k_creature_air_elemental, k_ability_flying, k_ability_elemental, k_ability_insubstantial),
		t_abilities(k_creature_archangel, k_ability_flying, k_ability_resurrection),
		t_abilities(k_creature_ballista, k_ability_ranged, k_ability_mechanical, k_ability_long_range, k_ability_siege_machine),
		t_abilities(k_creature_bandit, k_ability_stealth),
		t_abilities(k_creature_beholder, k_ability_ranged, k_ability_flying, k_ability_random_curse),
		t_abilities(k_creature_behemoth, k_ability_strength),
		t_abilities(k_creature_black_dragon, k_ability_flying, k_ability_magic_immunity, k_ability_breath_attack),
		t_abilities(k_creature_bone_dragon, k_ability_flying, k_ability_undead, k_ability_skeletal, k_ability_panic),
		t_abilities(k_creature_centaur, k_ability_ranged, k_ability_normal_melee, k_ability_short_range),
		t_abilities(k_creature_cerberus, k_ability_no_retaliation, k_ability_3_headed_attack),
		t_abilities(k_creature_champion, k_ability_first_strike, k_ability_charging),
		t_abilities(k_creature_crossbowman, k_ability_ranged, k_ability_long_range),
		t_abilities(k_creature_crusader, k_ability_strikes_twice, k_ability_death_protection),
		t_abilities(k_creature_cyclops, k_ability_ranged, k_ability_area_effect),
		t_abilities(k_creature_venom_spawn, k_ability_ranged, k_ability_poison),
		t_abilities(k_creature_archdevil, k_ability_teleport, k_ability_summons_demons, k_ability_life_protection),
		t_abilities(k_creature_dragon_golem, k_ability_first_strike, k_ability_first_strike_immunity, k_ability_mechanical),
		t_abilities(k_creature_dwarf, k_ability_magic_resistance),
		t_abilities(k_creature_earth_elemental, k_ability_elemental, k_ability_magic_resistance),
		t_abilities(k_creature_efreet, k_ability_flying, k_ability_fire_shield, k_ability_fire_attack, k_ability_fire_resistance),
		t_abilities(k_creature_elf, k_ability_ranged, k_ability_shoots_twice, k_ability_ranged_first_strike),
		t_abilities(k_creature_faerie_dragon, k_ability_flying, k_ability_spellcaster, k_ability_magic_mirror),
		t_abilities(k_creature_fire_elemental, k_ability_ranged, k_ability_elemental, k_ability_fire_attack, k_ability_fire_resistance),
		t_abilities(k_creature_gargoyle, k_ability_flying, k_ability_elemental, k_ability_stone_skin),
		t_abilities(k_creature_genie, k_ability_flying, k_ability_spellcaster),
		t_abilities(k_creature_ghost, k_ability_flying, k_ability_undead, k_ability_aging, k_ability_insubstantial),
		t_abilities(k_creature_berserker, k_ability_strikes_twice, k_ability_berserk),
		t_abilities(k_creature_gold_golem, k_ability_mechanical, k_ability_magic_resistance),
		t_abilities(k_creature_griffin, k_ability_flying, k_ability_unlimited_retaliation),
		t_abilities(k_creature_halfling, k_ability_ranged, k_ability_giantslayer),
		t_abilities(k_creature_harpy, k_ability_flying, k_ability_no_retaliation, k_ability_strike_and_return),
		t_abilities(k_creature_hydra, k_ability_no_retaliation, k_ability_hydra_strike),
		t_abilities(k_creature_ice_demon, k_ability_freeze, k_ability_cold_attack, k_ability_cold_resistance),
		t_abilities(k_creature_imp, k_ability_flying, k_ability_mana_leech),
		t_abilities(k_creature_leprechaun, k_ability_fortune),
		t_abilities(k_creature_mage, k_ability_spellcaster),
		t_abilities(k_creature_mantis, k_ability_flying, k_ability_first_strike, k_ability_binding),
		t_abilities(k_creature_medusa, k_ability_ranged, k_ability_normal_melee, k_ability_unlimited_shots, k_ability_stone_gaze),
		t_abilities(k_creature_mermaid, k_ability_hypnotize),
		t_abilities(k_creature_minotaur, k_ability_block),
		t_abilities(k_creature_monk, k_ability_ranged, k_ability_death_protection),
		t_abilities(k_creature_mummy, k_ability_undead, k_ability_curse),
		t_abilities(k_creature_naga, k_ability_no_retaliation),
		t_abilities(k_creature_nightmare, k_ability_terror),
		t_abilities(k_creature_nomad, k_ability_first_strike),
		t_abilities(k_creature_ogre_mage, k_ability_bloodlust),
		t_abilities(k_creature_orc, k_ability_ranged, k_ability_normal_melee, k_ability_short_range),
		t_abilities(k_creature_peasant, k_ability_taxpayer),
		t_abilities(k_creature_phoenix, k_ability_flying, k_ability_rebirth, k_ability_breath_attack, k_ability_fire_resistance),
		t_abilities(k_creature_pikeman, k_ability_long_weapon, k_ability_first_strike_immunity),
		t_abilities(k_creature_pirate, k_ability_sea_bonus),
		t_abilities(k_creature_satyr, k_ability_mirth),
		t_abilities(k_creature_sea_monster, k_ability_devouring),
		t_abilities(k_creature_skeleton, k_ability_undead, k_ability_skeletal),
		t_abilities(k_creature_squire, k_ability_stunning),
		t_abilities(k_creature_sprite, k_ability_flying, k_ability_no_retaliation),
		t_abilities(k_creature_thunderbird, k_ability_flying, k_ability_lightning),
		t_abilities(k_creature_titan, k_ability_ranged, k_ability_normal_melee, k_ability_chaos_protection),
		t_abilities(k_creature_troglodyte, k_ability_blind),
		t_abilities(k_creature_troll, k_ability_regeneration),
		t_abilities(k_creature_unicorn, k_ability_blinding),
		t_abilities(k_creature_vampire, k_ability_undead, k_ability_flying, k_ability_no_retaliation, k_ability_vampire),
		t_abilities(k_creature_waspwort, k_ability_ranged, k_ability_weakness),
		t_abilities(k_creature_water_elemental, k_ability_elemental, k_ability_spellcaster, k_ability_cold_resistance, k_ability_cold_attack),
		t_abilities(k_creature_white_tiger, k_ability_first_strike),
		t_abilities(k_creature_wolf, k_ability_strikes_twice),
		t_abilities(k_creature_zombie, k_ability_undead, k_ability_toughness),
		t_abilities(k_creature_goblin_knight, k_ability_magic_resistance, k_ability_stone_skin, k_ability_first_strike_immunity),
		t_abilities(k_creature_evil_sorceress, k_ability_teleport, k_ability_spellcaster, k_ability_magic_mirror),
		t_abilities(k_creature_gargantuan, k_ability_ranged, k_ability_shoots_twice, k_ability_area_effect, k_ability_normal_melee),
		t_abilities(k_creature_dark_champion, k_ability_charging, k_ability_undead, k_ability_terror, k_ability_regeneration),
		t_abilities(k_creature_catapult, k_ability_ranged, k_ability_mechanical, k_ability_no_ranged_penalties, k_ability_large_area_effect),
		t_abilities(k_creature_frenzied_gnasher, k_ability_magic_immunity, k_ability_berserk),
		t_abilities(k_creature_mega_dragon, k_ability_arc_breath_attack, k_ability_magic_resistance),
	};
}

DATA_AT(0x00ab1958)
static t_bitmap_group_cache const k_portraits_52("icons.creatures.52");

DATA_AT(0x00ab1950)
static t_bitmap_group_cache const k_portraits_82("icons.creatures.82");

// The keywords of the creatures are the names of their portraits.
VA(0x00656250, 0x209)
static std::vector<t_string_pair> const& get_definitions()
{
	DATA_AT(0x00ab1938)
	static std::vector<t_string_pair> definition_list;
	DATA_AT(0x00ab5ff0)
	static bool s_definitions_made = false;

	t_string_pair pair;

	if (s_definitions_made)
		return definition_list;
	s_definitions_made = true;
	pair.value = 0;
	definition_list.reserve(k_creature_count);
	for (int i = 0; i < k_creature_count; i++)
	{
		pair.name = get_keyword(t_creature_type(i));
		definition_list.push_back(pair);
	}
	return definition_list;
}

VA(0x00654f30, 0xcc)
t_abilities::t_abilities(t_creature_type type, t_creature_ability ability)
	: m_type(type)
{
	push_back(ability);
}

VA(0x00655000, 0x1c1)
t_abilities::t_abilities(t_creature_type type, t_creature_ability ability_1, t_creature_ability ability_2)
	: m_type(type)
{
	push_back(ability_1);
	push_back(ability_2);
}

VA(0x006551d0, 0x1d8)
t_abilities::t_abilities(t_creature_type type, t_creature_ability ability_1, t_creature_ability ability_2,
                         t_creature_ability ability_3)
	: m_type(type)
{
	push_back(ability_1);
	push_back(ability_2);
	push_back(ability_3);
}

VA(0x006553b0, 0x1e8)
t_abilities::t_abilities(t_creature_type type, t_creature_ability ability_1, t_creature_ability ability_2,
                         t_creature_ability ability_3, t_creature_ability ability_4)
	: m_type(type)
{
	push_back(ability_1);
	push_back(ability_2);
	push_back(ability_3);
	push_back(ability_4);
}

VA(0x00655f90, 0x18f)
static void set_abilities()
{
	for (int i = 0; i < ELEMENTS_OF(k_abilities); i++)
	{
		t_creature_type type = k_abilities[i].get_type();

		assert(type != k_creature_none);

		t_creature_traits& traits = k_creature_traits[type];

		traits.ability_list = k_abilities[i];
		for (int j = 0; j < traits.ability_list.size(); j++)
			traits.abilities.set(traits.ability_list[j]);
	}
}

VA(0x00656120, 0x27)
static void set_creature_dwellings()
{
	for (unsigned int i = 0; i < k_dwelling_creature_count; i++)
	{
		t_creature_type creature = k_dwelling_creatures[i].creature;

		assert(creature != k_creature_none);
		k_creature_traits[creature].dwelling = k_dwelling_creatures[i].dwelling;
	}
}

static t_bitmap_pool& get_portraits_52()
{
	DATA_AT(0x00ab1910)
	static t_bitmap_pool images(&k_portraits_52, get_definitions().begin(), get_definitions().end());

	return images;
}

VA(0x00656150, 0xf6)
static void set_portraits()
{
	for (int i = 0; i < k_creature_count; i++)
		k_creature_traits[i].portrait = get_portraits_52().find(get_keyword(t_creature_type(i)));
}

VA(0x006555c0, 0x9cf)
static void read_traits()
{
	DATA_AT(0x00ab5ff1)
	static bool s_creatures_read = false;

	if (s_creatures_read)
		return;
	s_creatures_read = true;

	t_cached_ptr<t_table> table = g_creature_table.get();
	t_creature_traits     traits;
	std::string           keyword;
	t_table::iterator     row = table->begin();

	row++; // the table has two rows of headings
	for (row++; row != table->end(); row++)
	{
		if (row->size() == 0)
			continue;
		keyword = (*row)[k_column_keyword];
		if (keyword.empty())
			continue;

		t_creature_type type = get_creature(keyword);

		if (type == k_creature_none)
			continue;
		assert(type < k_creature_count);
		traits.name = (*row)[k_column_name];
		traits.name_with_article = (*row)[k_column_name_with_article];
		traits.plural_name = (*row)[k_column_plural_name];
		traits.plural_name_with_article = (*row)[k_column_plural_name_with_article];
		traits.level = atoi((*row)[k_column_level].c_str());
		traits.alignment = get_town_type((*row)[k_column_alignment].c_str());
		traits.hit_points = atoi((*row)[k_column_hit_points].c_str());
		traits.damage_low = atoi((*row)[k_column_damage_low].c_str());
		traits.damage_high = atoi((*row)[k_column_damage_high].c_str());
		// The table has ten times these two.
		traits.offense = atoi((*row)[k_column_offense].c_str()) * 0.1;
		traits.defense = atoi((*row)[k_column_defense].c_str()) * 0.1;
		traits.combat_movement = atoi((*row)[k_column_combat_movement].c_str());
		traits.speed = atoi((*row)[k_column_speed].c_str());
		traits.shots = atoi((*row)[k_column_shots].c_str());
		traits.spell_points = atoi((*row)[k_column_spell_points].c_str());
		traits.spell_power = atoi((*row)[k_column_spell_power].c_str());
		traits.growth = atoi((*row)[k_column_growth].c_str());
		traits.cost[k_gold] = atoi((*row)[k_column_cost + k_gold].c_str());
		traits.cost[k_wood] = atoi((*row)[k_column_cost + k_wood].c_str());
		traits.cost[k_ore] = atoi((*row)[k_column_cost + k_ore].c_str());
		traits.cost[k_crystal] = atoi((*row)[k_column_cost + k_crystal].c_str());
		traits.cost[k_sulfur] = atoi((*row)[k_column_cost + k_sulfur].c_str());
		traits.cost[k_mercury] = atoi((*row)[k_column_cost + k_mercury].c_str());
		traits.cost[k_gems] = atoi((*row)[k_column_cost + k_gems].c_str());
		traits.experience = atoi((*row)[k_column_experience].c_str());
		traits.short_help_text = (*row)[k_column_short_help_text];
		traits.help_text = (*row)[k_column_help_text];
		traits.dwelling = k_building_none;
		traits.enabled = true;
		traits.expansion = k_original_game;
		k_creature_traits[type] = traits;
	}

	bool         enabled;
	unsigned int i;

	enabled = get_installed_expansion() >= k_gathering_storm;
	for (i = 0; i < k_gathering_storm_count; i++)
	{
		t_creature_traits& creature = k_creature_traits[k_gathering_storm_creatures[i]];

		creature.enabled = enabled;
		creature.expansion = k_gathering_storm;
	}
	enabled = get_installed_expansion() >= k_winds_of_war;
	for (i = 0; i < k_winds_of_war_count; i++)
	{
		t_creature_traits& creature = k_creature_traits[k_winds_of_war_creatures[i]];

		creature.enabled = enabled;
		creature.expansion = k_winds_of_war;
	}
	set_creature_dwellings();
	set_portraits();
	set_abilities();
}

VA(0x006555a0, 0x1b)
t_creature_traits const& get_traits(t_creature_type type)
{
	assert(type != k_creature_none);
	read_traits();
	return k_creature_traits[type];
}

VA(0x00656890, 0x271)
std::string get_creature_name(t_creature_type type, int count, bool with_article, bool capitalize)
{
	std::string              name;
	t_creature_traits const& traits = get_traits(type);

	if (with_article)
	{
		if (count == 1)
			name = traits.name_with_article;
		else
			name = traits.plural_name_with_article;
	}
	else
	{
		if (count == 1)
			name = traits.name;
		else
			name = traits.plural_name;
	}
	if (capitalize)
	{
		std::transform(name.begin(), name.begin() + 1, name.begin(), toupper);
		for (std::string::iterator i = name.begin(); i != name.end(); i++)
		{
			if (*i == ' ' && i + 1 != name.end())
				std::transform(i + 1, i + 2, i + 1, toupper);
		}
	}
	return name;
}

static t_bitmap_pool& get_portraits_82()
{
	DATA_AT(0x00ab18e8)
	static t_bitmap_pool images(&k_portraits_82, get_definitions().begin(), get_definitions().end());

	return images;
}

VA(0x00656b10, 0xf4)
t_cached_ptr<t_bitmap_layer> get_creature_portrait(t_creature_type type, int size)
{
	assert(type != k_creature_none);
	read_traits();
	if (size < k_large_portrait_size)
		return get_portraits_52().get(k_creature_traits[type].portrait);
	return get_portraits_82().get(k_creature_traits[type].portrait);
}

namespace
{
	// The spells that creatures cast.
	class t_creature_spell_library
	{
	public:
		t_creature_spell_library();

		t_spell get_default_spell(t_creature_type type) const
		{
			return m_default_spells[type];
		}
		bool knows(t_creature_type type, t_spell spell) const
		{
			return m_spells[type].test(spell);
		}

	private:
		t_spell                    m_default_spells[k_creature_count]; // what it casts if the player does not choose
		std::bitset<k_spell_count> m_spells[k_creature_count];
	};
}

VA(0x00656c20, 0x2c8)
t_creature_spell_library::t_creature_spell_library()
{
	struct t_creature_spell
	{
		t_creature_type creature;
		t_spell         spell;
	};
	t_creature_spell const k_creature_spells[] = {
		{ k_creature_archangel, k_spell_resurrection },
		{ k_creature_archdevil, k_spell_summon_demon },
		{ k_creature_faerie_dragon, k_spell_lightning },
		{ k_creature_faerie_dragon, k_spell_confusion },
		{ k_creature_faerie_dragon, k_spell_fire_ring },
		{ k_creature_faerie_dragon, k_spell_fireball },
		{ k_creature_genie, k_spell_ice_bolt },
		{ k_creature_genie, k_spell_order_slow },
		{ k_creature_genie, k_spell_cowardice },
		{ k_creature_genie, k_spell_illusionary_ally },
		{ k_creature_genie, k_spell_song_of_peace },
		{ k_creature_genie, k_spell_spiritual_fervor },
		{ k_creature_leprechaun, k_spell_fortune },
		{ k_creature_mage, k_spell_magic_fist },
		{ k_creature_mage, k_spell_curse },
		{ k_creature_mage, k_spell_poison },
		{ k_creature_mage, k_spell_raise_skeletons },
		{ k_creature_mage, k_spell_blur },
		{ k_creature_nightmare, k_spell_terror },
		{ k_creature_ogre_mage, k_spell_bloodlust },
		{ k_creature_phoenix, k_spell_rebirth },
		{ k_creature_satyr, k_spell_spiritual_fervor },
		{ k_creature_water_elemental, k_spell_ice_bolt },
		{ k_creature_water_elemental, k_spell_quicksand },
		{ k_creature_water_elemental, k_spell_slow },
		{ k_creature_water_elemental, k_spell_weakness },
		{ k_creature_evil_sorceress, k_spell_implosion },
		{ k_creature_evil_sorceress, k_spell_mass_cancellation },
		{ k_creature_evil_sorceress, k_spell_banish },
		{ k_creature_evil_sorceress, k_spell_mass_slow },
		{ k_creature_dark_champion, k_spell_terror },
	};
	int                    i;

	for (i = 0; i < k_creature_count; i++)
		m_default_spells[i] = k_spell_none;
	for (i = 0; i < ELEMENTS_OF(k_creature_spells); i++)
	{
		t_creature_type creature = k_creature_spells[i].creature;
		t_spell         spell = k_creature_spells[i].spell;

		m_spells[creature].set(spell);
		if (m_default_spells[creature] == k_spell_none && is_single_target(spell))
			m_default_spells[creature] = spell;
	}
}

// Dead in retail (never called): the creatures that a player can have.
//
// Evidence: the debug build has it here, two comparisons long. Chosen for the match, not proven:
// the two creatures. Charm and Diplomacy leave out just these two (get_charmed_creatures and
// get_diplomacy_creatures); any other pair would have the same size.
bool is_ownable(t_creature_type type)
{
	return type != k_creature_mermaid && type != k_creature_sea_monster;
}

// Dead in retail (never called): only the editor calls it.
bool is_sea_creature(t_creature_type type)
{
	return type == k_creature_mermaid || type == k_creature_sea_monster;
}

static t_creature_spell_library const& get_creature_spells()
{
	DATA_AT(0x00ab10c8)
	static t_creature_spell_library const s_creature_spells;

	return s_creature_spells;
}

VA(0x00656ef0, 0x6b)
bool knows_spell(t_creature_type type, t_spell spell)
{
	return get_creature_spells().knows(type, spell);
}

VA(0x00656f70, 0x45)
t_spell get_default_spell(t_creature_type type)
{
	return get_creature_spells().get_default_spell(type);
}

VA(0x00656fc0, 0x17a)
t_missile_type get_missile_type(t_creature_type type)
{
	DATA_AT(0x00ab0fa0)
	static t_missile_type s_missiles[k_creature_count];
	DATA_AT(0x00ab5ff2)
	static bool s_missiles_set = false;

	if (!s_missiles_set)
	{
		struct t_creature_missile
		{
			t_creature_type creature;
			t_missile_type  missile;
		};
		t_creature_missile const k_creature_missiles[] = {
			{ k_creature_ballista, k_missile_heavy_bolt },
			{ k_creature_beholder, k_missile_beam },
			{ k_creature_centaur, k_missile_spear },
			{ k_creature_crossbowman, k_missile_arrow },
			{ k_creature_cyclops, k_missile_boulder },
			{ k_creature_venom_spawn, k_missile_spittle },
			{ k_creature_elf, k_missile_arrow },
			{ k_creature_fire_elemental, k_missile_fire_bolt },
			{ k_creature_halfling, k_missile_pebble },
			{ k_creature_mage, k_missile_magic },
			{ k_creature_monk, k_missile_magic },
			{ k_creature_orc, k_missile_axe },
			{ k_creature_titan, k_missile_lightning },
			{ k_creature_waspwort, k_missile_thorn },
			{ k_creature_gargantuan, k_missile_boulder },
			{ k_creature_evil_sorceress, k_missile_magic },
			{ k_creature_catapult, k_missile_catapult_fireball },
		};
		int                      i;

		s_missiles_set = true;
		for (i = 0; i < k_creature_count; i++)
			s_missiles[i] = k_missile_none;
		for (i = 0; i < ELEMENTS_OF(k_creature_missiles); i++)
			s_missiles[k_creature_missiles[i].creature] = k_creature_missiles[i].missile;
	}
	return s_missiles[type];
}

// The size of a crowd whose number is not told, by the words of its texts. The names are ours.
enum
{
	k_army_size_few,
	k_army_size_several,
	k_army_size_band,
	k_army_size_dozens,
	k_army_size_scores,
	k_army_size_company,
	k_army_size_hundreds,
	k_army_size_host,
	k_army_size_legion,
	k_army_size_thousands
};

DATA_AT(0x00ab0d48)
static t_external_string const k_army_size_names[][k_article_type_count] = {
	{ t_external_string("few.creatures"), t_external_string("few.a.creatures"), t_external_string("few.the.creatures") },
	{ t_external_string("several.creatures"), t_external_string("several.a.creatures"), t_external_string("several.the.creatures") },
	{ t_external_string("band.creatures"), t_external_string("band.a.creatures"), t_external_string("band.the.creatures") },
	{ t_external_string("dozens.creatures"), t_external_string("dozens.a.creatures"), t_external_string("dozens.the.creatures") },
	{ t_external_string("scores.creatures"), t_external_string("scores.a.creatures"), t_external_string("scores.the.creatures") },
	{ t_external_string("company.creatures"), t_external_string("company.a.creatures"), t_external_string("company.the.creatures") },
	{ t_external_string("hundreds.creatures"), t_external_string("hundreds.a.creatures"), t_external_string("hundreds.the.creatures") },
	{ t_external_string("host.creatures"), t_external_string("host.a.creatures"), t_external_string("host.the.creatures") },
	{ t_external_string("legion.creatures"), t_external_string("legion.a.creatures"), t_external_string("legion.the.creatures") },
	{ t_external_string("thousands.creatures"), t_external_string("thousands.a.creatures"), t_external_string("thousands.the.creatures") },
};

//     1     5         10     20       50       100      250        500    1000     2500
//     | few | several | band | dozens | scores | company | hundreds | host | legion | thousands
//
// Above each name stands the smallest number that gets it; the last one has no end.
VA(0x00657d00, 0x1a9)
std::string get_army_size_name(int count, t_article_type article)
{
	if (count < 5)
		return k_army_size_names[k_army_size_few][article];
	if (count < 10)
		return k_army_size_names[k_army_size_several][article];
	if (count < 20)
		return k_army_size_names[k_army_size_band][article];
	if (count < 50)
		return k_army_size_names[k_army_size_dozens][article];
	if (count < 100)
		return k_army_size_names[k_army_size_scores][article];
	if (count < 250)
		return k_army_size_names[k_army_size_company][article];
	if (count < 500)
		return k_army_size_names[k_army_size_hundreds][article];
	if (count < 1000)
		return k_army_size_names[k_army_size_host][article];
	if (count < 2500)
		return k_army_size_names[k_army_size_legion][article];
	return k_army_size_names[k_army_size_thousands][article];
}
