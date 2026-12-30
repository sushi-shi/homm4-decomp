#include "precompiled.h"

#include "spell_properties.h"

#include <assert.h>
#include <stdlib.h>

#include "creature_traits.h"
#include "elements_of.h"
#include "enum_map.h"
#include "enum_operators.h"
#include "pointer_cache.h"
#include "string_pair.h"
#include "table.h"

namespace
{
	// The columns of the table of the spells.
	enum t_spell_column
	{
		k_column_keyword,
		k_column_name,
		k_column_short_name,
		k_column_level,
		k_column_cost,
		k_column_alignment,
		k_column_base_power,
		k_column_power_increase,
		k_column_levels_per_increase,
		k_column_summoned_creature,
		k_column_adventure,
		k_column_blessing,
		k_column_combat,
		k_column_curse,
		k_column_damage,
		k_column_summoning,
		k_column_bodies,
		k_column_elementals,
		k_column_enemies,
		k_column_friends,
		k_column_mechanical,
		k_column_undead,
		k_column_default,
		k_column_not_dispelled,
		k_column_cold,
		k_column_fear,
		k_column_fire,
		k_column_healing,
		k_column_line_of_sight,
		k_column_mind,
		k_column_resisted,
		k_column_resisted_if_enemy,
		k_column_teachable,
		k_column_help_text,
		k_column_flavor_text,
		k_column_mage_guild_text,
		k_column_spellbook_text,
		k_column_high_priority,
		k_column_ai_type,
		k_column_ai_defense,
		k_column_ai_magic,
		k_column_mass_effect,
		k_column_ai_offense,
		k_column_ai_value
	};

	struct t_spell_properties
	{
		t_spell_properties();

		std::string     name;
		std::string     short_name;
		int             level;
		int             cost;
		// The power is base_power, and power_increase more for each
		// levels_per_increase levels of the hero.
		int             base_power;
		int             power_increase;
		int             levels_per_increase;
		t_creature_type summoned_creature;
		t_town_type     alignment;
		int             properties; // the bits k_spell_property_
		std::string     help_text;
		std::string     flavor_text;
		std::string     mage_guild_text;
		std::string     spellbook_text;
		t_ai_spell_type ai_type;
		int             ai_value;
	}; // SIZE(t_spell_properties, 0x88)

	// A column in which any mark sets a property.
	struct t_property_column
	{
		t_spell_column column;
		int            property;
	};

