#include "precompiled.h"

#include "hero_class_properties.h"

#include <algorithm>
#include <stdlib.h>
#include <string.h>

#include "alignment_relationship.h"
#include "elements_of.h"
#include "enum_map.h"
#include "enum_operators.h"
#include "external_string.h"
#include "pointer_cache.h"
#include "skill_properties.h"
#include "table.h"

namespace
{
	// The columns of the table of the weights.
	enum t_skill_weight_column
	{
		k_column_class,
		k_column_skills // one for each skill, with its keyword in the first row
	};

	int const k_max_class_skills = 5;
	int const k_max_default_level = 40;

	struct t_class_data
	{
		t_hero_class hero_class;
		char const*  keyword;
		t_town_type  alignment;
		t_skill_type skills[k_max_class_skills]; // up to k_skill_none
	};

	struct t_class_properties
	{
		t_class_properties()
		{
		}
		t_class_properties(t_class_data const& data);

		t_town_type          alignment;
		char const*          keyword;
		std::vector<t_skill> skills;
		std::string          name;
		std::string          description;
	}; // SIZE(t_class_properties, 0x38)

	class t_hero_class_keyword_list : public std::vector<t_char_ptr_pair>
	{
	public:
		t_hero_class_keyword_list();
	};

	class t_skill_weight_table
	{
	public:
		t_skill_weight_table();

		int get_weight(t_hero_class hero_class, t_skill_type skill) const
		{
			return m_weights[hero_class][skill];
		}

	private:
		int m_weights[k_hero_class_count][k_skill_type_count];
	};

