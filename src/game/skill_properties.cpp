#include "precompiled.h"

#include "skill_properties.h"

#include <algorithm>
#include <assert.h>

#include "bitmap_group_cache.h"
#include "elements_of.h"
#include "enum_map.h"
#include "enum_operators.h"
#include "external_string.h"
#include "pointer_cache.h"
#include "string_pair.h"
#include "table.h"

namespace
{
	// The columns of the table of the skills.
	enum t_skill_column
	{
		k_column_keyword,
		k_column_name,
		k_column_help_text
	};

	int const k_secondary_skill_count = 3; // of each primary skill

	// The columns of the tables in set_requirements().
	enum t_skill_family_column
	{
		k_family_primary,
		k_family_secondary // k_secondary_skill_count of them
	};

	// A skill at one mastery.
	struct t_skill_properties
	{
		std::string          keyword; // as in the table of the skills: "tactics_basic"
		std::string          name;
		std::string          help_text;
		std::vector<t_skill> requirements;
	}; // SIZE(t_skill_properties, 0x40)

	struct t_sort_properties
	{
		bool operator()(t_skill_properties const& left, t_skill_properties const& right) const
		{
			return string_insensitive_compare(left.keyword, right.keyword) < 0;
		}
	};

	struct t_find_properties
	{
		bool operator()(t_skill_properties const& properties, std::string const& keyword) const
		{
			return string_insensitive_compare(properties.keyword, keyword) < 0;
		}
	};

	DATA_AT(0x00994500)
	t_char_ptr_pair const k_skill_keywords[] = {
		{ k_skill_tactics, "tactics" },
		{ k_skill_toughness, "toughness" },
		{ k_skill_scouting, "scouting" },
		{ k_skill_nobility, "nobility" },
		{ k_skill_life, "life" },
		{ k_skill_order, "order" },
		{ k_skill_death, "death" },
		{ k_skill_chaos, "chaos" },
		{ k_skill_nature, "nature" },
		{ k_skill_offense, "offense" },
		{ k_skill_defense, "defense" },
		{ k_skill_leadership, "leadership" },
		{ k_skill_combat, "combat" },
		{ k_skill_archery, "archery" },
		{ k_skill_resistance, "resistance" },
		{ k_skill_pathfinding, "pathfinding" },
		{ k_skill_seamanship, "seamanship" },
		{ k_skill_stealth, "stealth" },
		{ k_skill_estates, "estates" },
		{ k_skill_mining, "mining" },
		{ k_skill_diplomacy, "diplomacy" },
		{ k_skill_healing, "healing" },
		{ k_skill_spirit, "spirit" },
		{ k_skill_resurrection, "resurrection" },
		{ k_skill_enchantment, "enchantment" },
		{ k_skill_mind, "mind" },
		{ k_skill_charm, "charm" },
		{ k_skill_black, "black" },
		{ k_skill_demonology, "demonology" },
		{ k_skill_necromancy, "necromancy" },
		{ k_skill_conjuration, "conjuration" },
		{ k_skill_pyromancy, "pyromancy" },
		{ k_skill_sorcery, "sorcery" },
		{ k_skill_herbalism, "herbalism" },
		{ k_skill_meditation, "meditation" },
		{ k_skill_summoning, "summoning" },
	};
	int const             k_skill_keyword_count = ELEMENTS_OF(k_skill_keywords);

	DATA_AT(0x00994620)
	t_char_ptr_pair const k_mastery_keywords[] = {
		{ k_mastery_basic, "basic" },
		{ k_mastery_advanced, "advanced" },
		{ k_mastery_expert, "expert" },
		{ k_mastery_master, "master" },
		{ k_mastery_grandmaster, "grandmaster" },
	};
	int const             k_mastery_keyword_count = ELEMENTS_OF(k_mastery_keywords);