	DATA_AT(0x00994ac0)
	t_char_ptr_pair const k_spell_keywords[] = {
		{ k_spell_acid, "acid" },
		{ k_spell_aging, "aging" },
		{ k_spell_animate_dead, "animate dead" },
		{ k_spell_anti_magic, "anti magic" },
		{ k_spell_armageddon, "armageddon" },
		{ k_spell_banish, "banish" },
		{ k_spell_berserk, "berserk" },
		{ k_spell_bind_flyer, "bind flyer" },
		{ k_spell_bind_wound, "bind wound" },
		{ k_spell_binding, "binding" },
		{ k_spell_bless, "bless" },
		{ k_spell_blind, "blind" },
		{ k_spell_bloodfrenzy, "bloodfrenzy" },
		{ k_spell_bloodlust, "bloodlust" },
		{ k_spell_burning_hands, "burning hands" },
		{ k_spell_cancellation, "cancellation" },
		{ k_spell_celestial_armor, "celestial armor" },
		{ k_spell_chain_lightning, "chain lightning" },
		{ k_spell_clone, "clone" },
		{ k_spell_cloud_of_confusion, "cloud of confusion" },
		{ k_spell_cold_resistance, "cold resistance" },
		{ k_spell_confusion, "confusion" },
		{ k_spell_cowardice, "cowardice" },
		{ k_spell_curse, "curse" },
		{ k_spell_death_call, "death call" },
		{ k_spell_despair, "despair" },
		{ k_spell_disintegrate, "disintegrate" },
		{ k_spell_dispel, "dispel" },
		{ k_spell_displacement, "displacement" },
		{ k_spell_divine_aura, "divine aura" },
		{ k_spell_divine_intervention, "divine intervention" },
		{ k_spell_divine_protection, "divine protection" },
		{ k_spell_divine_retribution, "divine retribution" },
		{ k_spell_dragon_strength, "dragon strength" },
		{ k_spell_evil_hour, "evil hour" },
		{ k_spell_exorcism, "exorcism" },
		{ k_spell_fear, "fear" },
		{ k_spell_fear_effect, "fear_effect" },
		{ k_spell_fire_aura_effect, "fire_aura_effect" },
		{ k_spell_fire_bolt, "fire bolt" },
		{ k_spell_fire_resistance, "fire resistance" },
		{ k_spell_fire_ring, "fire ring" },
		{ k_spell_fire_shield, "fire shield" },
		{ k_spell_fireball, "fireball" },
		{ k_spell_firebreathing, "firebreathing" },
		{ k_spell_first_strike, "first strike" },
		{ k_spell_flight, "flight" },
		{ k_spell_forgetfulness, "forgetfulness" },
		{ k_spell_fortune, "fortune" },
		{ k_spell_freeze, "freeze" },
		{ k_spell_frozen, "frozen" },
		{ k_spell_choking_gas, "choking gas" },
		{ k_spell_giant_strength, "giant strength" },
		{ k_spell_greater_forgetfulness, "greater forgetfulness" },
		{ k_spell_guardian_angel, "guardian angel" },
		{ k_spell_hand_of_death, "hand of death" },
		{ k_spell_haste, "haste" },
		{ k_spell_heal, "heal" },
		{ k_spell_health_boost, "health boost" },
		{ k_spell_holy_armor, "holy armor" },
		{ k_spell_holy_retribution, "holy retribution" },
		{ k_spell_holy_water, "holy water" },
		{ k_spell_holy_word, "holy word" },
		{ k_spell_hypnotize, "hypnotize" },
		{ k_spell_ice_bolt, "ice bolt" },
		{ k_spell_illusionary_ally, "illusionary ally" },
		{ k_spell_implosion, "implosion" },
		{ k_spell_inferno, "inferno" },
		{ k_spell_kreegan_fire, "kreegan fire" },
		{ k_spell_life_drain, "life drain" },
		{ k_spell_lightning, "lightning" },
		{ k_spell_luck, "luck" },
		{ k_spell_magic_arrow, "magic arrow" },
		{ k_spell_magic_fist, "magic fist" },
		{ k_spell_magic_leech, "magic leech" },
		{ k_spell_magic_mirror, "magic mirror" },
		{ k_spell_magic_resistance, "magic resistance" },
		{ k_spell_mana, "mana" },
		{ k_spell_mana_leech, "mana_leech" },
		{ k_spell_mana_flare, "mana flare" },
		{ k_spell_martyr, "martyr" },
		{ k_spell_mass_bless, "mass bless" },
		{ k_spell_mass_cancellation, "mass cancellation" },
		{ k_spell_mass_curse, "mass curse" },
		{ k_spell_mass_dispel, "mass dispel" },
		{ k_spell_mass_exorcism, "mass exorcism" },
		{ k_spell_mass_first_strike, "mass first strike" },
		{ k_spell_mass_fortune, "mass fortune" },
		{ k_spell_mass_haste, "mass haste" },
		{ k_spell_mass_healing, "mass healing" },
		{ k_spell_mass_misfortune, "mass misfortune" },
		{ k_spell_mass_precision, "mass precision" },
		{ k_spell_mass_protection_from_chaos, "mass protection from chaos" },
		{ k_spell_mass_protection_from_death, "mass protection from death" },
		{ k_spell_mass_protection_from_nature, "mass protection from nature" },
		{ k_spell_mass_protection_from_order, "mass protection from order" },
		{ k_spell_mass_slayer, "mass slayer" },
		{ k_spell_mass_slow, "mass slow" },
		{ k_spell_mass_snake_strike, "mass snake strike" },
		{ k_spell_mass_sorrow, "mass sorrow" },
		{ k_spell_mass_spiritual_fervor, "mass spiritual fervor" },
		{ k_spell_mass_weakness, "mass weakness" },
		{ k_spell_mire, "mire" },
		{ k_spell_misfortune, "misfortune" },
		{ k_spell_morale, "morale" },
		{ k_spell_nature_haste, "nature haste" },
		{ k_spell_order_slow, "order slow" },
		{ k_spell_pain_mirror, "pain mirror" },
		{ k_spell_panic, "panic" },
		{ k_spell_pathfinding, "pathfinding" },
		{ k_spell_blur, "blur" },
		{ k_spell_plague, "plague" },
		{ k_spell_poison, "poison" },
		{ k_spell_poison_attack, "poison attack" },
		{ k_spell_power_drain, "power drain" },
		{ k_spell_prayer, "prayer" },
		{ k_spell_precision, "precision" },
		{ k_spell_immortality, "immortality" },
		{ k_spell_protection_from_chaos, "protection from chaos" },
		{ k_spell_protection_from_death, "protection from death" },
		{ k_spell_protection_from_life, "protection from life" },
		{ k_spell_protection_from_nature, "protection from nature" },
		{ k_spell_protection_from_order, "protection from order" },
		{ k_spell_quickness, "quickness" },
		{ k_spell_quicksand, "quicksand" },
		{ k_spell_raise_ghost, "raise ghost" },
		{ k_spell_raise_skeletons, "raise skeletons" },
		{ k_spell_raise_vampires, "raise vampires" },
		{ k_spell_mass_blur, "mass_blur" },
		{ k_spell_ray_of_suffering, "ray of suffering" },
		{ k_spell_rebirth, "rebirth" },
		{ k_spell_reflexes, "reflexes" },
		{ k_spell_regeneration, "regeneration" },
		{ k_spell_endurance, "endurance" },
		{ k_spell_resurrection, "resurrection" },
		{ k_spell_rock_growth, "rock growth" },
		{ k_spell_sacred_ground, "sacred ground" },
		{ k_spell_sacrifice, "sacrifice" },
		{ k_spell_sanctuary, "sanctuary" },
		{ k_spell_short_hypnotism, "short hypnotism" },
		{ k_spell_simple_healing, "simple healing" },
		{ k_spell_slayer, "slayer" },
		{ k_spell_slow, "slow" },
		{ k_spell_smoke, "smoke" },
		{ k_spell_snake_strike, "snake strike" },
		{ k_spell_song_of_peace, "song of peace" },
		{ k_spell_sorrow, "sorrow" },
		{ k_spell_speed, "speed" },
		{ k_spell_spell_shackle, "spell shackle" },
		{ k_spell_spiritual_fervor, "spiritual fervor" },
		{ k_spell_steal_all_enchantments, "steal all enchantments" },
		{ k_spell_steal_enchantment, "steal enchantment" },
		{ k_spell_stone_gaze, "stone_gaze" },
		{ k_spell_stoneskin, "stoneskin" },
		{ k_spell_strength, "strength" },
		{ k_spell_stun, "stun" },
		{ k_spell_summon_elf, "summon elf" },
		{ k_spell_summon_tiger, "summon tiger" },
		{ k_spell_summon_air_elemental, "summon air elemental" },
		{ k_spell_summon_boat, "summon boat" },
		{ k_spell_summon_cerberus, "summon cerberus" },
		{ k_spell_summon_demon, "summon demon" },
		{ k_spell_summon_venom_spawn, "summon venom spawn" },
		{ k_spell_summon_devils, "summon devils" },
		{ k_spell_summon_earth_elemental, "summon earth elemental" },
		{ k_spell_summon_faerie_dragon, "summon faerie dragon" },
		{ k_spell_summon_fire_elemental, "summon fire elemental" },
		{ k_spell_summon_griffin, "summon griffin" },
		{ k_spell_summon_ice_demon, "summon ice demon" },
		{ k_spell_summon_imps, "summon imps" },
		{ k_spell_summon_leprechaun, "summon leprechaun" },
		{ k_spell_summon_mantis, "summon mantis" },
		{ k_spell_summon_phoenix, "summon phoenix" },
		{ k_spell_summon_satyr, "summon satyr" },
		{ k_spell_summon_sprite, "summon sprite" },
		{ k_spell_summon_stinkbug, "summon stinkbug" },
		{ k_spell_summon_waspwort, "summon_waspwort" },
		{ k_spell_summon_unicorn, "summon unicorn" },
		{ k_spell_summon_water_elemental, "summon water elemental" },
		{ k_spell_summon_wolf, "summon wolf" },
		{ k_spell_teleport, "teleport" },
		{ k_spell_terrain_walk, "terrain walk" },
		{ k_spell_terror, "terror" },
		{ k_spell_town_gate, "town gate" },
		{ k_spell_vampiric_touch, "vampiric touch" },
		{ k_spell_visions, "visions" },
		{ k_spell_water_walk, "water walk" },
		{ k_spell_weakness, "weakness" },
		{ k_spell_berserk_effect, "berserk_effect" },
		{ k_spell_block, "block" },
		{ k_spell_devour, "devour" },
		{ k_spell_robe_of_the_guardian, "robe_of_the_guardian" },
		{ k_spell_hypnotize_effect, "hypnotize_effect" },
		{ k_spell_martyr_client, "martyr_client" },
		{ k_spell_sacrifice_client, "sacrifice_client" },
		{ k_spell_vampirism, "vampirism" },
		{ k_spell_acid_potion, "acid_potion" },
		{ k_spell_binding_potion, "binding_potion" },
		{ k_spell_cold_potion, "cold_potion" },
		{ k_spell_despair_potion, "despair_potion" },
		{ k_spell_endurance_potion, "endurance_potion" },
		{ k_spell_fire_potion, "fire_potion" },
		{ k_spell_fire_resistance_potion, "fire_resistance_potion" },
		{ k_spell_gas_potion, "gas_potion" },
		{ k_spell_healing_potion, "healing_potion" },
		{ k_spell_health_potion, "health_potion" },
		{ k_spell_holy_water_potion, "holy_water_potion" },
		{ k_spell_luck_potion, "luck_potion" },
		{ k_spell_mana_potion, "mana_potion" },
		{ k_spell_mirth_potion, "mirth_potion" },
		{ k_spell_poison_potion, "poison_potion" },
		{ k_spell_precognition_potion, "precognition_potion" },
		{ k_spell_quickness_potion, "quickness_potion" },
		{ k_spell_resistance_potion, "resistance_potion" },
		{ k_spell_restoration_potion, "restoration_potion" },
		{ k_spell_smoke_potion, "smoke_potion" },
		{ k_spell_speed_potion, "speed_potion" },
		{ k_spell_strength_potion, "strength_potion" },
	};
	int const k_spell_keyword_count = ELEMENTS_OF(k_spell_keywords);