	// The first eleven are the classes of the towns, and a hero of one of them starts with the
	// skills beside it. Each pair of primary skills makes one of the others (toughness is Combat on
	// the screen):
	//
	//                toughness  scouting       nobility        life
	//     tactics    general    field_marshal  lord_commander  crusader
	//     toughness             ranger         warlord         paladin
	//     scouting                             guildmaster     prophet
	//     nobility                                             cardinal
	//
	//                order        death        chaos         nature
	//     tactics    illusionist  reaver       pyromancer    warden
	//     toughness  battle_mage  assassin     fireguard     green_knight
	//     scouting   seer         ninja        fire_diviner  bard
	//     nobility   wizard_king  dark_lord    witch_king    beast_lord
	//     life       monk         dark_priest  heretic       summoner
	//     order                   shadow_mage  wizard        enchanter
	//     death                                lich          demonologist
	//     chaos                                              warlock
	//
	// The archmage has all of the last five.
	DATA_AT(0x00989440)
	t_class_data const k_class_data[] =
	{
		{ k_hero_class_knight, "knight", k_town_life, { k_skill_tactics, k_skill_defense, k_skill_none } },
		{ k_hero_class_priest, "priest", k_town_life, { k_skill_life, k_skill_healing, k_skill_none } },
		{ k_hero_class_lord, "lord", k_town_order, { k_skill_nobility, k_skill_estates, k_skill_none } },
		{ k_hero_class_mage, "mage", k_town_order, { k_skill_order, k_skill_enchantment, k_skill_none } },
		{ k_hero_class_death_knight, "death_knight", k_town_death, { k_skill_tactics, k_skill_offense, k_skill_none } },
		{ k_hero_class_necromancer, "necromancer", k_town_death, { k_skill_death, k_skill_black, k_skill_none } },
		{ k_hero_class_thief, "thief", k_town_chaos, { k_skill_scouting, k_skill_stealth, k_skill_none } },
		{ k_hero_class_sorcerer, "sorcerer", k_town_chaos, { k_skill_chaos, k_skill_conjuration, k_skill_none } },
		{ k_hero_class_archer, "archer", k_town_nature, { k_skill_toughness, k_skill_archery, k_skill_none } },
		{ k_hero_class_druid, "druid", k_town_nature, { k_skill_nature, k_skill_herbalism, k_skill_none } },
		{ k_hero_class_barbarian, "barbarian", k_town_might, { k_skill_toughness, k_skill_combat, k_skill_resistance, k_skill_none } },
		{ k_hero_class_general, "general", k_town_neutral, { k_skill_tactics, k_skill_toughness, k_skill_none } },
		{ k_hero_class_field_marshal, "field_marshal", k_town_neutral, { k_skill_tactics, k_skill_scouting, k_skill_none } },
		{ k_hero_class_lord_commander, "lord_commander", k_town_neutral, { k_skill_tactics, k_skill_nobility, k_skill_none } },
		{ k_hero_class_crusader, "crusader", k_town_life, { k_skill_tactics, k_skill_life, k_skill_none } },
		{ k_hero_class_illusionist, "illusionist", k_town_order, { k_skill_tactics, k_skill_order, k_skill_none } },
		{ k_hero_class_reaver, "reaver", k_town_death, { k_skill_tactics, k_skill_death, k_skill_none } },
		{ k_hero_class_pyromancer, "pyromancer", k_town_chaos, { k_skill_tactics, k_skill_chaos, k_skill_none } },
		{ k_hero_class_warden, "warden", k_town_nature, { k_skill_tactics, k_skill_nature, k_skill_none } },
		{ k_hero_class_ranger, "ranger", k_town_neutral, { k_skill_toughness, k_skill_scouting, k_skill_none } },
		{ k_hero_class_warlord, "warlord", k_town_neutral, { k_skill_toughness, k_skill_nobility, k_skill_none } },
		{ k_hero_class_paladin, "paladin", k_town_life, { k_skill_toughness, k_skill_life, k_skill_none } },
		{ k_hero_class_battle_mage, "battle_mage", k_town_order, { k_skill_toughness, k_skill_order, k_skill_none } },
		{ k_hero_class_assassin, "assassin", k_town_death, { k_skill_toughness, k_skill_death, k_skill_none } },
		{ k_hero_class_fireguard, "fireguard", k_town_chaos, { k_skill_toughness, k_skill_chaos, k_skill_none } },
		{ k_hero_class_green_knight, "green_knight", k_town_nature, { k_skill_toughness, k_skill_nature, k_skill_none } },
		{ k_hero_class_guildmaster, "guildmaster", k_town_neutral, { k_skill_scouting, k_skill_nobility, k_skill_none } },
		{ k_hero_class_prophet, "prophet", k_town_life, { k_skill_scouting, k_skill_life, k_skill_none } },
		{ k_hero_class_seer, "seer", k_town_order, { k_skill_scouting, k_skill_order, k_skill_none } },
		{ k_hero_class_ninja, "ninja", k_town_death, { k_skill_scouting, k_skill_death, k_skill_none } },
		{ k_hero_class_fire_diviner, "fire_diviner", k_town_chaos, { k_skill_scouting, k_skill_chaos, k_skill_none } },
		{ k_hero_class_bard, "bard", k_town_nature, { k_skill_scouting, k_skill_nature, k_skill_none } },
		{ k_hero_class_cardinal, "cardinal", k_town_life, { k_skill_nobility, k_skill_life, k_skill_none } },
		{ k_hero_class_wizard_king, "wizard_king", k_town_order, { k_skill_nobility, k_skill_order, k_skill_none } },
		{ k_hero_class_dark_lord, "dark_lord", k_town_death, { k_skill_nobility, k_skill_death, k_skill_none } },
		{ k_hero_class_witch_king, "witch_king", k_town_chaos, { k_skill_nobility, k_skill_chaos, k_skill_none } },
		{ k_hero_class_beast_lord, "beast_lord", k_town_nature, { k_skill_nobility, k_skill_nature, k_skill_none } },
		{ k_hero_class_monk, "monk", k_town_life, { k_skill_life, k_skill_order, k_skill_none } },
		{ k_hero_class_dark_priest, "dark_priest", k_town_death, { k_skill_life, k_skill_death, k_skill_none } },
		{ k_hero_class_heretic, "heretic", k_town_chaos, { k_skill_life, k_skill_chaos, k_skill_none } },
		{ k_hero_class_summoner, "summoner", k_town_nature, { k_skill_life, k_skill_nature, k_skill_none } },
		{ k_hero_class_shadow_mage, "shadow_mage", k_town_death, { k_skill_order, k_skill_death, k_skill_none } },
		{ k_hero_class_wizard, "wizard", k_town_order, { k_skill_order, k_skill_chaos, k_skill_none } },
		{ k_hero_class_enchanter, "enchanter", k_town_order, { k_skill_order, k_skill_nature, k_skill_none } },
		{ k_hero_class_lich, "lich", k_town_chaos, { k_skill_death, k_skill_chaos, k_skill_none } },
		{ k_hero_class_demonologist, "demonologist", k_town_death, { k_skill_death, k_skill_nature, k_skill_none } },
		{ k_hero_class_warlock, "warlock", k_town_chaos, { k_skill_chaos, k_skill_nature, k_skill_none } },
		{ k_hero_class_archmage, "archmage", k_town_neutral, { k_skill_life, k_skill_order, k_skill_death, k_skill_chaos, k_skill_nature } },
	};