	// The mastery of another skill that a hero must have for each mastery of a skill.
	//
	// B is basic, A advanced, E expert, M master and G grandmaster:
	//
	//      mastery of ...             B  A  E  M  G     needs this mastery of ...
	//      a secondary skill of might B  B  A  A  E     its primary skill
	//      Stealth                    B  A  E  M  G     Scouting
	//      a school of magic          -  B  A  E  G     its first secondary skill
	//                                 -  -  B  E  G     and its second one
	//      its first secondary skill  B  A  E  M  M     the school
	//      its second one             A  E  E  M  M     the school
	//      its third one              B  B  A  A  E     the school
	//      Tactics                    -  -  B  A  E     Offense and Defense
	//      Scouting                   -  -  B  A  M     Pathfinding
	//      Nobility                   -  -  B  A  E     Estates and Mining
	//
	// The last three rows stand in set_requirements(), with the order of the secondary skills.
	DATA_AT(0x00994648)
	t_skill_mastery const k_secondary_masteries[k_skill_mastery_count] =
		{ k_mastery_basic, k_mastery_basic, k_mastery_advanced, k_mastery_advanced, k_mastery_expert };
	DATA_AT(0x0099465c)
	t_skill_mastery const k_stealth_masteries[k_skill_mastery_count] =
		{ k_mastery_basic, k_mastery_advanced, k_mastery_expert, k_mastery_master, k_mastery_grandmaster };

	// Magic: the first two secondary skills are also required for the higher
	// masteries of their primary skill.
	int const k_required_magic_count = 2;
	// Retail bug: nine skill texts say that Master is enough for a Grandmaster of the school, and
	// four that Advanced of the second skill is enough for a Master. That of Expert Pathfinding is
	// one mastery too low for Grandmaster Scouting, too, and that of Master Combat one too high
	// for Grandmaster Melee.
	DATA_AT(0x00994670)
	t_skill_mastery const k_primary_magic_masteries[k_required_magic_count][k_skill_mastery_count] = {
		{ k_mastery_none, k_mastery_basic, k_mastery_advanced, k_mastery_expert, k_mastery_grandmaster },
		{ k_mastery_none, k_mastery_none, k_mastery_basic, k_mastery_expert, k_mastery_grandmaster },
	};
	DATA_AT(0x00994698)
	t_skill_mastery const k_secondary_magic_masteries[k_required_magic_count][k_skill_mastery_count] = {
		{ k_mastery_basic, k_mastery_advanced, k_mastery_expert, k_mastery_master, k_mastery_master },
		{ k_mastery_advanced, k_mastery_expert, k_mastery_expert, k_mastery_master, k_mastery_master },
	};

	// What a hero pays to surrender, in percent; the first number is for a hero without the skill.
	DATA_AT(0x009946c0)
	int const k_charm_surrender_percentages[k_skill_mastery_count + 1] = { 100, 90, 80, 75, 70, 65 };
	DATA_AT(0x009946d8)
	int const k_diplomacy_surrender_percentages[k_skill_mastery_count + 1] = { 100, 80, 70, 60, 55, 50 };

	DATA_AT(0x00ac6fb0)
	t_enum_map<t_skill_type> k_skill_type_keywords(k_skill_keywords, k_skill_keywords + k_skill_keyword_count,
	                                                  k_skill_type_count, k_skill_none);
	DATA_AT(0x00ac6f88)
	t_enum_map<t_skill_mastery> k_skill_mastery_keywords(k_mastery_keywords, k_mastery_keywords + k_mastery_keyword_count,
	                                                       k_skill_mastery_count, k_mastery_none);
	DATA_AT(0x00ac4288)
	t_skill_properties k_skill_properties[k_skill_type_count][k_skill_mastery_count];

	DATA_AT(0x00ac4280)
	t_pointer_cache<t_table> g_skill_table("skills");