	DATA_AT(0x00995190)
	t_char_ptr_pair const k_ai_type_keywords[] = {
		{ k_ai_spell_blessing, "blessing" },
		{ k_ai_spell_curse, "curse" },
		{ k_ai_spell_damage, "damage" },
		{ k_ai_spell_hand_of_death, "hand_of_death" },
		{ k_ai_spell_healing, "healing" },
		{ k_ai_spell_resurrection, "resurrection" },
		{ k_ai_spell_sacrifice, "sacrifice" },
		{ k_ai_spell_summoning, "summoning" },
	};
	int const             k_ai_type_keyword_count = ELEMENTS_OF(k_ai_type_keywords);
}

VA(0x00863ef0, 0xc0)
t_spell_properties::t_spell_properties()
{
	level = 1;
	cost = 0;
	base_power = 0;
	power_increase = 0;
	levels_per_increase = 0;
	summoned_creature = k_creature_none;
	alignment = k_town_life;
	properties = 0;
}

namespace
{
	DATA_AT(0x00ace9f8)
	t_pointer_cache<t_table> g_spell_table("spells");
}

VA(0x00864a70, 0x42)
static t_enum_map<t_spell> const& get_spell_map()
{
	DATA_AT(0x00ace9d0)
	static t_enum_map<t_spell> const map(k_spell_keywords, k_spell_keywords + k_spell_keyword_count,
	                                     k_spell_effect_count, k_spell_none);

	return map;
}