	// What the levels of a class with that many primary skills are worth less.
	//
	//     primary skills    1                   2           3  4  5
	//     penalty           0                   1           3  3  3
	//     classes           the first eleven    the pairs         archmage
	//
	// A skill counts for the primary skill that it belongs to, with 1 for basic to 5 for
	// grandmaster. With 4 levels in the family of tactics and 3 in that of life a knight has 4, a
	// priest 3 and a crusader 4 + 3 - 1 = 6, which is the most.
	DATA_AT(0x00989a40)
	int const k_skill_count_penalty[k_max_class_skills] = { 0, 1, 3, 3, 3 };

	// The druid is in the list twice.
	DATA_AT(0x00989a54)
	t_hero_class const k_spellcasters[] =
	{
		k_hero_class_priest,
		k_hero_class_mage,
		k_hero_class_necromancer,
		k_hero_class_sorcerer,
		k_hero_class_druid,
		k_hero_class_prophet,
		k_hero_class_cardinal,
		k_hero_class_monk,
		k_hero_class_illusionist,
		k_hero_class_battle_mage,
		k_hero_class_seer,
		k_hero_class_wizard_king,
		k_hero_class_wizard,
		k_hero_class_enchanter,
		k_hero_class_dark_priest,
		k_hero_class_shadow_mage,
		k_hero_class_demonologist,
		k_hero_class_pyromancer,
		k_hero_class_fire_diviner,
		k_hero_class_witch_king,
		k_hero_class_heretic,
		k_hero_class_lich,
		k_hero_class_warlock,
		k_hero_class_summoner,
		k_hero_class_druid,
		k_hero_class_archmage
	};

	DATA_AT(0x00989abc)
	char const* const k_sex_keyword[2] = { "female", "male" };

	DATA_AT(0x00989ac4)
	char const* const k_magic_keyword[2] = { "might", "magic" };
}

namespace
{
	// Dead in retail (never used).
	DATA_AT(0x00abd4d8)
	char const* k_class_name[k_hero_class_count];

	DATA_AT(0x00abca58)
	t_class_properties k_class_properties[k_hero_class_count];
}

VA(0x007369f0, 0x2b8)
t_class_properties::t_class_properties(t_class_data const& data)
	: name(t_external_string(data.keyword)), description(t_external_string(std::string("description_") + data.keyword))
{
	t_skill skill;

	alignment = data.alignment;
	keyword = data.keyword;
	for (unsigned int i = 0; i < ELEMENTS_OF(data.skills); i++)
	{
		if (data.skills[i] == k_skill_none)
			break;
		skill.type = data.skills[i];
		skill.mastery = k_mastery_basic;
		skills.push_back(skill);
	}
}

VA(0x00736cb0, 0x243)
t_hero_class_keyword_list::t_hero_class_keyword_list()
{
	t_char_ptr_pair pair;

	reserve(k_hero_class_count);
	for (unsigned int i = 0; i < ELEMENTS_OF(k_class_data); i++)
	{
		pair.value = k_class_data[i].hero_class;
		pair.name = k_class_data[i].keyword;
		push_back(pair);
	}
}

static t_hero_class_keyword_list const& get_keyword_list()
{
	DATA_AT(0x00abca40)
	static t_hero_class_keyword_list s_keywords;

	return s_keywords;
}