	DATA_AT(0x00ac4238)
	t_bitmap_group_cache g_skill_82_image_caches[k_primary_skill_count] =
	{
		t_bitmap_group_cache("icons.skills.tactics.82"),
		t_bitmap_group_cache("icons.skills.combat.82"),
		t_bitmap_group_cache("icons.skills.scouting.82"),
		t_bitmap_group_cache("icons.skills.nobility.82"),
		t_bitmap_group_cache("icons.skills.life.82"),
		t_bitmap_group_cache("icons.skills.order.82"),
		t_bitmap_group_cache("icons.skills.death.82"),
		t_bitmap_group_cache("icons.skills.chaos.82"),
		t_bitmap_group_cache("icons.skills.nature.82"),
	};
	DATA_AT(0x00ac41f0)
	t_bitmap_group_cache g_skill_52_image_caches[k_primary_skill_count] =
	{
		t_bitmap_group_cache("icons.skills.tactics.52"),
		t_bitmap_group_cache("icons.skills.combat.52"),
		t_bitmap_group_cache("icons.skills.scouting.52"),
		t_bitmap_group_cache("icons.skills.nobility.52"),
		t_bitmap_group_cache("icons.skills.life.52"),
		t_bitmap_group_cache("icons.skills.order.52"),
		t_bitmap_group_cache("icons.skills.death.52"),
		t_bitmap_group_cache("icons.skills.chaos.52"),
		t_bitmap_group_cache("icons.skills.nature.52"),
	};
	DATA_AT(0x00ac41a8)
	t_bitmap_group_cache g_skill_27_image_caches[k_primary_skill_count] =
	{
		t_bitmap_group_cache("icons.skills.tactics.27"),
		t_bitmap_group_cache("icons.skills.combat.27"),
		t_bitmap_group_cache("icons.skills.scouting.27"),
		t_bitmap_group_cache("icons.skills.nobility.27"),
		t_bitmap_group_cache("icons.skills.life.27"),
		t_bitmap_group_cache("icons.skills.order.27"),
		t_bitmap_group_cache("icons.skills.death.27"),
		t_bitmap_group_cache("icons.skills.chaos.27"),
		t_bitmap_group_cache("icons.skills.nature.27"),
	};

	DATA_AT(0x00ac4118)
	t_skill_type k_primary_skill[k_skill_type_count];
	DATA_AT(0x00ac40f4)
	bool         k_is_magic_skill[k_skill_type_count];
	DATA_AT(0x00ac4064)
	t_town_type  k_skill_alignments[k_skill_type_count];
}

// The skill needs these masteries of the required one.
VA(0x008533e0, 0x206)
static void set_requirements(t_skill_type skill, t_skill_type required, t_skill_mastery const* masteries)
{
	t_skill requirement;

	requirement.type = required;
	for (int i = 0; i < k_skill_mastery_count; i++)
	{
		if (masteries[i] == k_mastery_none)
			continue;
		requirement.mastery = masteries[i];
		k_skill_properties[skill][i].requirements.push_back(requirement);
	}
}

static void set_secular_requirements(t_skill_type primary, t_skill_type const* secondary)
{
	k_primary_skill[primary] = primary;
	k_is_magic_skill[primary] = false;
	k_skill_alignments[primary] = k_town_might;
	for (int i = 0; i < k_secondary_skill_count; i++)
	{
		k_primary_skill[secondary[i]] = primary;
		k_is_magic_skill[secondary[i]] = false;
		k_skill_alignments[secondary[i]] = k_town_might;
		set_requirements(secondary[i], primary, k_secondary_masteries);
	}
}

static void set_magic_requirements(t_skill_type primary, t_skill_type const* secondary)
{
	int i;

	k_primary_skill[primary] = primary;
	k_is_magic_skill[primary] = true;
	for (i = 0; i < k_secondary_skill_count; i++)
	{
		k_primary_skill[secondary[i]] = primary;
		k_is_magic_skill[secondary[i]] = true;
		k_skill_alignments[secondary[i]] = k_skill_alignments[primary];
	}
	for (i = 0; i < k_required_magic_count; i++)
	{
		set_requirements(primary, secondary[i], k_primary_magic_masteries[i]);
		set_requirements(secondary[i], primary, k_secondary_magic_masteries[i]);
	}
	set_requirements(secondary[2], primary, k_secondary_masteries);
}