static t_ai_spell_type get_ai_type(std::string const& keyword)
{
	if (keyword.empty())
		return k_ai_spell_none;

	DATA_AT(0x00ace9a8)
	static t_enum_map<t_ai_spell_type> const s_ai_type_map(k_ai_type_keywords,
	                                                       k_ai_type_keywords + k_ai_type_keyword_count,
	                                                       k_ai_spell_type_count, k_ai_spell_none);

	return s_ai_type_map[keyword];
}

VA(0x00864110, 0x95b)
t_spell_properties const& get_properties(t_spell spell)
{
	DATA_AT(0x00ac75d0)
	static t_spell_properties s_properties[k_spell_effect_count];
	DATA_AT(0x00acea00)
	static bool               s_properties_read = false;

	if (!s_properties_read)
	{
		t_property_column const columns[] =
		{
			{ k_column_adventure,         k_spell_property_adventure },
			{ k_column_elementals,        k_spell_property_affects_elementals },
			{ k_column_enemies,           k_spell_property_affects_enemies },
			{ k_column_friends,           k_spell_property_affects_friends },
			{ k_column_mechanical,        k_spell_property_affects_mechanical },
			{ k_column_undead,            k_spell_property_affects_undead },
			{ k_column_blessing,          k_spell_property_blessing },
			{ k_column_cold,              k_spell_property_cold },
			{ k_column_combat,            k_spell_property_combat },
			{ k_column_curse,             k_spell_property_curse },
			{ k_column_damage,            k_spell_property_damage },
			{ k_column_fear,              k_spell_property_fear },
			{ k_column_fire,              k_spell_property_fire },
			{ k_column_healing,           k_spell_property_healing },
			{ k_column_high_priority,     k_spell_property_high_priority },
			{ k_column_line_of_sight,     k_spell_property_line_of_sight },
			{ k_column_mind,              k_spell_property_mind },
			{ k_column_not_dispelled,     k_spell_property_physical },
			{ k_column_resisted,          k_spell_property_resisted },
			{ k_column_resisted_if_enemy, k_spell_property_resisted_if_enemy },
			{ k_column_default,           k_spell_property_single_target },
			{ k_column_summoning,         k_spell_property_summoning },
			{ k_column_bodies,            k_spell_property_targets_bodies },
			{ k_column_teachable,         k_spell_property_teachable },
			{ k_column_ai_defense,        k_spell_property_affects_defense },
			{ k_column_ai_magic,          k_spell_property_affects_magic },
			{ k_column_mass_effect,       k_spell_property_mass_effect },
			{ k_column_ai_offense,        k_spell_property_affects_offense },
		};

		s_properties_read = true;

		t_cached_ptr<t_table> table = g_spell_table.get();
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

			t_spell type = get_spell_map()[keyword];

			if (type < 0)
				continue;
			assert(type >= 0 && type < k_spell_effect_count);

			t_spell_properties& properties = s_properties[type];

			properties.name = (*row)[k_column_name];
			properties.level = atoi((*row)[k_column_level].c_str());
			properties.cost = atoi((*row)[k_column_cost].c_str());
			properties.alignment = get_town_type((*row)[k_column_alignment].c_str());
			properties.base_power = atoi((*row)[k_column_base_power].c_str());
			properties.power_increase = atoi((*row)[k_column_power_increase].c_str());
			properties.levels_per_increase = atoi((*row)[k_column_levels_per_increase].c_str());
			properties.summoned_creature = get_creature((*row)[k_column_summoned_creature].c_str());
			assert(properties.summoned_creature != k_creature_none || (*row)[k_column_summoned_creature].empty());
			properties.properties = 0;
			for (int i = 0; i < ELEMENTS_OF(columns); i++)
			{
				if (!(*row)[columns[i].column].empty())
					properties.properties |= columns[i].property;
			}
			if (properties.base_power > 0)
				properties.properties |= k_spell_property_has_strength;
			properties.help_text = (*row)[k_column_help_text];
			properties.short_name = (*row)[k_column_short_name];
			properties.flavor_text = (*row)[k_column_flavor_text];
			properties.mage_guild_text = (*row)[k_column_mage_guild_text];
			properties.spellbook_text = (*row)[k_column_spellbook_text];
			properties.ai_type = get_ai_type((*row)[k_column_ai_type]);
			properties.ai_value = atoi((*row)[k_column_ai_value].c_str());
		}
	}
	assert(spell >= 0 && spell < k_spell_effect_count);
	return s_properties[spell];
}