VA(0x00737010, 0xa6)
static t_enum_map<t_hero_class> const& get_map()
{
	DATA_AT(0x00abca18)
	static t_enum_map<t_hero_class> s_map(
		get_keyword_list().begin(), get_keyword_list().end(), k_hero_class_count, k_hero_class_none);

	return s_map;
}

VA(0x00736f00, 0x102)
t_hero_class get_hero_class(std::string const& keyword)
{
	return get_map()[keyword];
}

VA(0x007370e0, 0x2fd)
t_skill_weight_table::t_skill_weight_table()
{
	t_pointer_cache<t_table>  cache("skill_weights");
	t_cached_ptr<t_table>     table = cache.get();
	std::vector<t_skill_type> columns;
	t_table::iterator         row = table->begin();
	t_skill_type              skill;
	unsigned int              i;

	memset(m_weights, 0, sizeof(m_weights));
	assert(row->size() > k_column_skills);
	columns.reserve(row->size() - k_column_skills);
	for (i = k_column_skills; i < row->size(); i++)
	{
		skill = get_skill_type((*row)[i]);
		columns.push_back(skill);
	}
	for (row++; row != table->end(); row++)
	{
		t_hero_class hero_class = get_hero_class((*row)[k_column_class]);

		if (hero_class == k_hero_class_none)
			continue;
		for (i = k_column_skills; i < row->size() && i < columns.size() + k_column_skills; i++)
		{
			skill = columns[i - k_column_skills];
			if (skill == k_skill_none)
				continue;
			m_weights[hero_class][columns[i - k_column_skills]] = atoi((*row)[i].c_str());
		}
	}
}

VA(0x007374d0, 0x23c)
static void set_data()
{
	DATA_AT(0x00abd598)
	static bool s_data_set = false;

	if (s_data_set)
		return;
	s_data_set = true;
	for (unsigned int i = 0; i < ELEMENTS_OF(k_class_data); i++)
	{
		t_class_data const& data = k_class_data[i];

		k_class_properties[data.hero_class] = data;
	}
}

VA(0x007373e0, 0xf0)
void get_hero_hiring_cost(t_town_type alignment, int* const costs)
{
	t_hero_class i;

	set_data();
	if (alignment == k_town_none)
	{
		for (i = t_hero_class(0); i < k_hero_class_basic_count; enum_incr(i))
			costs[i] = 2000;
		return;
	}
	if (alignment == k_town_might)
	{
		for (i = t_hero_class(0); i < k_hero_class_basic_count; enum_incr(i))
		{
			if (is_spellcaster(i))
				costs[i] = 0;
			else
				costs[i] = 2500;
		}
		costs[k_hero_class_barbarian] = 1500;
		return;
	}
	for (i = t_hero_class(0); i < k_hero_class_basic_count; enum_incr(i))
	{
		t_town_type class_alignment = k_class_properties[i].alignment;

		switch (get_alignment_relationship(alignment, class_alignment))
		{
		case k_alignment_same:
			costs[i] = 1500;
			break;
		case k_alignment_adjacent:
			costs[i] = 2000;
			break;
		case k_alignment_might:
			costs[i] = 0;
			break;
		case k_alignment_opposed:
			costs[i] = 0;
			break;
		}
	}
}

VA(0x00737710, 0x1a)
t_town_type get_alignment(t_hero_class hero_class)
{
	assert(hero_class >= 0);
	set_data();
	return k_class_properties[hero_class].alignment;
}

VA(0x00737730, 0x1a)
std::vector<t_skill> const& get_starting_skills(t_hero_class hero_class)
{
	set_data();
	return k_class_properties[hero_class].skills;
}

VA(0x00737750, 0x1da)
std::string get_class_name(t_hero_class hero_class)
{
	set_data();
	return k_class_properties[hero_class].name;
}

VA(0x00737930, 0x1b4)
std::string get_keyword(t_hero_class hero_class)
{
	set_data();
	return k_class_properties[hero_class].keyword;
}

VA(0x00737af0, 0x1da)
std::string get_class_description(t_hero_class hero_class)
{
	set_data();
	return k_class_properties[hero_class].description;
}

VA(0x00737cd0, 0x43)
int get_skill_weight(t_hero_class hero_class, t_skill_type skill)
{
	DATA_AT(0x00abaf10)
	static t_skill_weight_table s_weights;

	return s_weights.get_weight(hero_class, skill);
}