VA(0x00853f00, 0x415)
static void set_requirements()
{
	// Each primary skill with its secondary skills.
	t_skill_type const k_secular_skills[][k_family_secondary + k_secondary_skill_count] = {
		{ k_skill_tactics, k_skill_offense, k_skill_defense, k_skill_leadership },
		{ k_skill_toughness, k_skill_combat, k_skill_archery, k_skill_resistance },
		{ k_skill_scouting, k_skill_pathfinding, k_skill_seamanship, k_skill_stealth },
		{ k_skill_nobility, k_skill_estates, k_skill_mining, k_skill_diplomacy },
	};
	t_skill_type const k_magic_skills[][k_family_secondary + k_secondary_skill_count] = {
		{ k_skill_life, k_skill_healing, k_skill_spirit, k_skill_resurrection },
		{ k_skill_order, k_skill_enchantment, k_skill_mind, k_skill_charm },
		{ k_skill_death, k_skill_black, k_skill_demonology, k_skill_necromancy },
		{ k_skill_chaos, k_skill_conjuration, k_skill_pyromancy, k_skill_sorcery },
		{ k_skill_nature, k_skill_herbalism, k_skill_meditation, k_skill_summoning },
	};
	int                i;

	for (i = 0; i < ELEMENTS_OF(k_secular_skills); i++)
		set_secular_requirements(k_secular_skills[i][k_family_primary], k_secular_skills[i] + k_family_secondary);
	for (i = 0; i < ELEMENTS_OF(k_magic_skills); i++)
		set_magic_requirements(k_magic_skills[i][k_family_primary], k_magic_skills[i] + k_family_secondary);

	// Stealth alone needs the same mastery of its primary skill.
	for (t_skill_mastery mastery = k_mastery_basic; mastery <= k_mastery_grandmaster; mastery = t_skill_mastery(mastery + 1))
		k_skill_properties[k_skill_stealth][mastery].requirements.clear();
	set_requirements(k_skill_stealth, k_skill_scouting, k_stealth_masteries);

	t_skill_mastery const k_masteries[] =
		{ k_mastery_none, k_mastery_none, k_mastery_basic, k_mastery_advanced, k_mastery_expert };
	t_skill_mastery const k_pathfinding_masteries[] =
		{ k_mastery_none, k_mastery_none, k_mastery_basic, k_mastery_advanced, k_mastery_master };

	set_requirements(k_skill_tactics, k_skill_offense, k_masteries);
	set_requirements(k_skill_tactics, k_skill_defense, k_masteries);
	set_requirements(k_skill_scouting, k_skill_pathfinding, k_pathfinding_masteries);
	set_requirements(k_skill_nobility, k_skill_estates, k_masteries);
	set_requirements(k_skill_nobility, k_skill_mining, k_masteries);
}

// Finds the row of each skill at each mastery in the sorted rows.
VA(0x00853850, 0x30f)
static void set_properties(std::vector<t_skill_properties>& properties)
{
	std::string mastery_keywords[k_skill_mastery_count];
	std::string skill_keyword;
	std::string keyword;
	int         i;

	for (i = 0; i < ELEMENTS_OF(k_mastery_keywords); i++)
		mastery_keywords[k_mastery_keywords[i].value] = k_mastery_keywords[i].name;
	for (t_skill_type type = t_skill_type(0); type < k_skill_type_count; enum_incr(type))
	{
		skill_keyword = k_skill_type_keywords[type];
		for (i = 0; i < k_skill_mastery_count; i++)
		{
			keyword = skill_keyword + "_" + mastery_keywords[i];
			k_skill_properties[type][i].keyword = keyword;

			std::vector<t_skill_properties>::iterator place =
				std::lower_bound(properties.begin(), properties.end(), keyword, t_find_properties());

			if (place == properties.end())
				continue;
			if (string_insensitive_compare(keyword, place->keyword) != 0)
				continue;
			k_skill_properties[type][i] = *place;
		}
	}
}

VA(0x008535f0, 0x25f)
static void read_table()
{
	t_cached_ptr<t_table>           table = g_skill_table.get();
	t_table::iterator               row = table->begin();
	std::vector<t_skill_properties> list;
	t_skill_properties              properties;

	row++; // without effect: the loop reads the headings too, and set_properties finds no skill for them
	for (row = table->begin(); row != table->end(); row++)
	{
		bool is_empty = (*row)[k_column_keyword].empty();

		if (is_empty)
			continue;
		properties.keyword = (*row)[k_column_keyword];
		properties.name = (*row)[k_column_name];
		properties.help_text = (*row)[k_column_help_text];
		list.push_back(properties);
	}
	std::sort(list.begin(), list.end(), t_sort_properties());
	set_properties(list);
}

static void read_data()
{
	DATA_AT(0x00ac6fd4)
	static bool s_data_read = false;

	if (s_data_read)
		return;
	s_data_read = true;
	read_table();
	k_skill_alignments[k_skill_life] = k_town_life;
	k_skill_alignments[k_skill_order] = k_town_order;
	k_skill_alignments[k_skill_death] = k_town_death;
	k_skill_alignments[k_skill_chaos] = k_town_chaos;
	k_skill_alignments[k_skill_nature] = k_town_nature;
	set_requirements();
}

// Dead in retail (never called).
t_town_type get_skill_alignment(t_skill_type skill)
{
	read_data();
	return k_skill_alignments[skill];
}