VA(0x00864c30, 0x40)
bool spell_is(t_spell spell, int properties, bool all)
{
	if (all)
		return (get_properties(spell).properties & properties) == properties;
	return (get_properties(spell).properties & properties) != 0;
}

VA(0x00864c70, 0x12f)
std::string get_spell_help(t_spell spell)
{
	return get_properties(spell).help_text;
}

VA(0x00864da0, 0x11)
t_town_type get_spell_alignment(t_spell spell)
{
	return get_properties(spell).alignment;
}

VA(0x00864dc0, 0x11)
int get_spell_level(t_spell spell)
{
	return get_properties(spell).level;
}

VA(0x00864de0, 0x11)
int get_spell_cost(t_spell spell)
{
	return get_properties(spell).cost;
}

VA(0x00864e00, 0x67)
std::string get_spell_keyword(t_spell spell)
{
	return get_spell_map()[spell];
}

// Dead in retail (never called).
t_spell get_spell(std::string keyword)
{
	return get_spell_map()[keyword];
}

VA(0x00864e70, 0x12c)
std::string get_spell_name(t_spell spell)
{
	return get_properties(spell).name;
}

VA(0x00864fa0, 0x12f)
std::string get_short_spell_name(t_spell spell)
{
	return get_properties(spell).short_name;
}