VA(0x00737d30, 0xb6)
int get_class_weight(t_hero_class hero_class, std::vector<t_skill> const& skills)
{
	set_data();

	t_class_properties const& properties = k_class_properties[hero_class];
	int                       levels[k_primary_skill_count];
	int                       weight = 0;
	int                       count = 0;
	unsigned int              i;

	memset(levels, 0, sizeof(levels));
	for (i = 0; i < skills.size(); i++)
		levels[get_primary_skill(skills[i].type)] += skills[i].mastery + 1;
	for (i = 0; i < properties.skills.size(); i++)
	{
		if (properties.skills[i].type >= k_primary_skill_count)
			continue;
		count++;
		weight += levels[properties.skills[i].type];
	}
	weight -= k_skill_count_penalty[count - 1];
	return weight;
}

VA(0x00737df0, 0xc3)
t_hero_class get_best_class(std::vector<t_skill> const& skills)
{
	set_data();

	int          levels[k_primary_skill_count];
	int          best_weight = 0;
	t_hero_class best_class = k_hero_class_none;
	unsigned int i;

	memset(levels, 0, sizeof(levels));
	for (i = 0; i < skills.size(); i++)
		levels[get_primary_skill(skills[i].type)] += skills[i].mastery + 1;
	for (t_hero_class j = t_hero_class(0); j < k_hero_class_count; enum_incr(j))
	{
		t_class_properties const& properties = k_class_properties[j];
		int                       weight = 0;
		int                       count = 0;

		for (i = 0; i < properties.skills.size(); i++)
		{
			if (properties.skills[i].type >= k_primary_skill_count)
				continue;
			count++;
			weight += levels[properties.skills[i].type];
		}
		weight -= k_skill_count_penalty[count - 1];
		if (weight < best_weight)
			continue;
		best_weight = weight;
		best_class = j;
	}
	return best_class;
}

VA(0x00737ec0, 0x4e)
bool is_spellcaster(t_hero_class hero_class)
{
	DATA_AT(0x00abaee0)
	static bool table[k_hero_class_count];
	DATA_AT(0x00abd599)
	static bool s_is_spellcaster_set = false;

	if (!s_is_spellcaster_set)
	{
		s_is_spellcaster_set = true;
		memset(table, 0, sizeof(table));
		for (unsigned int i = 0; i < ELEMENTS_OF(k_spellcasters); i++)
			table[k_spellcasters[i]] = true;
	}
	return table[hero_class];
}

VA(0x00737f10, 0x28b)
std::string get_type_keyword(t_town_type alignment, bool is_male, bool is_magic)
{
	std::string result;

	result += k_town_keyword[alignment];
	result += '_';
	result += k_magic_keyword[is_magic];
	result += '_';
	result += k_sex_keyword[is_male];
	return result;
}

VA(0x007381a0, 0x31a)
std::string get_combat_type_keyword(t_town_type alignment, t_hero_combat_model_type type, bool is_male)
{
	DATA_AT(0x00a6e484)
	static char const* k_model_keyword[k_hero_model_count] = { "fighter", "archer", "mage" };

	std::string result;

	result = "hero.";
	result += k_town_keyword[alignment];
	result += "_";
	result += k_model_keyword[type];
	result += "_";
	result += k_sex_keyword[is_male];
	return result;
}

VA(0x007384c0, 0x6a)
int compute_default_experience_level(t_hero_class hero_class, std::vector<t_skill> const& skills)
{
	assert(hero_class >= 0 && hero_class < k_hero_class_count);

	int                                  level = 1;
	std::vector<t_skill>::const_iterator end = skills.end();
	std::vector<t_skill>::const_iterator skill = skills.begin();

	for (; skill != end; skill++)
		level += skill->mastery + 1;

	std::vector<t_skill> const& starting_skills = get_starting_skills(hero_class);

	end = starting_skills.end();
	skill = starting_skills.begin();
	for (; skill != end; skill++)
		level -= skill->mastery + 1;
	assert(level > 0);
	if (level > k_max_default_level)
		return k_max_default_level;
	return level;
}