VA(0x00853b60, 0x39d)
t_skill_type get_primary_skill(t_skill_type skill)
{
	read_data();
	return k_primary_skill[skill];
}

// Dead in retail (never called).
std::string get_keyword(t_skill const& skill)
{
	read_data();
	return k_skill_properties[skill.type][skill.mastery].keyword;
}

VA(0x00854320, 0x13a)
t_skill_type get_skill_type(std::string const& keyword)
{
	return k_skill_type_keywords[keyword];
}

VA(0x00854460, 0x23)
std::string get_keyword(t_skill_type skill)
{
	return k_skill_type_keywords[skill];
}

VA(0x00854490, 0x23)
std::string get_mastery_keyword(t_skill_mastery mastery)
{
	return k_skill_mastery_keywords[mastery];
}

VA(0x008544c0, 0x2fd)
std::string get_name(t_skill const& skill)
{
	read_data();
	return k_skill_properties[skill.type][skill.mastery].name;
}

VA(0x008547c0, 0xe17)
std::string get_name(t_skill_type skill)
{
	assert(skill >= 0 && skill < k_skill_type_count);

	DATA_AT(0x00ac3d90)
	static t_external_string const k_names[k_skill_type_count] =
	{
		t_external_string("Tactics.skill"),
		t_external_string("Toughness.skill"),
		t_external_string("Scouting.skill"),
		t_external_string("Nobility.skill"),
		t_external_string("Life_Magic.skill"),
		t_external_string("Order_Magic.skill"),
		t_external_string("Death_Magic.skill"),
		t_external_string("Chaos_Magic.skill"),
		t_external_string("Nature_Magic.skill"),
		t_external_string("Offense.skill"),
		t_external_string("Defense.skill"),
		t_external_string("Leadership.skill"),
		t_external_string("Combat.skill"),
		t_external_string("Archery.skill"),
		t_external_string("Magic_Resistance.skill"),
		t_external_string("Pathfinding.skill"),
		t_external_string("Seamanship.skill"),
		t_external_string("Stealth.skill"),
		t_external_string("Estates.skill"),
		t_external_string("Mining.skill"),
		t_external_string("Diplomacy.skill"),
		t_external_string("Healing.skill"),
		t_external_string("Spirituality.skill"),
		t_external_string("Resurrection.skill"),
		t_external_string("Enchantment.skill"),
		t_external_string("Wizardry.skill"),
		t_external_string("Charm.skill"),
		t_external_string("Occultism.skill"),
		t_external_string("Demonology.skill"),
		t_external_string("Necromancy.skill"),
		t_external_string("Conjuration.skill"),
		t_external_string("Pyromancy.skill"),
		t_external_string("Sorcery.skill"),
		t_external_string("Herbalism.skill"),
		t_external_string("Meditation.skill"),
		t_external_string("Summoning.skill"),
	};

	return k_names[skill].get();
}

VA(0x00855600, 0x2fd)
std::string get_help_text(t_skill const& skill)
{
	read_data();
	return k_skill_properties[skill.type][skill.mastery].help_text;
}

VA(0x00855900, 0xeb)
t_cached_ptr<t_bitmap_group> get_skill_icons(t_skill_type skill, int size)
{
	read_data();
	skill = get_primary_skill(skill);
	if (size < 52)
		return g_skill_27_image_caches[skill].get();
	if (size < 82)
		return g_skill_52_image_caches[skill].get();
	return g_skill_82_image_caches[skill].get();
}

VA(0x008559f0, 0x393)
std::vector<t_skill> const& get_requirements(t_skill const& skill)
{
	read_data();
	return k_skill_properties[skill.type][skill.mastery].requirements;
}

VA(0x00855d90, 0x39b)
bool is_magic_skill(t_skill_type skill)
{
	read_data();
	return k_is_magic_skill[skill];
}

VA(0x00856130, 0x38f)
bool is_primary_skill(t_skill_type skill)
{
	return get_primary_skill(skill) == skill;
}

VA(0x008564c0, 0xc)
int get_charm_surrender_percentage(t_skill_mastery mastery)
{
	return k_charm_surrender_percentages[mastery + 1];
}

VA(0x008564d0, 0xc)
int get_diplomacy_surrender_percentage(t_skill_mastery mastery)
{
	return k_diplomacy_surrender_percentages[mastery + 1];
}