VA(0x008650d0, 0x12f)
std::string get_spell_flavor_text(t_spell spell)
{
	return get_properties(spell).flavor_text;
}

VA(0x00865200, 0x9e)
int get_basic_spell_power(t_spell spell, int level, int percentage)
{
	t_spell_properties const& properties = get_properties(spell);
	int                       result;

	if (properties.power_increase != 0 && properties.levels_per_increase != 0)
		result = (level * properties.power_increase + properties.base_power * properties.levels_per_increase)
		         * percentage / (properties.levels_per_increase * 100);
	else
		result = properties.base_power * percentage / 100;

	// The power of a summoning is the experience that the creatures are worth.
	if (is_summoning(spell) && properties.summoned_creature != k_creature_none)
	{
		result /= get_traits(properties.summoned_creature).experience;
		if (result < 1)
			result = 1;
	}
	return result;
}

VA(0x008652a0, 0x12f)
std::string get_mage_guild_text(t_spell spell)
{
	return get_properties(spell).mage_guild_text;
}

VA(0x008653d0, 0x12f)
std::string get_spellbook_text(t_spell spell)
{
	return get_properties(spell).spellbook_text;
}

VA(0x00865500, 0x11)
t_creature_type get_summoned_creature(t_spell spell)
{
	return get_properties(spell).summoned_creature;
}

// How many spells of a level the guild of a town gets:
//
//      level                               1  2  3  4  5
//      of the alignment of the town        3  3  2  2  1
//      of each of the two neighboring ones 2  2  2  1  1
VA(0x00865520, 0x1a)
int get_mage_guild_spell_count(int level, bool is_neighbor)
{
	DATA_AT(0x009951d0)
	static int const k_counts[2][k_spell_level_count] = { { 3, 3, 2, 2, 1 }, { 2, 2, 2, 1, 1 } };

	assert(level >= 1 && level <= 5);
	return k_counts[is_neighbor][level - 1];
}

VA(0x00865540, 0x14)
t_ai_spell_type get_ai_spell_type(t_spell spell)
{
	return get_properties(spell).ai_type;
}

VA(0x00865560, 0x14)
int get_ai_spell_value(t_spell spell)
{
	return get_properties(spell).ai_value;
}

VA(0x00865580, 0x5a)
t_spell translate_spell(t_spell spell)
{
	DATA_AT(0x00ac72e0)
	static t_spell s_translations[k_spell_count];
	DATA_AT(0x00acea01)
	static bool    s_translations_ready = false;

	if (!s_translations_ready)
	{
		for (t_spell i = t_spell(0); i < k_spell_count; enum_incr(i))
			s_translations[i] = i;
		s_translations[k_spell_immortality] = k_spell_guardian_angel;
		s_translations[k_spell_luck] = k_spell_fortune;
		s_translations[k_spell_morale] = k_spell_spiritual_fervor;
		s_translations_ready = true;
	}
	return s_translations[spell];
}
