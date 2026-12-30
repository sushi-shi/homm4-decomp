#include "precompiled.h"

#include "town.h"

#include "abstract_adventure_map.h"
#include "abstract_script_action.h"
#include "adv_object_model.h"
#include "adv_object_strings.h"
#include "adventure_ai.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "adventure_path_finder.h"
#include "adventure_sounds.h"
#include "ai_town_data_cache.h"
#include "alignment_relationship.h"
#include "debug_message.h"
#include "army.h"
#include "army_array.h"
#include "army_info_window.h"
#include "basic_dialog.h"
#include "building_traits.h"
#include "caravan_set.h"
#include "combat_context_adv_object.h"
#include "combat_result.h"
#include "creature.h"
#include "creature_traits.h"
#include "dialog_magic_gem.h"
#include "direction.h"
#include "enum_operators.h"
#include "external_string.h"
#include "float_object.h"
#include "format_string.h"
#include "hero_keyword_replacer.h"
#include "map_rect_2d.h"
#include "map_version.h"
#include "material_values.h"
#include "music.h"
#include "network_manager.h"
#include "network_message.h"
#include "object_registration.h"
#include "player.h"
#include "random.h"
#include "replace_keywords.h"
#include "resurrect_heroes.h"
#include "run_combat.h"
#include "script_context.h"
#include "script_targeting.h"
#include "simple_dialog.h"
#include "single_use_object.h"
#include "skill_properties.h"
#include "sound.h"
#include "sound_cache.h"
#include "sound_configurations.h"
#include "spell_properties.h"
#include "spell_set.h"
#include "streambuf_operators.h"
#include "string_insensitive_compare.h"
#include "tile_size.h"
#include "town_school_skills.h"

#include <assert.h>
#include <limits>
#include <math.h>
#include <set>
#include <string.h>
#include "platform/runtime.h"

std::bitset<k_spell_count> const k_town_default_required_spells = std::bitset<k_spell_count>();
std::bitset<k_spell_count> const k_town_default_potential_spells = ~std::bitset<k_spell_count>();

// A place that only shows the color of its owner.
class t_outpost : public t_owned_adv_object
{
public:
	t_outpost(std::string const& model_name)
		: t_owned_adv_object(model_name)
	{
	}

	virtual i32  get_version() const;
	virtual bool read(std::streambuf& stream, t_qualified_adv_object_type const& type, i32 version);
	virtual bool read_from_map(std::streambuf& stream, t_progress_handler* handler);
};

namespace
{
i32 const k_map_version = k_town_map_version_with_spells;

// The versions of a town in a saved game, by what came with them; abstract_town.cpp has
// those of the common part.
i32 const k_version_with_creature_portal = 1;
i32 const k_version_with_tavern_delay = 2;
i32 const k_version_with_seminary_skills = 3;
i32 const k_version_with_university_skills = 4;
i32 const k_version_with_single_use_ids = 7;
i32 const k_first_version_with_unused_flag = 8;
i32 const k_last_version_with_unused_flag = 9;
i32 const k_version_with_school_skills = 11; // of the seminary and the university in one
i32 const k_version_with_prisoners = 12;
i32 const k_version_with_treasury_income = 13;
i32 const k_version_with_mana_vortex_delay = 14;
i32 const k_version_with_finer_population = 17;
i32 const k_version_with_building_delay = 18;
i32 const k_version = 19;
// What four buildings give to each hero on the first visit.
i32 const k_grove_spell_points = 3;
i32 const k_arena_defense = 3;
i32 const k_academy_experience = 1000;
i32 const k_training_grounds_attack = 3;
i32 const k_start_portal_experience = 350;
i32 const k_daily_portal_experience = 100;
i32 const k_weekly_portal_experience = k_daily_portal_experience * k_days_in_week;

// What a town is worth for the computer.
float const k_ai_town_value = 1000000;

// What a treasury pays in a week.
double const k_weekly_interest = 0.1;
double const k_daily_interest = pow(1.0 + k_weekly_interest, 1.0 / k_days_in_week) - 1.0;

// The part of their spell points that a visit gives back to the heroes, in percent, by the
// level of the mage guild.
i32 const k_mage_guild_spell_points[k_spell_level_count + 1] = { 0, 35, 50, 65, 80, 100 };

// The towns whose magic each library teaches.
//
// The alignments with magic form a ring. Going clockwise, the first library of a town has the
// magic of the one before it and the second library that of the one after it: nature and
// order for a town of life.
//
//                 life
//       nature            order
//           chaos     death
//
// A town of might has no library.
t_town_type const k_library_types[k_town_type_count][k_library_count] = {
	{ k_town_nature, k_town_order },
	{ k_town_life, k_town_death },
	{ k_town_order, k_town_chaos },
	{ k_town_death, k_town_nature },
	{ k_town_chaos, k_town_life },
	{ k_town_neutral, k_town_neutral },
};

// What a town must have before it can build something.
class t_requires : public t_counted_object
{
public:
	virtual void                      ai_distribute_value(t_town const* town, float value, float* values);
	virtual t_counted_ptr<t_requires> and(t_requires* other);
	virtual t_counted_ptr<t_requires> clone() const = 0;
	// Whether the town can come to it by building.
	virtual bool enabled(t_town const* town) const = 0;
	// What is missing. found is set if something is.
	virtual std::string get_text(t_town const* town, bool& found, t_town_building building) const = 0;
	virtual bool        test(t_town const* town) const = 0;
};

t_counted_ptr<t_requires> k_requirements[k_town_type_count][k_town_building_count];
std::bitset<k_town_building_count> k_legal[k_town_type_count];

t_register_with_type<t_town>     town_registration(k_adv_object_town);
t_object_registration<t_outpost> outpost_registration(k_adv_object_outpost);

class t_requires_nothing : public t_requires
{
public:
	virtual t_counted_ptr<t_requires> and(t_requires* other);
	virtual t_counted_ptr<t_requires> clone() const;
	virtual bool                      enabled(t_town const* town) const;
	virtual std::string               get_text(t_town const* town, bool& found, t_town_building building) const;
	virtual bool                      test(t_town const* town) const;
};

class t_requires_building : public t_requires
{
public:
	t_requires_building(t_town_building building);

	virtual void                      ai_distribute_value(t_town const* town, float value, float* values);
	virtual t_counted_ptr<t_requires> clone() const;
	virtual bool                      enabled(t_town const* town) const;
	virtual std::string               get_text(t_town const* town, bool& found, t_town_building building) const;
	virtual bool                      test(t_town const* town) const;

private:
	t_town_building m_building;
};

class t_or : public t_requires
{
public:
	t_or(t_counted_ptr<t_requires> left, t_counted_ptr<t_requires> right);

	virtual void                      ai_distribute_value(t_town const* town, float value, float* values);
	virtual t_counted_ptr<t_requires> clone() const;
	virtual bool                      enabled(t_town const* town) const;
	virtual std::string               get_text(t_town const* town, bool& found, t_town_building building) const;
	virtual bool                      test(t_town const* town) const;

private:
	t_counted_ptr<t_requires> m_left;
	t_counted_ptr<t_requires> m_right;
};

class t_and : public t_requires
{
public:
	virtual void                      ai_distribute_value(t_town const* town, float value, float* values);
	virtual t_counted_ptr<t_requires> and(t_requires* other);
	virtual t_counted_ptr<t_requires> clone() const;
	virtual bool                      enabled(t_town const* town) const;
	virtual std::string               get_text(t_town const* town, bool& found, t_town_building building) const;
	virtual bool                      test(t_town const* town) const;

private:
	std::vector<t_counted_ptr<t_requires> > m_requirements;
};

// Of two buildings that exclude each other the town can have only one.
class t_not : public t_requires
{
public:
	t_not(t_town_building building);

	virtual t_counted_ptr<t_requires> clone() const;
	virtual bool                      enabled(t_town const* town) const;
	virtual std::string               get_text(t_town const* town, bool& found, t_town_building building) const;
	virtual bool                      test(t_town const* town) const;

private:
	t_town_building m_building;
};

// Fills the tables of all towns. The members are what more than one kind of town needs.
class t_initializer
{
public:
	t_initializer();

	void life();
	void order();
	void death();
	void chaos();
	void nature();
	void might();

	void common(t_counted_ptr<t_requires> requirements[k_town_building_count]);
	void magic_guild(t_counted_ptr<t_requires> requirements[k_town_building_count]);
	void set_legal(std::bitset<k_town_building_count>& legal, t_counted_ptr<t_requires> requirements[k_town_building_count]);

private:
	t_counted_ptr<t_requires> m_village_hall;
	t_counted_ptr<t_requires> m_town_hall;
	t_counted_ptr<t_requires> m_city_hall;
	t_counted_ptr<t_requires> m_fort;
	t_counted_ptr<t_requires> m_citadel;
	t_counted_ptr<t_requires> m_castle;
	t_counted_ptr<t_requires> m_caravan;
	t_counted_ptr<t_requires> m_tavern;
	t_counted_ptr<t_requires> m_blacksmith;
	t_counted_ptr<t_requires> m_mage_guild_1;
	t_counted_ptr<t_requires> m_mage_guild_2;
	t_counted_ptr<t_requires> m_mage_guild_3;
	t_counted_ptr<t_requires> m_mage_guild_4;
	t_counted_ptr<t_requires> m_mage_guild_5;
	t_counted_ptr<t_requires> m_library_1;
	t_counted_ptr<t_requires> m_library_2;
};

} // namespace

static t_counted_ptr<t_requires> operator||(t_counted_ptr<t_requires> left, t_counted_ptr<t_requires> right)
{
	return new t_or(left, right);
}

static t_counted_ptr<t_requires> operator&&(t_counted_ptr<t_requires> left, t_counted_ptr<t_requires> right)
{
	t_counted_ptr<t_requires> result = left->clone();

	return result->and(right);
}

static t_counted_ptr<t_requires> not(t_town_building building)
{
	return new t_not(building);
}

t_initializer::t_initializer()
{
	m_village_hall = new t_requires_building(k_building_village_hall);
	m_town_hall = new t_requires_building(k_building_town_hall);
	m_city_hall = new t_requires_building(k_building_city_hall);
	m_fort = new t_requires_building(k_building_fort);
	m_citadel = new t_requires_building(k_building_citadel);
	m_castle = new t_requires_building(k_building_castle);
	m_caravan = new t_requires_building(k_building_caravan);
	m_tavern = new t_requires_building(k_building_tavern);
	m_blacksmith = new t_requires_building(k_building_blacksmith);
	m_mage_guild_1 = new t_requires_building(k_building_mage_guild_1);
	m_mage_guild_2 = new t_requires_building(k_building_mage_guild_2);
	m_mage_guild_3 = new t_requires_building(k_building_mage_guild_3);
	m_mage_guild_4 = new t_requires_building(k_building_mage_guild_4);
	m_mage_guild_5 = new t_requires_building(k_building_mage_guild_5);
	m_library_1 = new t_requires_building(k_building_library_1);
	m_library_2 = new t_requires_building(k_building_library_2);
}

// Each building needs the one on its left. magic_guild() adds the branch of the mage guild, which
// the towns of might do not have.
//
//      village hall -+- town hall --- city hall
//                    |
//                    +- fort -+- citadel --- castle
//                    |        +- caravan
//                    |        +- shipyard
//                    |        +- dwelling 1
//                    |        +- dwelling 2
//                    |
//                    +- tavern
//                    +- blacksmith
//                    |
//                    +- mage guild 1 -+- 2 --- 3 --- 4 --- 5
//                                     +- library 1
//                                     +- library 2
//
// The other dwellings stand with each kind of town. There a town can have only one of two, and
// needs the fort, one of the two before them and mostly one building more:
//
//      1 and 2   ->   3 or 4   ->   5 or 6   ->   7 or 8
//
// Dwelling 4 of the towns of life and death needs dwelling 2 and not just any of the first two.
void t_initializer::common(t_counted_ptr<t_requires> requirements[k_town_building_count])
{
	requirements[k_building_village_hall] = new t_requires_nothing;
	requirements[k_building_town_hall] = m_village_hall;
	requirements[k_building_city_hall] = m_town_hall;
	requirements[k_building_fort] = m_village_hall;
	requirements[k_building_citadel] = m_fort;
	requirements[k_building_castle] = m_citadel;
	requirements[k_building_caravan] = m_fort;
	requirements[k_building_shipyard] = m_fort;
	requirements[k_building_tavern] = m_village_hall;
	requirements[k_building_blacksmith] = m_village_hall;
	requirements[k_building_dwelling_1] = m_fort;
	requirements[k_building_dwelling_2] = m_fort;
}

void t_initializer::magic_guild(t_counted_ptr<t_requires> requirements[k_town_building_count])
{
	requirements[k_building_mage_guild_1] = m_village_hall;
	requirements[k_building_mage_guild_2] = m_mage_guild_1;
	requirements[k_building_mage_guild_3] = m_mage_guild_2;
	requirements[k_building_mage_guild_4] = m_mage_guild_3;
	requirements[k_building_mage_guild_5] = m_mage_guild_4;
	requirements[k_building_library_1] = m_mage_guild_1;
	requirements[k_building_library_2] = m_mage_guild_1;
}

void t_initializer::life()
{
	t_counted_ptr<t_requires>  abbey = new t_requires_building(k_building_abbey);
	t_counted_ptr<t_requires>  seminary = new t_requires_building(k_building_seminary);
	t_counted_ptr<t_requires>  stables = new t_requires_building(k_building_stables);
	t_counted_ptr<t_requires>  dwelling_1 = new t_requires_building(k_building_dwelling_1);
	t_counted_ptr<t_requires>  dwelling_2 = new t_requires_building(k_building_dwelling_2);
	t_counted_ptr<t_requires>  dwelling_3 = new t_requires_building(k_building_dwelling_3);
	t_counted_ptr<t_requires>  dwelling_4 = new t_requires_building(k_building_dwelling_4);
	t_counted_ptr<t_requires>  dwelling_6 = new t_requires_building(k_building_dwelling_6);
	t_counted_ptr<t_requires>  dwelling_5 = new t_requires_building(k_building_dwelling_5);
	t_counted_ptr<t_requires>* requirements = k_requirements[k_town_life];

	common(requirements);
	magic_guild(requirements);
	requirements[k_building_abbey] = m_fort;
	requirements[k_building_seminary] = abbey;
	requirements[k_building_stables] = m_village_hall;
	requirements[k_building_dwelling_3] =
		m_fort && m_tavern && (dwelling_1 || dwelling_2) && not(k_building_dwelling_4);
	requirements[k_building_dwelling_4] = m_fort && dwelling_2 && not(k_building_dwelling_3);
	requirements[k_building_dwelling_6] =
		m_fort && abbey && (dwelling_3 || dwelling_4) && not(k_building_dwelling_5);
	requirements[k_building_dwelling_5] =
		m_fort && m_blacksmith && (dwelling_3 || dwelling_4) && not(k_building_dwelling_6);
	requirements[k_building_dwelling_7] =
		m_fort && stables && m_blacksmith && (dwelling_6 || dwelling_5) && not(k_building_dwelling_8);
	requirements[k_building_dwelling_8] =
		m_fort && seminary && (dwelling_6 || dwelling_5) && not(k_building_dwelling_7);
	set_legal(k_legal[k_town_life], requirements);
}

void t_initializer::order()
{
	t_counted_ptr<t_requires>  university = new t_requires_building(k_building_university);
	t_counted_ptr<t_requires>  treasury = new t_requires_building(k_building_treasury);
	t_counted_ptr<t_requires>  dwelling_1 = new t_requires_building(k_building_dwelling_1);
	t_counted_ptr<t_requires>  dwelling_2 = new t_requires_building(k_building_dwelling_2);
	t_counted_ptr<t_requires>  dwelling_3 = new t_requires_building(k_building_dwelling_3);
	t_counted_ptr<t_requires>  dwelling_4 = new t_requires_building(k_building_dwelling_4);
	t_counted_ptr<t_requires>  dwelling_6 = new t_requires_building(k_building_dwelling_6);
	t_counted_ptr<t_requires>  dwelling_5 = new t_requires_building(k_building_dwelling_5);
	t_counted_ptr<t_requires>* requirements = k_requirements[k_town_order];

	common(requirements);
	magic_guild(requirements);
	requirements[k_building_university] = m_fort;
	requirements[k_building_treasury] = m_town_hall && m_fort;
	requirements[k_building_dwelling_3] =
		m_fort && m_mage_guild_1 && (dwelling_1 || dwelling_2) && not(k_building_dwelling_4);
	requirements[k_building_dwelling_4] =
		m_fort && m_mage_guild_1 && (dwelling_1 || dwelling_2) && not(k_building_dwelling_3);
	requirements[k_building_dwelling_6] =
		m_fort && m_library_1 && (dwelling_4 || dwelling_3) && not(k_building_dwelling_5);
	requirements[k_building_dwelling_5] =
		m_fort && treasury && (dwelling_4 || dwelling_3) && not(k_building_dwelling_6);
	requirements[k_building_dwelling_7] =
		m_fort && m_blacksmith && university && (dwelling_6 || dwelling_5) && not(k_building_dwelling_8);
	requirements[k_building_dwelling_8] =
		m_castle && (dwelling_6 || dwelling_5) && not(k_building_dwelling_7);
	set_legal(k_legal[k_town_order], requirements);
}

void t_initializer::death()
{
	t_counted_ptr<t_requires>  dwelling_1 = new t_requires_building(k_building_dwelling_1);
	t_counted_ptr<t_requires>  dwelling_2 = new t_requires_building(k_building_dwelling_2);
	t_counted_ptr<t_requires>  dwelling_3 = new t_requires_building(k_building_dwelling_3);
	t_counted_ptr<t_requires>  dwelling_4 = new t_requires_building(k_building_dwelling_4);
	t_counted_ptr<t_requires>  dwelling_5 = new t_requires_building(k_building_dwelling_5);
	t_counted_ptr<t_requires>  dwelling_6 = new t_requires_building(k_building_dwelling_6);
	t_counted_ptr<t_requires>  skeleton_transformer = new t_requires_building(k_building_skeleton_transformer);
	t_counted_ptr<t_requires>  necromancy_amplifier = new t_requires_building(k_building_necromancy_amplifier);
	t_counted_ptr<t_requires>* requirements = k_requirements[k_town_death];

	common(requirements);
	magic_guild(requirements);
	requirements[k_building_skeleton_transformer] = dwelling_1;
	requirements[k_building_necromancy_amplifier] = m_fort && m_mage_guild_1;
	requirements[k_building_dwelling_3] =
		m_fort && skeleton_transformer && (dwelling_1 || dwelling_2) && not(k_building_dwelling_4);
	requirements[k_building_dwelling_4] = m_fort && dwelling_2 && not(k_building_dwelling_3);
	requirements[k_building_dwelling_5] =
		m_fort && m_tavern && (dwelling_3 || dwelling_4) && not(k_building_dwelling_6);
	requirements[k_building_dwelling_6] =
		m_fort && m_mage_guild_1 && (dwelling_3 || dwelling_4) && not(k_building_dwelling_5);
	requirements[k_building_dwelling_7] =
		m_fort && necromancy_amplifier && (dwelling_5 || dwelling_6) && not(k_building_dwelling_8);
	requirements[k_building_dwelling_8] =
		m_fort && m_library_2 && (dwelling_5 || dwelling_6) && not(k_building_dwelling_7);
	set_legal(k_legal[k_town_death], requirements);
}

void t_initializer::chaos()
{
	t_counted_ptr<t_requires>  dwelling_1 = new t_requires_building(k_building_dwelling_1);
	t_counted_ptr<t_requires>  dwelling_2 = new t_requires_building(k_building_dwelling_2);
	t_counted_ptr<t_requires>  dwelling_3 = new t_requires_building(k_building_dwelling_3);
	t_counted_ptr<t_requires>  dwelling_4 = new t_requires_building(k_building_dwelling_4);
	t_counted_ptr<t_requires>  dwelling_5 = new t_requires_building(k_building_dwelling_5);
	t_counted_ptr<t_requires>  dwelling_6 = new t_requires_building(k_building_dwelling_6);
	t_counted_ptr<t_requires>  training_grounds = new t_requires_building(k_building_training_grounds);
	t_counted_ptr<t_requires>* requirements = k_requirements[k_town_chaos];

	common(requirements);
	magic_guild(requirements);
	requirements[k_building_academy] = m_fort;
	requirements[k_building_training_grounds] = m_fort;
	requirements[k_building_mana_vortex] = m_mage_guild_2;
	requirements[k_building_dwelling_3] =
		m_fort && m_mage_guild_1 && (dwelling_1 || dwelling_2) && not(k_building_dwelling_4);
	requirements[k_building_dwelling_4] =
		m_fort && training_grounds && (dwelling_1 || dwelling_2) && not(k_building_dwelling_3);
	requirements[k_building_dwelling_5] =
		m_fort && m_caravan && (dwelling_3 || dwelling_4) && not(k_building_dwelling_6);
	requirements[k_building_dwelling_6] =
		m_fort && m_blacksmith && (dwelling_3 || dwelling_4) && not(k_building_dwelling_5);
	requirements[k_building_dwelling_7] =
		m_fort && m_library_2 && (dwelling_5 || dwelling_6) && not(k_building_dwelling_8);
	requirements[k_building_dwelling_8] =
		m_fort && m_library_1 && (dwelling_5 || dwelling_6) && not(k_building_dwelling_7);
	set_legal(k_legal[k_town_chaos], requirements);
}

void t_initializer::nature()
{
	t_counted_ptr<t_requires>  dwelling_1 = new t_requires_building(k_building_dwelling_1);
	t_counted_ptr<t_requires>  dwelling_2 = new t_requires_building(k_building_dwelling_2);
	t_counted_ptr<t_requires>  dwelling_3 = new t_requires_building(k_building_dwelling_3);
	t_counted_ptr<t_requires>  dwelling_4 = new t_requires_building(k_building_dwelling_4);
	t_counted_ptr<t_requires>  dwelling_6 = new t_requires_building(k_building_dwelling_6);
	t_counted_ptr<t_requires>  dwelling_5 = new t_requires_building(k_building_dwelling_5);
	t_counted_ptr<t_requires>  grove = new t_requires_building(k_building_grove);
	t_counted_ptr<t_requires>  rainbow = new t_requires_building(k_building_rainbow);
	t_counted_ptr<t_requires>  creature_portal = new t_requires_building(k_building_creature_portal);
	t_counted_ptr<t_requires>* requirements = k_requirements[k_town_nature];

	common(requirements);
	magic_guild(requirements);
	requirements[k_building_rainbow] = m_village_hall;
	requirements[k_building_grove] = m_village_hall;
	requirements[k_building_dwelling_3] =
		m_fort && grove && (dwelling_1 || dwelling_2) && not(k_building_dwelling_4);
	requirements[k_building_dwelling_4] =
		m_fort && m_blacksmith && (dwelling_1 || dwelling_2) && not(k_building_dwelling_3);
	requirements[k_building_dwelling_6] =
		m_fort && rainbow && (dwelling_3 || dwelling_4) && not(k_building_dwelling_5);
	requirements[k_building_dwelling_5] =
		m_fort && m_citadel && (dwelling_3 || dwelling_4) && not(k_building_dwelling_6);
	requirements[k_building_creature_portal] = m_mage_guild_1 && (dwelling_6 || dwelling_5);
	requirements[k_building_dwelling_7] =
		m_fort && creature_portal && (dwelling_6 || dwelling_5) && not(k_building_dwelling_8);
	requirements[k_building_dwelling_8] =
		m_fort && m_library_1 && (dwelling_6 || dwelling_5) && not(k_building_dwelling_7);
	set_legal(k_legal[k_town_nature], requirements);
}

void t_initializer::might()
{
	t_counted_ptr<t_requires>  dwelling_1 = new t_requires_building(k_building_dwelling_1);
	t_counted_ptr<t_requires>  dwelling_2 = new t_requires_building(k_building_dwelling_2);
	t_counted_ptr<t_requires>  dwelling_3 = new t_requires_building(k_building_dwelling_3);
	t_counted_ptr<t_requires>  dwelling_4 = new t_requires_building(k_building_dwelling_4);
	t_counted_ptr<t_requires>  dwelling_5 = new t_requires_building(k_building_dwelling_5);
	t_counted_ptr<t_requires>  dwelling_6 = new t_requires_building(k_building_dwelling_6);
	t_counted_ptr<t_requires>  training_grounds = new t_requires_building(k_building_training_grounds);
	t_counted_ptr<t_requires>  arena = new t_requires_building(k_building_arena);
	t_counted_ptr<t_requires>* requirements = k_requirements[k_town_might];

	common(requirements);
	requirements[k_building_breeding_pit] = dwelling_5 || dwelling_6;
	requirements[k_building_magic_dampener] = m_fort;
	requirements[k_building_arena] = m_fort;
	requirements[k_building_training_grounds] = m_village_hall;
	requirements[k_building_dwelling_3] =
		m_fort && m_caravan && (dwelling_1 || dwelling_2) && not(k_building_dwelling_4);
	requirements[k_building_dwelling_4] =
		m_fort && m_citadel && (dwelling_1 || dwelling_2) && not(k_building_dwelling_3);
	requirements[k_building_dwelling_5] =
		m_fort && m_tavern && (dwelling_3 || dwelling_4) && not(k_building_dwelling_6);
	requirements[k_building_dwelling_6] =
		m_fort && training_grounds && (dwelling_3 || dwelling_4) && not(k_building_dwelling_5);
	requirements[k_building_dwelling_7] =
		m_castle && (dwelling_5 || dwelling_6) && not(k_building_dwelling_8);
	requirements[k_building_dwelling_8] =
		m_fort && arena && m_blacksmith && (dwelling_5 || dwelling_6) && not(k_building_dwelling_7);
	set_legal(k_legal[k_town_might], requirements);
}

void t_initializer::set_legal(std::bitset<k_town_building_count>& legal,
                              t_counted_ptr<t_requires>           requirements[k_town_building_count])
{
	i32 i;

	legal.reset();
	for (i = 0; i < k_town_building_count; i++)
	{
		if (requirements[i] != NULL)
			legal.set(i);
	}
}

t_counted_ptr<t_requires> t_requires::and(t_requires* other)
{
	t_counted_ptr<t_requires> result = new t_and;

	if (dynamic_cast<t_and*>(other) != NULL)
		return other->and(this);
	result->and(this);
	result->and(other);
	return result;
}

void t_requires::ai_distribute_value(t_town const* town, float value, float* values)
{
}

t_counted_ptr<t_requires> t_requires_nothing::clone() const
{
	return new t_requires_nothing;
}

bool t_requires_nothing::enabled(t_town const* town) const
{
	return true;
}

std::string t_requires_nothing::get_text(t_town const* town, bool& found, t_town_building building) const
{
	return "";
}

bool t_requires_nothing::test(t_town const* town) const
{
	return true;
}

t_counted_ptr<t_requires> t_requires_nothing::and(t_requires* other)
{
	return other;
}

t_requires_building::t_requires_building(t_town_building building)
{
	m_building = building;
}

t_counted_ptr<t_requires> t_requires_building::clone() const
{
	return new t_requires_building(m_building);
}

bool t_requires_building::enabled(t_town const* town) const
{
	return town->is_enabled(m_building);
}

void t_requires_building::ai_distribute_value(t_town const* town, float value, float* values)
{
	if (!town->has(m_building))
	{
		values[m_building] += value;

		t_counted_ptr<t_requires> required = k_requirements[town->get_type()][m_building];

		if (required)
			required->ai_distribute_value(town, value, values);
	}
}

std::string t_requires_building::get_text(t_town const* town, bool& found, t_town_building building) const
{
	if (town->has(m_building))
		return "";

	t_building_traits const& traits = get_traits(town->get_type(), m_building);

	found = true;
	return traits.name;
}

bool t_requires_building::test(t_town const* town) const
{
	return town->has(m_building);
}

t_or::t_or(t_counted_ptr<t_requires> left, t_counted_ptr<t_requires> right)
	: m_left(left), m_right(right)
{
}

t_counted_ptr<t_requires> t_or::clone() const
{
	return new t_or(m_left, m_right);
}

static t_external_string const k_text_or("or.town_build");

std::string t_or::get_text(t_town const* town, bool& found, t_town_building building) const
{
	bool        is_missing;
	std::string left_text = m_left->get_text(town, is_missing, building);
	std::string right_text = m_right->get_text(town, is_missing, building);

	if (left_text.empty() || right_text.empty())
		return "";
	found = true;
	return left_text + " " + k_text_or.get() + " " + right_text;
}

bool t_or::enabled(t_town const* town) const
{
	return m_left->enabled(town) || m_right->enabled(town);
}

bool t_or::test(t_town const* town) const
{
	return m_left->test(town) || m_right->test(town);
}

void t_or::ai_distribute_value(t_town const* town, float value, float* values)
{
	m_left->ai_distribute_value(town, value, values);
	m_right->ai_distribute_value(town, value, values);
}

t_counted_ptr<t_requires> t_and::clone() const
{
	return new t_and(*this);
}

t_counted_ptr<t_requires> t_and::and(t_requires* other)
{
	t_and* other_and = dynamic_cast<t_and*>(other);

	if (other_and != NULL)
	{
		i32 i;

		for (i = 0; i < other_and->m_requirements.size(); i++)
			and(other_and->m_requirements[i]);
		return this;
	}
	m_requirements.push_back(other);
	return this;
}

void t_and::ai_distribute_value(t_town const* town, float value, float* values)
{
	i32 i;

	for (i = 0; i < m_requirements.size(); i++)
		m_requirements[i]->ai_distribute_value(town, value, values);
}

std::string t_and::get_text(t_town const* town, bool& found, t_town_building building) const
{
	std::string result;
	std::string text;
	i32         i;

	for (i = 0; i < m_requirements.size(); i++)
	{
		text = m_requirements[i]->get_text(town, found, building);
		if (text.empty())
			continue;
		if (result.empty())
			result = text;
		else if (dynamic_cast<t_requires_building*>(m_requirements[i].get()) != NULL)
			result += ", " + text;
		else
			result += "\n" + text;
	}
	return result;
}

bool t_and::enabled(t_town const* town) const
{
	i32 i;

	for (i = 0; i < m_requirements.size(); i++)
	{
		if (!m_requirements[i]->enabled(town))
			return false;
	}
	return true;
}

bool t_and::test(t_town const* town) const
{
	i32 i;

	for (i = 0; i < m_requirements.size(); i++)
	{
		if (!m_requirements[i]->test(town))
			return false;
	}
	return true;
}

t_not::t_not(t_town_building building)
	: m_building(building)
{
}

t_counted_ptr<t_requires> t_not::clone() const
{
	return new t_not(m_building);
}

static t_external_string const k_text_prevent_building("prevent_building.town_build");

std::string t_not::get_text(t_town const* town, bool& found, t_town_building building) const
{
	t_building_traits const& other_traits = get_traits(town->get_type(), m_building);
	t_building_traits const& traits = get_traits(town->get_type(), building);

	return replace_keywords(k_text_prevent_building, "%this_building", traits.name, "%other_building", other_traits.name);
}

bool t_not::enabled(t_town const* town) const
{
	return !town->has(m_building);
}

bool t_not::test(t_town const* town) const
{
	return !town->has(m_building);
}

void ai_distribute_value_to_requirements(t_town* town, t_town_building building, float const* values, float* result)
{
	if (!town->is_legal(building) || town->has(building))
		return;

	t_counted_ptr<t_requires> required = k_requirements[town->get_type()][building];

	if (required != NULL)
		required->ai_distribute_value(town, values[building], result);
}

static void init_requirements()
{
	static bool is_initialized = false;

	if (is_initialized)
		return;

	t_initializer initializer;

	is_initialized = true;
	initializer.life();
	initializer.order();
	initializer.death();
	initializer.chaos();
	initializer.nature();
	initializer.might();
}

bool is_legal(t_town_type town, t_town_building building)
{
	init_requirements();
	return k_legal[town][building];
}

// Never called, and incomplete: two more calls follow init().
t_town::t_town()
	: t_abstract_town("castle-towns.order fort")
{
	init();
}

t_town::t_town(std::string const& model_name, t_qualified_adv_object_type const& type)
	: t_abstract_town(model_name)
{
	init();
	m_type = static_cast<t_town_type>(type.major_subtype());
}

t_town::t_town(t_abstract_town* other)
	: t_abstract_town(other)
{
	init();
}

void t_town::init()
{
	m_terrain = k_terrain_snow;
	m_portal_creature = k_creature_waspwort;
	m_portal_experience = 0;
	m_tavern_delay = 0;
	memset(m_population, 0, sizeof(m_population));
	m_buildings.set(k_building_village_hall);
	m_buildings.set(k_building_prison);
	m_single_use_id = k_no_single_use_id;
	m_training_grounds_id = k_no_single_use_id;
	m_ai_town_data_cache.reset(new t_ai_town_data_cache);
	m_last_treasury_bonus = 0;
	m_mana_vortex_delay = 0;
	m_building_delay = 0;
}

t_town::~t_town()
{
}

bool t_town::can_buy(t_town_building building) const
{
	if (get_owner_number() < 0 || has_built())
		return false;

	t_player*               owner = get_owner();
	t_material_array const& cost = get_traits(m_type, building).cost;

	if (owner->get_funds() < cost)
		return false;
	return can_build(building);
}

bool t_town::can_afford(t_town_building building) const
{
	if (get_owner_number() < 0)
		return false;

	t_player*               owner = get_owner();
	t_material_array const& cost = get_traits(m_type, building).cost;

	if (owner->get_funds() < cost)
		return false;
	return true;
}

bool t_town::can_build(t_town_building building) const
{
	if (!is_legal(building) || m_buildings[building])
		return false;

	t_counted_ptr<t_requires> required = k_requirements[m_type][building];

	if (required == NULL)
		return true;
	return required->test(this);
}

void t_town::buy_building(t_town_building building)
{
	if (get_owner_number() >= 0)
	{
		apply_building_delay();

		t_material_array const& cost = get_traits(m_type, building).cost;

		get_owner()->spend(cost);
	}
	create_building(building);
}

bool t_town::has_built() const
{
	return m_building_delay > 0;
}

// A new dwelling has half of a week's growth, and half a creature more.
//
// Retail bug: nobody asks whether the building stands already. An event that builds it once more
// sets the creatures that wait in the dwelling, or the portal, back to those of a new one, and
// lets the heroes use a grove, an arena, an academy or training grounds again.
void t_town::create_building(t_town_building building)
{
	m_buildings.set(building);
	get_towndwelling_count(); // Never read: the number
	update_state();
	update_spells();
	learn_spells(this);
#if HOMM4_FIX_BUGS
	if (building == k_building_grail)
		update_spells_of_order_towns(true);
#endif
	switch (building)
	{
	case k_building_academy:
	case k_building_grove:
	case k_building_arena:
		if (m_map != NULL)
		{
			assert(m_single_use_id < 0);
			m_single_use_id = m_map->get_new_single_use_id();
		}
		break;
	case k_building_training_grounds:
		if (m_map != NULL)
		{
			assert(m_training_grounds_id < 0);
			m_training_grounds_id = m_map->get_new_single_use_id();
		}
		break;
	case k_building_creature_portal:
		m_portal_experience = k_start_portal_experience;
		m_portal_creature = k_creature_waspwort;
		break;
	}

	i32 dwelling = building - k_building_dwelling_1;

	if (dwelling < 0 || dwelling >= k_dwelling_count)
		return;

	t_building_traits const& traits = get_traits(m_type, building);

	if (traits.creature == k_creature_none)
		return;

	t_creature_traits const& creature_traits = get_traits(traits.creature);

	m_population[dwelling] = (creature_traits.growth + 1) * k_population_scale / 2;
}

i32 t_town::get_population(t_creature_type creature)
{
	t_creature_traits const& traits = get_traits(creature);

	if (traits.alignment != m_type)
		return 0;

	t_town_building building = traits.dwelling;
	i32             dwelling = building - k_building_dwelling_1;

	assert(dwelling >= 0 && dwelling < k_dwelling_count);
	return m_population[dwelling] / k_population_scale;
}

i32 t_town::get_population(i32 dwelling) const
{
	assert(dwelling >= 0 && dwelling < k_dwelling_count);
	return m_population[dwelling] / k_population_scale;
}

bool t_town::adjust_population(i32 dwelling, i32 amount)
{
	if (dwelling >= k_dwelling_count)
		return false;
	m_population[dwelling] += amount * k_population_scale;
	if (m_population[dwelling] < 0)
		m_population[dwelling] = 0;
	return true;
}

// Returns how many creatures have been bought. A gold_cost of less than 0 stands
// for the usual cost.
i32 t_town::hire_creatures(t_creature_type type, i32 count, i32 gold_cost)
{
	t_creature_traits const& traits = get_traits(type);
	t_town_building          building = traits.dwelling;
	i32                      dwelling = building - k_building_dwelling_1;

	if (traits.alignment != m_type)
		return 0;
	assert(dwelling >= 0 && dwelling < k_dwelling_count);

	i32 available = m_population[dwelling] / k_population_scale;

	if (available < count)
		count = available;
	count = create_creatures(type, count, gold_cost);
	m_population[dwelling] -= count * k_population_scale;
	return count;
}

i32 t_town::create_creatures(t_creature_type type, i32 count, i32 gold_cost)
{
	t_creature_traits const& traits = get_traits(type);
	t_player*                owner = get_owner();
	t_material_array         cost = traits.cost;

	if (!can_add(type))
		return 0;
	if (gold_cost >= 0)
		cost[k_gold] = gold_cost;

	i32 affordable = owner->get_funds() / cost;

	if (affordable < count)
		count = affordable;
	if (count > 0)
	{
		t_material_array total_cost = cost * count;
		t_creature*      creature = new t_creature(type, count);

		owner->spend(total_cost);
		creature->process_new_day(get_owner(), false, NULL, 0);
		add(creature, k_any_slot);
	}
	assert(count >= 0);
	return count;
}

// Hires the creatures that wait at the creature portal.
i32 t_town::use_portal(i32 count, i32 gold_cost)
{
	t_creature_traits const& traits = get_traits(m_portal_creature);
	i32                      available = m_portal_experience / traits.experience;

	if (available < count)
		count = available;
	count = create_creatures(m_portal_creature, count, gold_cost);
	m_portal_experience -= count * traits.experience;
	assert(count >= 0);
	return count;
}

static t_external_string const k_text_all_requirements_met("all_requirements_met.town_build");
static t_external_string const k_text_requires("requires.town_build");

std::string t_town::get_requirements_text(t_town_building building) const
{
	std::string result;
	bool        found = false;

	if (k_requirements[m_type][building] != NULL)
		result = k_requirements[m_type][building]->get_text(this, found, building);
	if (result.empty())
		result = k_text_all_requirements_met;
	else if (found)
		result = k_text_requires.get() + " " + result;
	return result;
}

bool t_town::is_enabled(t_town_building building, bool check_requirements) const
{
	if (m_buildings[building])
		return true;
	if (!m_legal_buildings[building])
		return false;
	if (!check_requirements)
		return true;
	if (k_requirements[m_type][building] == NULL)
		return true;
	return k_requirements[m_type][building]->enabled(this);
}

// The ground on which the town stands: that of its gate, or else of the cell next
// to the gate that is land.
void t_town::set_terrain()
{
	t_level_map_point_2d      position = get_position();
	t_adv_object_model const& model = get_model();
	t_map_point_2d            size = model.get_size();
	t_map_point_2d            point;
	bool                      found = false;

	for (point.row = 0; point.row <= size.row && !found; point.row++)
	{
		for (point.column = 0; point.column <= size.column; point.column++)
		{
			if ((point.row < size.row && model.is_left_edge_trigger(point))
       || (point.column < size.column && model.is_right_edge_trigger(point)))
			{
				found = true;
				break;
			}
		}
	}
	// Retail bug: the row has been counted up once more when a trigger was found.
	if (found)
		position += point;

	t_abstract_tile const* tile = &m_map->get_tile(position);

	m_terrain = tile->get_terrain();
	if (m_terrain >= k_terrain_grass && m_terrain <= k_terrain_subterranean)
		return;

	t_map_point_2d       delta;
	t_level_map_point_2d corner = get_position();
	t_level_map_point_2d cell;
	i32                  best_distance = 1000;

	for (delta.row = 0; delta.row < size.row; delta.row++)
	{
		for (delta.column = 0; delta.column < size.column; delta.column++)
		{
			cell = corner + delta;
			if (!m_map->is_valid(cell))
				continue;

			tile = &m_map->get_tile(cell);
			if (tile->get_terrain() < k_terrain_grass || tile->get_terrain() > k_terrain_subterranean)
				continue;

			i32 distance = (position.row - cell.row) * (position.row - cell.row)
			               + (position.column - cell.column) * (position.column - cell.column);

			if (distance > best_distance)
				continue;
			m_terrain = tile->get_terrain();
			best_distance = distance;
		}
	}
}

void t_town::left_double_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	assert(frame != NULL);
	if (same_team(&m_map->get_local_player(), get_owner()))
		frame->do_town_dialog(this, NULL);
}

t_bitmap_cursor const& t_town::get_cursor(t_adventure_map_window const& window, t_army const* army) const
{
	if (army == NULL)
		return window.get_normal_cursor();
	if (same_team(army->get_owner(), get_owner()))
		return window.get_activate_cursor();
	return window.get_attack_cursor();
}

// The heroes of the garrison and of the army visit a building that helps each hero only once.
void t_town::visit_single_use(bool visit_garrison, t_army* army, i32 id, t_town_building building, t_window* window)
{
	std::vector<t_hero*> heroes;
	bool                 is_visited = false;
	bool                 is_shown = false;
	t_creature_array*    arrays[k_army_count];
	i32                  i;
	t_hero*              hero;

	if (visit_garrison)
		arrays[k_garrison] = this;
	else
		arrays[k_garrison] = NULL;
	if (army != NULL)
		arrays[k_visiting_army] = &army->get_creatures();
	else
		arrays[k_visiting_army] = NULL;
	for (u32 index = 0; index < k_army_count; index++)
	{
		if (arrays[index] != NULL)
		{
			t_player* owner = arrays[index]->get_owner();

			if (owner != NULL && !owner->is_computer())
			{
				if (window == NULL || owner != &get_map()->get_local_player())
					continue;
			}
			for (i = 0; i < t_creature_array::k_size; i++)
			{
				hero = (*arrays[index])[i].get_hero();
				if (hero == NULL)
					continue;
				if (hero->is_dead())
					continue;
				if (hero->has_visited(id))
					continue;
				owner = arrays[index]->get_owner();
				if (owner != NULL && !owner->is_computer() && owner->is_local())
					is_shown = true;
				is_visited = true;
				switch (building)
				{
				case k_building_grove:
					add_to_spell_points(hero, k_grove_spell_points);
					break;
				case k_building_arena:
					hero->add_bonus(k_stat_defense, k_arena_defense);
					break;
				case k_building_academy:
					hero->add_experience(k_academy_experience);
					break;
				case k_building_training_grounds:
					hero->add_bonus(k_stat_attack, k_training_grounds_attack);
					break;
				default:
					assert(false);
					return;
				}
				heroes.push_back(hero);
				hero->set_visited(id, true);
			}
		}
	}
	if (is_shown)
	{
		t_counted_ptr<t_basic_dialog> dialog;

		dialog = new t_basic_dialog(window);

		std::string   text;
		std::string   key;
		t_sound_cache music = get_music_playing();
		char const*   keyword;
		char const*   amount;

		stop_music();
		switch (building)
		{
		case k_building_grove:
			get_dialog_sound(k_dialog_sound_mana)->play(get_sound_volume());
			dialog->add_spell_points(k_grove_spell_points);
			key = "sacred_grove.";
			keyword = "%spell_points";
			amount = "3";
			break;
		case k_building_arena:
			get_dialog_sound(k_dialog_sound_military)->play(get_sound_volume());
			dialog->add_defense(k_arena_defense);
			key = "arena_of_honor.";
			keyword = "%defense";
			amount = "3";
			break;
		case k_building_academy:
			get_dialog_sound(k_dialog_sound_experience)->play(get_sound_volume());
			dialog->add_experience(k_academy_experience);
			key = "battle_academy.";
			keyword = "%experience";
			amount = "1000";
			break;
		case k_building_training_grounds:
			get_dialog_sound(k_dialog_sound_military)->play(get_sound_volume());
			dialog->add_attack(k_training_grounds_attack);
			key = "training_grounds.";
			keyword = "%attack";
			amount = "3";
			break;
		}
		if (heroes.size() == 1)
		{
			key += "one_hero";
			text = replace_keywords(get_text(key), heroes.front());
		}
		else
		{
			key += "several_heroes";
			text = replace_keywords(get_text(key), heroes);
		}
		text = replace_keywords(text, keyword, amount);
		dialog->set_text(text);
		dialog->add_ok_button();

		t_building_traits const& traits = get_traits(m_type, building);

		dialog->set_title(traits.name);
		dialog->open();
		dialog->run_modal();
		play_music(music);
	}
	if (is_visited && building == k_building_academy)
	{
		for (i = 0; i < heroes.size(); i++)
			heroes[i]->check_level(*get_map(), window, get_adventure_frame(), get_owner());
	}
}

// The garrison and the army visit a building whose help lasts for some days.
void t_town::visit_booster(bool visit_garrison, t_army* army, t_town_building building, t_window* window)
{
	bool                        is_shown = false;
	t_qualified_adv_object_type type;
	t_stat_type                 stat;
	i32                         amount;
	t_creature_array*           arrays[k_army_count];
	i32                         i;

	if (building == k_building_rainbow)
	{
		stat = k_stat_luck;
		type = t_qualified_adv_object_type(k_adv_object_rainbow);
		amount = 2;
	}
	else if (building == k_building_stables)
	{
		stat = k_stat_adventure_movement;
		type = t_qualified_adv_object_type(k_adv_object_movement_booster);
		amount = 500;
	}
	else
	{
		assert(building == k_building_abbey);
		stat = k_stat_morale;
		type = t_qualified_adv_object_type(k_adv_object_abbey);
		amount = 2;
	}
	if (visit_garrison)
		arrays[k_garrison] = this;
	else
		arrays[k_garrison] = NULL;
	if (army != NULL)
		arrays[k_visiting_army] = &army->get_creatures();
	else
		arrays[k_visiting_army] = NULL;
	for (u32 index = 0; index < k_army_count; index++)
	{
		if (arrays[index] != NULL)
		{
			t_player* owner = arrays[index]->get_owner();
			bool      show = false;

			if (owner != NULL && !owner->is_computer() && !owner->seen_town_booster(building))
			{
				if (window == NULL || owner != &get_map()->get_local_player())
					continue;
				show = true;
			}
			if (building == k_building_stables)
			{
				// Ours, not proven.
				i32 const days = k_days_in_week;

				if (arrays[index]->add_move_bonus(amount, type, days) && show)
					is_shown = true;
				continue;
			}

			// Ours, not proven.
			i32 count = 0;

			for (i = 0; i < t_creature_array::k_size; i++)
			{
				if ((*arrays[index])[i].get_number() == 0)
					continue;
				if ((*arrays[index])[i].has_temporary_bonus(type))
					continue;
				(*arrays[index])[i].add_bonus(stat, amount, type);
				if (show)
					is_shown = true;
			}
		}
	}
	if (is_shown)
	{
		t_counted_ptr<t_basic_dialog> dialog;
		std::string                   text;

		dialog = new t_basic_dialog(window);
		text = get_string(type, "initial");
		if (stat == k_stat_luck)
		{
			dialog->add_luck(amount);
			get_dialog_sound(k_dialog_sound_luck)->play(get_sound_volume());
		}
		else if (stat == k_stat_adventure_movement)
		{
			dialog->add_movement(amount / k_basic_terrain_cost);
			get_dialog_sound(k_dialog_sound_stables)->play(get_sound_volume());
		}
		else
		{
			dialog->add_morale(amount);
			get_dialog_sound(k_dialog_sound_morale)->play(get_sound_volume());
		}
		dialog->set_text(text);
		dialog->add_ok_button();

		t_building_traits const& traits = get_traits(m_type, building);

		dialog->set_title(traits.name);
		dialog->open();
		dialog->run_modal();
		get_map()->get_local_player().set_seen_town_booster(building);
	}
}

t_external_string const k_text_resurrect_heroes("town_resurrect_heroes.misc");

static void gain_spell_points(t_creature_array& army, t_town const& town)
{
	i32             level = 0;
	t_town_building building;
	i32             i;

	for (building = k_building_mage_guild_1; building <= k_building_mage_guild_5; enum_incr(building))
	{
		if (town.has(building))
			level = building - k_building_mage_guild_1 + 1;
	}
	if (level < 1)
		return;
	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero* hero = army[i].get_hero();

		if (hero == NULL)
			continue;

		i32 points = hero->get_maximum_spell_points() * k_mage_guild_spell_points[level] / 100;

		if (points > hero->get_spell_points())
			hero->set_spell_points(points);
	}
}

void t_town::check_bonus_buildings(t_army* army, t_window* window, bool visit_garrison)
{
	if (get_map() != NULL && get_map()->get_map_window() != NULL && get_map()->get_map_window()->get_frame() != NULL
     && !get_map()->get_map_window()->get_frame()->can_act())
		return;
	if (army != NULL)
	{
		resurrect_heroes(*army, k_text_resurrect_heroes, window);
		army->learn_spells(this);
		gain_spell_points(*army, *this);
	}
	if (visit_garrison)
	{
		resurrect_heroes(*this, k_text_resurrect_heroes, window);
		learn_spells(this);
		gain_spell_points(*this, *this);
	}
	if (has(k_building_grove))
	{
		assert(m_single_use_id >= 0);
		visit_single_use(visit_garrison, army, m_single_use_id, k_building_grove, window);
	}
	else if (has(k_building_arena))
	{
		assert(m_single_use_id >= 0);
		visit_single_use(visit_garrison, army, m_single_use_id, k_building_arena, window);
	}
	else if (has(k_building_academy))
	{
		assert(m_single_use_id >= 0);
		visit_single_use(visit_garrison, army, m_single_use_id, k_building_academy, window);
	}
	if (has(k_building_training_grounds))
	{
		assert(m_training_grounds_id >= 0);
		visit_single_use(visit_garrison, army, m_training_grounds_id, k_building_training_grounds, window);
	}
	if (has(k_building_stables))
		visit_booster(visit_garrison, army, k_building_stables, window);
	if (has(k_building_abbey))
		visit_booster(visit_garrison, army, k_building_abbey, window);
	if (has(k_building_rainbow))
		visit_booster(visit_garrison, army, k_building_rainbow, window);
	if (army != NULL)
		gain_spell_points(*army, *this);
	if (visit_garrison)
		gain_spell_points(*this, *this);
}

void t_town::army_attacks_town(t_army* army, t_adv_map_point const& point, t_adv_map_point const& town_point,
                               t_adventure_frame* frame, t_combat_result& result)
{
	resurrect_heroes(*this, "", NULL);
	execute_script(k_town_event_begin_combat, army);
	if (!empty())
	{
		t_counted_ptr<t_combat_context> context;

		context = new t_combat_context_adv_object(army, this, point, this, NULL);
		run_combat(*context, false, false);
	}
	else
		captured(army, frame);
}

void t_town::on_combat_end(t_army* army, t_combat_result result, t_creature_array* losses, t_adventure_frame* frame)
{
	if (attacker_lost(result))
		execute_script(k_town_event_win_combat, army);
	else
		captured(army, frame);
}

static t_external_string const k_text_lost_town("town_lost_town.misc");
static t_external_string const k_text_captured_town("town_captured_town.misc");

// The town changes hands before the script for a lost combat runs, so the owner in it is the new
// one. In a mine and a garrison the script runs first and sees the old one.
//
// Retail bug: in a hot seat game the one who takes the town reads the message for the loser, too.
void t_town::captured(t_army* army, t_adventure_frame* frame)
{
	t_player*                      old_owner = get_owner();
	std::string                    text;
	t_counted_ptr<t_adventure_map> map = get_map();

	if (army->get_living_hero_count() == 0)
	{
		if (army->is_local_human())
			ok_dialog(replace_keywords(get_text("no_heroes"), "%town_name", get_name()));
		return;
	}
	if (old_owner != NULL && !old_owner->is_computer())
	{
		if (old_owner->is_local())
		{
			text = replace_keywords(k_text_lost_town, "%town_name", get_name());
			ok_dialog(text);
		}
		else
		{
			try
			{
				t_counted_ptr<t_network_message> message = new t_network_message(k_message_town_lost);

				if (write_string16(*message, get_name()))
					get_network_manager()->send(old_owner->get_network_id(), message);
			}
			catch (std::exception& error)
			{
				DEBUG_MESSAGE(error.what());
			}
		}
	}

	t_player* new_owner = army->get_owner();

	if (new_owner != NULL && !new_owner->is_computer())
	{
		text = replace_keywords(k_text_captured_town, "%town_name", get_name());
		ok_dialog(text);
	}
	set_owner(army->get_owner_number());
	execute_script(k_town_event_lose_combat, army);
	if (!map->is_game_over())
		free_prisoners();
	if (!map->is_game_over())
		kill_arrived_caravans(army);
	if (!map->is_game_over())
		warn_of_approaching_caravans();
	if (!map->is_game_over())
		frame->update_army(army);
	if (!map->is_game_over())
		frame->evaluate_victory_condition();
}

// Another player has taken a town of the local player.
void receive_town_lost(t_network_message* message)
{
	try
	{
		std::string town_name;
		std::string text;

		if (read_string16(*message, town_name))
		{
			text = replace_keywords(k_text_lost_town, "%town_name", town_name);
			ok_dialog(text);
		}
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
	}
}

void t_town::army_visits_town(t_army* army, t_adventure_frame* frame, bool script_only)
{
	army->visit_town(this);
	execute_script(k_town_event_entered, army);
	if (get_map()->is_game_over() || script_only)
		return;
	if (army->get_owner() == NULL)
		return;
	if (army->get_owner()->is_computer())
	{
		t_adventure_ai& ai = army->get_map()->get_ai();

		check_bonus_buildings(army, frame, true);
		ai.visit_town(*this, *army);
	}
	else
		frame->do_town_dialog(this, army);
}

bool t_town::is_triggered_by(t_creature_array const& army) const
{
	return !army.is_boat();
}

void t_town::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame)
{
	if (!same_team(army->get_owner(), get_owner()))
	{
		t_combat_result result;
		t_adv_map_point destination = point + get_direction_offset(direction);

		army_attacks_town(army, point, destination, frame, result);
	}
	else
		army_visits_town(army, frame, false);
}

// Retail bug: the army is lost, and with it the memory, when there is no place for it.
bool create_nearby_army_with_hero(t_army_array* armies, t_adventure_map* map, t_town* town, i32 player_number, t_hero* hero)
{
	t_adv_map_point point;
	t_army*         army = new t_army;

	army->add(hero, t_creature_array::k_any_slot);
	army->set_owner(player_number);
	if (!town->find_nearby_space(point, *army))
		return false;
	army->place(*map, point);
	armies->push_back(army);
	return true;
}

static t_external_string const k_free_prisoner_text("town_free_prisoner.misc");
static t_external_string const k_unfreed_prisoner_text("town_unfreed_prisoner.misc");
static t_external_string const k_unfreed_prisoner_separator("town_unfreed_prisoner_separator.misc");

// The heroes of the owner's team that the town holds go to the garrison, to an army next to
// the town or to a new army.
void t_town::free_prisoners()
{
	if (m_prisoner_list.size() == 0)
		return;
	if (get_owner_number() < 0)
		return;

	t_player*                 our_player = &get_map()->get_player(get_owner_number());
	i32                       team = our_player->get_team();
	bool                      some_freed = false;
	bool                      some_unfreed = false;
	t_adventure_map*          adventure_map = get_map();
	t_adventure_frame*        adventure_frame = get_adventure_frame(); // Never read
	t_counted_ptr<t_hero>     hero;
	t_hero_keyword_replacer   freed_message;
	t_hero_keyword_replacer   unfreed;
	t_owned_ptr<t_army_array> armies;
	i32                       army_count;
	i32                       i;
	i32                       j;
	t_army*                   army;

	armies.reset(get_adjacent_armies());
	army_count = armies->size();
	i = m_prisoner_list.size();
	while (i--)
	{
		i32       player_number = m_prisoner_list[i].player_number;
		t_player& player = get_map()->get_player(player_number);

		i32 player_team = player.get_team();

		if (team != player_team)
			continue;

		bool is_placed;

		if (player.is_eliminated())
			player_number = get_owner_number();
		hero = m_prisoner_list[i].hero;
		if (get_owner_number() == player_number && can_add_hero())
		{
			add(hero, k_any_slot);
			is_placed = true;
		}
		else
		{
			bool is_added;

			if (armies->size() != 0)
			{
				bool found = false;

				for (j = 0; j < armies->size(); j++)
				{
					army = (*armies)[j].get();
					if (player_number != army->get_owner_number())
						continue;
					if (army->can_add_hero())
					{
						army->add(hero, k_any_slot);
						found = true;
						break;
					}
				}
				is_added = found;
			}
			else
				is_added = false;
			if (!is_added)
				is_placed = create_nearby_army_with_hero(armies.get(), adventure_map, this, player_number, hero);
			else
				is_placed = true;
		}
		if (is_placed)
		{
			freed_message.add_hero(hero);
			hero->set_imprisoned(false);
			m_prisoner_list.erase(m_prisoner_list.begin() + i);
			some_freed = true;
		}
		else
		{
			unfreed.add_hero(hero);
			some_unfreed = true;
		}
	}
	if ((some_freed || some_unfreed) && !our_player->is_computer() && our_player->is_local())
	{
		t_counted_ptr<t_basic_dialog> dialog;
		std::string                   text;

		if (some_freed)
		{
			freed_message.add_keyword("%town_name", get_name());
			text = freed_message(k_free_prisoner_text);
		}
		if (some_unfreed)
		{
			if (!text.empty())
				text += k_unfreed_prisoner_separator;
			unfreed.add_keyword("%town_name", get_name());
			text += unfreed(k_unfreed_prisoner_text);
		}
		dialog = new t_basic_dialog(NULL);
		dialog->set_text(text);
		dialog->add_ok_button();
		dialog->open();

		t_sound_cache music = get_music_playing();

		stop_music();
		get_dialog_sound(k_dialog_sound_thieves_guild)->play(get_sound_volume());
		dialog->run_modal();
		play_music(music);
	}
	for (i = army_count; i < armies->size(); i++)
	{
		(*armies)[i]->trigger_events();
		if (m_map->is_game_over())
			return;
	}
}

t_army_array* t_town::get_adjacent_armies()
{
	t_adventure_map*     map = get_map();
	t_level_map_point_2d position = m_map->get_object_pos(m_map_id);
	t_level_map_point_2d point;
	t_map_point_2d       size = get_footprint().get_size();
	t_map_point_2d       cell;
	t_map_point_2d       offset;
	t_army_array*        result = new t_army_array;
	t_direction          direction;

	for (cell.row = 0; cell.row < size.row; cell.row++)
	{
		for (cell.column = 0; cell.column < size.column; cell.column++)
		{
			for (direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
			{
				offset = get_direction_offset(direction);
				point = position + cell + offset;
				if (!map->is_valid(point))
					continue;

				t_adventure_tile const& tile = map->get_adv_tile(t_level_map_point_2d(point, position.level));
				i32                     i = tile.get_intersecting_object_count();

				while (i != 0)
				{
					i--;

					i32                 id = tile.get_intersecting_object_id(i);
					t_adventure_object& object = map->get_adv_object(id);
					t_army*             army = dynamic_cast<t_army*>(&object);

					if (army != NULL)
						result->push_back(army);
				}
			}
		}
	}
	return result;
}

// Retail bug: the grail building of Might promises more growth for the player's other Strongholds.
// It gives it to the player's towns of every kind.
i32 t_town::get_growth(t_town_building building) const
{
	t_player* owner = get_owner(); // Never read
	i32       growth;

	if (building == k_building_creature_portal)
	{
		growth = k_weekly_portal_experience * k_population_scale / get_traits(m_portal_creature).experience;
		return growth;
	}

	t_creature_type creature = get_traits(m_type, building).creature;

	growth = get_traits(creature).growth * k_population_scale;

	i32 bonus = get_nobility_bonus();

	if (has(k_building_breeding_pit))
		bonus += 50;
	if (has(k_building_grail) && m_type == k_town_might)
		bonus += 100;
	else if (gets_global_grail_effects(k_town_might))
		bonus += 25;
	growth = growth * (bonus + 100) / 100;
	return growth;
}

// Never called.
i32 t_town::get_growth(t_creature_type creature) const
{
	t_creature_traits const& traits = get_traits(creature);

	if (traits.alignment != m_type)
		return 0;

	t_town_building building = traits.dwelling;
	i32             dwelling = building - k_building_dwelling_1;

	assert(dwelling >= 0 && dwelling < k_dwelling_count);
	if (!has(building))
		return 0;
	return get_growth(building);
}

static t_external_string const k_text_weekly_growth_title("town_weekly_growth_title.misc");
static t_external_string const k_text_base_growth("town_base_growth.misc");
static t_external_string const k_text_nobility_growth("town_nobility_growth.misc");
static t_external_string const k_text_building_growth("town_building_growth.misc");
static t_external_string const k_text_icon_label("town_icon_label.misc");

// Whether a number of creatures is so small, and so far from a whole number, that
// its first decimal counts.
//
//      part of a creature    0     0.05                        0.95    1
//                            +------+----------------------------+------+
//                            |  no  |  yes, up to 5 creatures    |  no  |
//                            +------+----------------------------+------+
static bool number_needs_decimal(i32 population)
{
	i32 const k_maximum_population = 5 * k_population_scale;
	i32 const k_minimum_fraction = k_population_scale / 20;
	i32 const k_maximum_fraction = k_population_scale - k_population_scale / 20;

	if (population > k_maximum_population)
		return false;

	i32 fraction = population % k_population_scale;

	return fraction >= k_minimum_fraction && fraction <= k_maximum_fraction;
}

void t_town::display_growth_breakdown_window(t_town_building building, t_window* window)
{
	bool            needs_decimal = false;
	t_player*       owner = get_owner(); // Never read: the game calls get_owner() and drops the result
	std::string     building_name;
	t_creature_type creature;
	t_hero const*   hero;
	i32             base_growth;
	i32             skill_growth;
	i32             breeding_growth;
	i32             grail_growth;
	i32             total_growth;

	if (building == k_building_creature_portal)
	{
		creature = m_portal_creature;
		base_growth = k_weekly_portal_experience * k_population_scale / get_traits(creature).experience;
		needs_decimal = number_needs_decimal(base_growth);
		skill_growth = 0;
		breeding_growth = 0;
		grail_growth = 0;
		total_growth = base_growth;
	}
	else
	{
		i32 growth;
		i32 previous_growth;

		creature = get_traits(m_type, building).creature;
		base_growth = get_traits(creature).growth * k_population_scale;
		growth = base_growth;
		previous_growth = growth;
		hero = get_best_nobility_hero();
		if (hero != NULL)
		{
			i32 power = hero->get_skill_power(k_skill_nobility);

			growth = growth * (power + 100) / 100;
			skill_growth = growth - previous_growth;
			needs_decimal = needs_decimal || number_needs_decimal(skill_growth);
			previous_growth = growth;
		}
		else
			skill_growth = 0;
		if (has(k_building_breeding_pit))
		{
			growth += base_growth / 2;
			breeding_growth = growth - previous_growth;
			needs_decimal = needs_decimal || number_needs_decimal(breeding_growth);
			previous_growth = growth;
		}
		else
			breeding_growth = 0;
		if (gets_global_grail_effects(k_town_might))
		{
			if (has(k_building_grail) && m_type == k_town_might)
				growth += base_growth;
			else
				growth += base_growth / 4;
			grail_growth = growth - previous_growth;
			building_name = get_traits(k_town_might, k_building_grail).name;
			needs_decimal = needs_decimal || number_needs_decimal(grail_growth);
			previous_growth = growth;
		}
		else
			grail_growth = 0;
		total_growth = growth;
	}
	assert(get_growth(building) == total_growth);

	std::string       title;
	std::string       text;
	std::string       label;
	char const*       format = needs_decimal ? "%.1lf" : "%.0lf";
	t_creature_traits creature_traits = get_traits(creature);

	title = replace_keywords(k_text_weekly_growth_title, "%Creature", creature_traits.name);
	text = replace_keywords(k_text_base_growth, "%growth", format_string(format, double(base_growth) / k_population_scale));
	if (skill_growth != 0)
	{
		text += "\n";
		text += replace_keywords(k_text_nobility_growth, "%growth",
                           format_string(format, double(skill_growth) / k_population_scale), "%skill_name",
                           ::get_name(t_skill(k_skill_nobility, hero->get_skill(k_skill_nobility))), "%hero_name",
                           hero->get_name(false));
	}
	if (breeding_growth != 0)
	{
		t_building_traits const& building_traits = get_traits(m_type, k_building_breeding_pit);

		text += "\n";
		text += replace_keywords(k_text_building_growth, "%growth",
                           format_string(format, double(breeding_growth) / k_population_scale), "%Building",
                           building_traits.name);
	}
	if (grail_growth != 0)
	{
		text += "\n";
		text += replace_keywords(k_text_building_growth, "%growth",
                           format_string(format, double(grail_growth) / k_population_scale), "%Building", building_name);
	}

	double growth = double(total_growth) / k_population_scale;

	label = replace_keywords(k_text_icon_label, "%growth", format_string(format, growth), "%creatures",
                          growth > 1.0 ? creature_traits.plural_name : creature_traits.name);

	t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(window);

	dialog->set_title(title);
	dialog->set_text(text);
	dialog->add_ok_button();
	dialog->add_creature_icon(creature, label, "");
	dialog->set_default_result(t_basic_dialog::k_result_ok);
	dialog->open();
	dialog->run_modal();
}

// Never called.
void t_town::display_growth_breakdown_window(t_creature_type type, t_window* window)
{
	t_creature_traits const& traits = get_traits(type);

	if (traits.alignment != m_type)
		return;

	t_town_building building = traits.dwelling;
	i32             dwelling = building - k_building_dwelling_1;

	assert(dwelling >= 0 && dwelling < k_dwelling_count);
	display_growth_breakdown_window(building, window);
}

i32 t_town::get_portal_population() const
{
	if (!has(k_building_creature_portal))
		return 0;
	return m_portal_experience / get_traits(m_portal_creature).experience;
}

void t_town::preprocess_new_day()
{
	t_town_building building;

	if (get_owner_number() >= 0)
	{
		if (m_building_delay > 0)
			m_building_delay--;
		for (building = k_building_dwelling_1; building <= k_building_dwelling_8; enum_incr(building))
		{
			if (!has(building))
				continue;

			i32 growth = get_growth(building) / k_days_in_week;

			m_population[building - k_building_dwelling_1] += growth;
		}
		if (has(k_building_treasury))
		{
			i32 gold = get_owner()->get_funds()[k_gold];

			gold = get_owner()->get_fractional_funds()[k_gold] + (gold << 8);

			float income = gold * k_daily_interest;

			income += 0.5;
			m_last_treasury_bonus = income;
		}
	}
}

static i32 get_creature_count(t_creature_array const& army, t_creature_type type)
{
	i32 result = 0;
	i32 i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (army[i].get_number() == 0)
			continue;
		if (army[i].get_creature_type() != type)
			continue;
		result += army[i].get_number();
	}
	return result;
}

// A town without an owner: creatures move from the dwellings to the garrison until it has about
// twice as many as still wait. The dwellings are not filled while the town has no owner
// (preprocess_new_day), only the creature portal is.
void t_town::neutral_growth()
{
	t_town_building building;

	for (building = k_building_dwelling_1; building <= k_building_dwelling_8; enum_incr(building))
	{
		if (!has(building))
			continue;

		t_creature_type creature = get_traits(m_type, building).creature;

		if (!can_add(creature))
			continue;

		i32 count = get_creature_count(*this, creature);
		i32 amount = (m_population[building - k_building_dwelling_1] * 2 / k_population_scale - count) / 3;

		if (amount <= 0)
			continue;
		add(creature, amount);
		m_population[building - k_building_dwelling_1] -= amount * k_population_scale;
	}
	if (has(k_building_creature_portal))
	{
		std::vector<t_creature_type> const& types = get_portal_creature_types();

		if (!can_add(m_portal_creature) || m_map->get_day() % 10 == 0)
		{
			i32 count = 0;
			i32 i;

			i = types.size();
			while (i--)
			{
				if (can_add(types[i]))
					count++;
			}
			if (count == 0)
				return;
			count = random(count);
			i = types.size();
			while (i--)
			{
				if (can_add(types[i]) && --count < 0)
				{
					m_portal_creature = types[i];
					break;
				}
			}
		}
		if (!can_add(m_portal_creature))
			return;

		t_creature_traits const& traits = get_traits(m_portal_creature);
		i32                      count = get_creature_count(*this, m_portal_creature);
		i32                      available = m_portal_experience / traits.experience;
		i32                      amount = (available * 2 - count) / 3;

		if (amount > 0)
		{
			m_portal_experience -= amount * traits.experience;
			add(m_portal_creature, amount);
		}
	}
}

// A night in the town: the dead heroes live again, the wounds heal, and the spell points come back.
// restored and maximum are in percent of the hero's maximum.
static void give_spell_points(t_creature_array& army, i32 restored, i32 maximum)
{
	i32 i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero* hero = army[i].get_hero();

		if (hero == NULL)
			continue;
		if (hero->is_dead())
			hero->set_dead(false);
		hero->set_wounds(0);
		if (restored == 0)
			continue;

		i32 limit = hero->get_maximum_spell_points() * maximum / 100;
		i32 points = limit * restored / 100 + hero->get_spell_points();

		if (limit < points)
			points = limit;
		if (points > hero->get_spell_points())
			hero->set_spell_points(points);
	}
}

// The armies of the same team at the gates of the town rest as if they were in it.
static void aid_adjacent_armies(t_town* town, i32 restored, i32 maximum)
{
	t_adventure_map*     map = town->get_map();
	t_footprint const&   footprint = town->get_footprint();
	t_level_map_point_2d position = town->get_position();
	t_level_map_point_2d point;
	t_map_point_2d       cell;
	t_map_point_2d       corner; // Unused
	t_map_point_2d       size = footprint.get_size();
	t_map_point_2d       offset;
	t_player*            owner = town->get_owner();
	t_direction          direction;

	for (cell.row = 0; cell.row < size.row; cell.row++)
	{
		for (cell.column = 0; cell.column < size.column; cell.column++)
		{
			if (!footprint.is_trigger_cell(cell))
				continue;
			for (direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
			{
				offset = get_direction_offset(direction);
				point = position + cell + offset;
				if (!map->is_valid(point))
					continue;

				t_adventure_tile const& tile = map->get_adv_tile(point);
				bool                    on_bridge = tile.has_ramp();
				i32 const*              trigger = tile.triggers_begin(on_bridge);
				i32 const*              end = tile.triggers_end(on_bridge);

				for (; trigger != end; trigger++)
				{
					t_army* army = dynamic_cast<t_army*>(&map->get_adv_object(*trigger));

					if (army == NULL)
						continue;
					if (army->is_boat())
						continue;
					if (!same_team(owner, army->get_owner()))
						continue;
					give_spell_points(*army, restored, maximum);
				}
			}
		}
	}
}

void t_town::process_new_day()
{
	t_creature_array::process_new_day(false);
	t_owned_adv_object::process_new_day();
	if (m_tavern_delay > 0)
		m_tavern_delay--;
	if (m_mana_vortex_delay > 0)
		m_mana_vortex_delay--;

	i32 restored = 0;
	i32 maximum; // has no value if a town of Order has no mage guild, but then nothing is restored

	if (m_type == k_town_order && gets_global_grail_effects(k_town_order))
	{
		if (has(k_building_mage_guild_5))
		{
			restored = 100;
			maximum = 200;
		}
		else if (has(k_building_mage_guild_4))
		{
			restored = 100;
			maximum = 175;
		}
		else if (has(k_building_mage_guild_3))
		{
			restored = 100;
			maximum = 150;
		}
		else if (has(k_building_mage_guild_2))
		{
			restored = 100;
			maximum = 125;
		}
		else if (has(k_building_mage_guild_1))
		{
			restored = 100;
			maximum = 100;
		}
	}
	else
	{
		maximum = 100;
		if (has(k_building_mage_guild_1))
			restored = 100;
	}
	give_spell_points(*this, restored, maximum);
	aid_adjacent_armies(this, restored, maximum);
	if (has(k_building_creature_portal))
		m_portal_experience += k_daily_portal_experience;
	if (get_owner_number() < 0)
	{
		neutral_growth();
		return;
	}
	get_owner()->gain(k_gold, get_gold_production());
	if (has(k_building_treasury))
		get_owner()->fractional_gain(k_gold, m_last_treasury_bonus);
}

i32 t_town::get_gold_production() const
{
	i32 result;

	if (has(k_building_city_hall))
		result = k_city_hall_gold;
	else if (has(k_building_town_hall))
		result = k_town_hall_gold;
	else
		result = k_village_hall_gold;
	if (has(k_building_grail))
		result += k_grail_gold;
	return result;
}

void t_town::destroy()
{
	if (is_on_map())
	{
		if (get_owner_number() >= 0)
			get_owner()->remove_town(this);
		m_map->remove(this);
	}
	t_abstract_town::destroy();
}

// Retail bug: the loop ends one hall behind the best one. So a town that can come to a city hall
// counts as a village, one that can come to a town hall as a city, and a village as a town.
void t_town::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_owned_adv_object::place(map, point);
	set_terrain();
	setup_flag_color();
	if (get_owner_number() >= 0)
		get_owner()->add_town(this);
	if (m_single_use_id == k_no_single_use_id
     && (has(k_building_grove) || has(k_building_arena) || has(k_building_academy)))
		m_single_use_id = map.get_new_single_use_id();
	if (m_training_grounds_id == k_no_single_use_id && has(k_building_training_grounds))
		m_training_grounds_id = map.get_new_single_use_id();

	t_town_building hall = k_building_village_hall;
	i32             income;

	while (is_enabled(hall) && hall <= k_building_city_hall)
		enum_incr(hall);
	if (hall == k_building_city_hall)
		income = k_city_hall_gold;
	else if (hall == k_building_town_hall)
		income = k_town_hall_gold;
	else
		income = k_village_hall_gold;
	map.add_to_total_income(income);
	map.add(this);
}

void t_town::set_start_buildings()
{
	if (has(k_building_fort))
	{
		create_building(k_building_dwelling_1);
		create_building(k_building_dwelling_2);
		if (get_player_color() != k_player_gray && m_type != k_town_might)
			create_building(k_building_mage_guild_1);
	}
	else
		create_building(random(k_building_dwelling_1, k_building_dwelling_2));
	if (get_player_color() != k_player_gray)
		create_building(k_building_tavern);
}

void t_town::set_start_creatures()
{
	if (has(k_building_fort))
	{
		if (get_player_color() == k_player_gray)
			add_start_creature(*this, m_type, random(k_building_dwelling_3, k_building_dwelling_4));
		add_start_creature(*this, m_type, k_building_dwelling_1);
		add_start_creature(*this, m_type, k_building_dwelling_2);
	}
	else if (get_player_color() == k_player_gray)
	{
		add_start_creature(*this, m_type, k_building_dwelling_1);
		add_start_creature(*this, m_type, k_building_dwelling_2);
	}
	else
		add_start_creature(*this, m_type, random(k_building_dwelling_1, k_building_dwelling_2));
}

void t_town::set_start_population()
{
	t_town_building building;

	for (building = k_building_dwelling_1; building <= k_building_dwelling_8; enum_incr(building))
	{
		if (!has(building))
			m_population[building - k_building_dwelling_1] = 0;
		else
		{
			t_creature_type creature = get_traits(m_type, building).creature;

			m_population[building - k_building_dwelling_1] = get_traits(creature).growth * k_population_scale;
		}
	}
	m_portal_experience = k_weekly_portal_experience;
}

bool t_town::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	t_skill_set required_skills;
	t_skill_set excluded_skills;
	bool        has_custom_garrison;
	bool        has_custom_buildings;
	bool        has_custom_school_skills;
	i32         version = get<u16>(stream);

	if (version < 0 || version > k_map_version)
		return false;
	m_temp_read_from_map_data = std::unique_ptr<t_temp_read_from_map_data>(new t_temp_read_from_map_data);
	if (version >= k_town_map_version_with_spells)
	{
		if (!::read(stream, m_temp_read_from_map_data->required_spells)
      || !::read(stream, m_temp_read_from_map_data->potential_spells)
      || !read_map_data(stream, handler, has_custom_garrison, has_custom_buildings, has_custom_school_skills,
                        m_temp_read_from_map_data->allowed_skills, m_temp_read_from_map_data->required_skills))
			return false;
	}
	else
	{
		m_temp_read_from_map_data->required_spells = k_town_default_required_spells;
		m_temp_read_from_map_data->potential_spells = k_town_default_potential_spells;
		if (!read_map_data(stream, handler, has_custom_garrison, has_custom_buildings, has_custom_school_skills,
                     m_temp_read_from_map_data->allowed_skills, m_temp_read_from_map_data->required_skills, version))
			return false;
	}
	if (!has_custom_buildings)
		set_start_buildings();
	if (!has_custom_garrison)
		set_start_creatures();
	m_buildings.set(k_building_village_hall);
	m_buildings.set(k_building_prison);
	set_start_population();
	if (!has_custom_school_skills)
	{
		m_temp_read_from_map_data->allowed_skills.set();
		m_temp_read_from_map_data->required_skills.reset();
	}

	t_skill_set const& possible_skills = get_possible_town_school_skills(get_type());

	m_temp_read_from_map_data->allowed_skills &= possible_skills;
	m_temp_read_from_map_data->required_skills &= possible_skills;
	m_last_treasury_bonus = 0;
	m_mana_vortex_delay = 0;
	visit_town(this);
	return true;
}

bool t_town::preplacement(t_adventure_map& map, i32 pass)
{
	i32 i;

	if (pass == k_first_preplacement_pass)
	{
		if (m_name_is_custom)
			map.add_mapped_name(get_name(), this);
		for (i = 0; i < m_prisoner_list.size(); i++)
		{
			t_counted_ptr<t_hero> hero = m_prisoner_list[i].hero;

			if (hero->was_named_by_map())
				map.add_mapped_name(hero->get_name(false), hero);
		}
	}
	return t_abstract_town::preplacement(map, pass);
}

void t_town::set_owner(i32 player_number)
{
	if (get_owner() != NULL)
		get_owner()->remove_town(this);
	t_abstract_town::set_owner(player_number);
	if (get_owner() != NULL)
		get_owner()->add_town(this);
	t_adventure_map* map = get_map();

#if HOMM4_FIX_BUGS
	// A town of Order that changes hands comes to a Great Library, or brings its own.
	if (map != 0)
		update_spells_of_order_towns(true);
#endif
	if (map != NULL && map->get_current_player().is_local())
		process_timed_events(*get_map(), false);
	m_last_treasury_bonus = 0;
}

void t_town::remove_mage_guilds()
{
	t_town_building building;

	if (m_type != k_town_might)
		return;
	for (building = k_building_mage_guild_1; building <= k_building_library_2; enum_incr(building))
	{
		m_legal_buildings.reset(building);
		m_buildings.reset(building);
	}
}

void t_town::initialize(t_adventure_map& map)
{
	t_abstract_town::initialize(map);
	if (get_owner_number() >= 0)
		get_owner()->add_town(this);
	remove_mage_guilds();
	if (m_temp_read_from_map_data.get() != NULL)
	{
		create_spells(m_temp_read_from_map_data->required_spells, m_temp_read_from_map_data->potential_spells, map);
		setup_school_skills(m_temp_read_from_map_data->allowed_skills, m_temp_read_from_map_data->required_skills,
                      map.get_allowed_skills());
		m_temp_read_from_map_data.reset();
	}
	assert(m_school_skills.empty() || get_type() == k_town_order || get_type() == k_town_life);
	assert(m_spells.empty() || get_type() != k_town_might);
	update_spells();
#if HOMM4_FIX_BUGS
	update_spells_of_order_towns(false);
#endif
	if (m_legal_buildings[k_building_shipyard])
	{
		t_adv_map_point point;

		if (!find_new_ship_position(point, true))
			m_legal_buildings.reset(k_building_shipyard);
	}
	if (m_map != NULL)
		m_map->cache_adventure_object_state(this);
}

void t_town::update_state()
{
	t_owned_adv_object::update_state();
	update_model();
}

bool t_town::update_model()
{
	t_town_image_level level = get_castle_level();
	t_two_way_facing   facing = static_cast<t_two_way_facing>(get_minor_subtype());
	char const*        model_name = get_town_model_name(m_type, level, facing);
	bool               result;

	if (platform::stricmp(model_name, get_model_name().c_str()) == 0)
		result = false;
	else
	{
		t_float_object float_object(this);

		set_model(model_name);
		result = true;
	}
	if (m_map != NULL)
		m_map->record_update_event(this, result);
	return result;
}

void add_spell(t_spell spell, std::vector<t_guild_spell>& spells, std::bitset<k_spell_count>& chosen_spells,
               t_adventure_map& map)
{
	t_guild_spell guild_spell;

	assert(spell >= 0 && spell < k_spell_count);
	assert(is_teachable(spell));
	assert(!chosen_spells[spell]);
	guild_spell.spell = spell;
	guild_spell.is_available = false;
	spells.push_back(guild_spell);
	chosen_spells[spell] = true;
	map.increment_spell_count(spell);
}

inline void add_random_spell(std::vector<t_guild_spell>& spells, std::bitset<k_spell_count>& possible_spells,
                             std::bitset<k_spell_count>& chosen_spells, t_adventure_map& map)
{
	i32     choice = random(possible_spells.count());
	t_spell spell;

	for (spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (!possible_spells[spell])
			continue;
		if (choice-- == 0)
			break;
	}
	add_spell(spell, spells, chosen_spells, map);
}

static bool select_new_spell(std::vector<t_guild_spell>& spells, std::bitset<k_spell_count>& chosen_spells,
                             std::bitset<k_spell_count> const& possible_spells, t_adventure_map& map)
{
	std::bitset<k_spell_count> available_spells = possible_spells;

	available_spells &= ~chosen_spells;
	if (available_spells.none())
		return false;
	available_spells = map.select_spells(available_spells);
	add_random_spell(spells, available_spells, chosen_spells, map);
	return true;
}

// One of the important spells, when the town has none of them yet.
static bool add_high_priority_spell(std::vector<t_guild_spell>& spells, std::bitset<k_spell_count>& chosen_spells,
                                    std::bitset<k_spell_count> const& possible_spells, t_adventure_map& map)
{
	std::bitset<k_spell_count> important_spells;
	t_spell                    spell;

	for (spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (!possible_spells[spell] || !is_high_priority(spell))
			continue;
		if (chosen_spells[spell])
			return false;
		important_spells[spell] = true;
	}
	if (important_spells.none())
		return false;
	add_random_spell(spells, important_spells, chosen_spells, map);
	return true;
}

static void get_spells_of_level(std::bitset<k_spell_count>& result, t_town_type alignment, i32 level)
{
	t_spell spell;

	for (spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
		result[spell] = get_spell_alignment(spell) == alignment && get_spell_level(spell) == level
		                && is_teachable(spell);
}

// Fills the mage guild: first the spells that the town must have, then those that it may have and
// that the map allows. When they are not enough, it takes those that the map forbids, then any.
void t_town::create_spells(std::bitset<k_spell_count> const& required_spells,
                           std::bitset<k_spell_count> const& potential_spells, t_adventure_map& map)
{
	assert(m_spells.empty());
	if (m_type == k_town_might)
		return;

	std::bitset<k_spell_count> const& map_spells = map.get_allowed_spells();
	std::bitset<k_spell_count>        chosen_spells;
	std::vector<t_guild_spell>        spells;
	i32                               level;
	t_town_type                       alignment;
	t_spell                           spell;

	chosen_spells.reset();
	for (level = 1; level <= k_spell_level_count; level++)
	{
		for (alignment = k_town_life; alignment < k_town_might; enum_incr(alignment))
		{
			t_alignment_relationship relationship = get_alignment_relationship(m_type, alignment);

			if (relationship > k_alignment_adjacent)
				continue;

			i32 count = get_mage_guild_spell_count(level, relationship == k_alignment_adjacent);

			for (spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
			{
				if (!required_spells[spell] || get_spell_alignment(spell) != alignment || get_spell_level(spell) != level)
					continue;
				add_spell(spell, spells, chosen_spells, map);
				if (--count == 0)
					break;
			}
			assert(count >= 0);

			std::bitset<k_spell_count> possible_spells;
			std::bitset<k_spell_count> candidates;

			get_spells_of_level(possible_spells, alignment, level);
			candidates = possible_spells;
			candidates &= potential_spells;
			candidates &= map_spells;
			if (count > 0 && add_high_priority_spell(spells, chosen_spells, candidates, map))
				count--;
			while (count)
			{
				if (!select_new_spell(spells, chosen_spells, candidates, map))
					break;
				count--;
			}
			if (count)
			{
				candidates = possible_spells;
				candidates &= potential_spells;
				while (count)
				{
					if (!select_new_spell(spells, chosen_spells, candidates, map))
						break;
					count--;
				}
				while (count)
				{
					if (!select_new_spell(spells, chosen_spells, possible_spells, map))
						break;
					count--;
				}
			}
		}
	}
	m_spells.swap(spells);
}

t_town_type t_town::get_library_type(t_town_building building) const
{
	if (building >= k_building_library_1 && building <= k_building_library_2)
		return k_library_types[m_type][building - k_building_library_1];
	if (building >= k_building_mage_guild_1 && building <= k_building_mage_guild_5)
		return m_type;
	assert(false);
	return k_town_neutral;
}

void t_town::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	run_army_info_window(&get_garrison(), frame);
}

// Retail bug: the Great Library, the grail building of Order, opens all levels in every town of
// Order that the player has, but it is asked only here, and only create_building() and initialize()
// come here. So another town gets its spells no sooner than something is built there.
void t_town::update_spells()
{
	bool has_library[k_town_type_count];
	i32  level;
	i32  i;

	if (m_type == k_town_might)
		return;
	if (m_temp_read_from_map_data.get() != NULL)
		return;
	assert(!m_spells.empty());
	for (level = k_spell_level_count; level > 0; level--)
	{
		if (has(static_cast<t_town_building>(k_building_mage_guild_1 + level - 1)))
			break;
	}
	if (level == 0)
		return;
	if (m_type == k_town_order && gets_global_grail_effects(k_town_order))
		level = k_spell_level_count;
	memset(has_library, 0, sizeof(has_library));
	has_library[m_type] = true;
	for (i = 0; i < k_library_count; i++)
	{
		if (has(static_cast<t_town_building>(k_building_library_1 + i)))
			has_library[get_library_type(static_cast<t_town_building>(k_building_library_1 + i))] = true;
	}
	for (i = 0; i < m_spells.size(); i++)
	{
		if (get_spell_level(m_spells[i].spell) > level)
			continue;
		if (!has_library[get_spell_alignment(m_spells[i].spell)])
			continue;
		m_spells[i].is_available = true;
	}
}

#if HOMM4_FIX_BUGS
// The Great Library opens all levels in every town of Order that its owner has. update_spells()
// asks for it, so the other towns are told when the Library is built or a town changes hands, and
// when a map begins with the Library in a town that comes after them. The heroes in the garrisons
// learn the new spells as those of a town do when something is built there, but not when the map
// begins: no garrison learns then.
void t_town::update_spells_of_order_towns(bool teach)
{
	t_player* owner = get_owner();

	if (m_type != k_town_order || owner == 0 || !owner->gets_global_grail_effects(k_town_order))
		return;

	t_town_list* towns = owner->get_towns();

	for (t_town_list::iterator i = towns->begin(); i != towns->end(); i++)
	{
		t_town* town = i->get();

		if (town->m_type != k_town_order || town->m_spells.empty())
			continue;
		town->update_spells();
		if (teach)
			town->learn_spells(town);
	}
}
#endif

// The skills that the seminary or the university of the town teaches.
void t_town::setup_school_skills(t_skill_set allowed_skills, t_skill_set required_skills, t_skill_set map_skills)
{
	i32 i = 0;

	m_school_skills.clear();

	t_skill_set possible_skills = get_possible_town_school_skills(get_type());

	if (possible_skills.none())
		return;
	allowed_skills &= possible_skills;
	required_skills &= possible_skills;
	map_skills &= possible_skills;

	t_skill_set preferred_skills = allowed_skills & map_skills;

	while (i < k_school_skill_count && possible_skills.any())
	{
		t_skill_set const* skills;

		if (required_skills.any())
			skills = &required_skills;
		else if (preferred_skills.any())
			skills = &preferred_skills;
		else if (allowed_skills.any())
			skills = &allowed_skills;
		else if (map_skills.any())
			skills = &map_skills;
		else
			skills = &possible_skills;

		u32 choice = random(skills->count());
		t_skill_type skill = k_skill_tactics;

		while (!skills->test(skill))
			enum_incr(skill);
		while (choice != 0)
		{
			enum_incr(skill);
			while (!skills->test(skill))
				enum_incr(skill);
			choice--;
		}
		m_school_skills.push_back(skill);
		required_skills[skill] = false;
		allowed_skills[skill] = false;
		preferred_skills[skill] = false;
		map_skills[skill] = false;
		possible_skills[skill] = false;
		i++;
	}
	assert(required_skills.none());
	assert(i == 4);
}

bool t_town::write(std::streambuf& stream) const
{
	i32 i;

	t_abstract_town::write(stream);
	::write(stream, m_population, sizeof(m_population));
	put(stream, m_terrain);
	put<u8>(stream, m_spells.size());
	for (i = 0; i < m_spells.size(); i++)
		::write(stream, &m_spells[i], sizeof(m_spells[i]));
	put<i16>(stream, m_portal_creature);
	put(stream, m_portal_experience);
	put<u8>(stream, m_tavern_delay);
	put<u8>(stream, m_school_skills.size());
	for (i = 0; i < m_school_skills.size(); i++)
		put<u8>(stream, m_school_skills[i]);
	assert(!has(k_building_grove) || !has(k_building_arena));
	assert(!has(k_building_grove) || !has(k_building_academy));
	assert(!has(k_building_arena) || !has(k_building_academy));
	if (has(k_building_grove) || has(k_building_arena) || has(k_building_academy))
		put(stream, m_single_use_id);
	if (has(k_building_training_grounds))
		put(stream, m_training_grounds_id);
	put<u8>(stream, m_prisoner_list.size());
	for (i = 0; i < m_prisoner_list.size(); i++)
	{
		put(stream, m_prisoner_list[i].player_number);
		m_prisoner_list[i].hero->write(stream);
	}
	put(stream, m_last_treasury_bonus);
	put<u8>(stream, m_mana_vortex_delay);
	put<u8>(stream, m_building_delay);
	return true;
}

i32 t_town::get_version() const
{
	return k_version;
}

// Ours, not proven: braces round both arms of each `if` with `else`.
bool t_town::read(std::streambuf& stream, t_qualified_adv_object_type const& type, i32 version)
{
	i32           count;
	i32           i;
	t_guild_spell spell;

	init();
	t_abstract_town::read(stream, type, version);
	::read(stream, m_population, sizeof(m_population));
	if (version < k_version_with_finer_population)
	{
		// The unit was 1/256 of a creature.
		for (i = 0; i < k_dwelling_count; i++)
		{
			if (m_population[i] < 0)
				return false;
			m_population[i] = static_cast<u32>(m_population[i] * k_population_scale) >> 8;
		}
	}
	m_terrain = get<t_terrain_type>(stream);
	count = get<u8>(stream);
	m_spells.clear();
	while (count--)
	{
		::read(stream, &spell, sizeof(spell));
		m_spells.push_back(spell);
	}
	if (version < k_version_with_creature_portal)
	{
		m_portal_creature = k_creature_waspwort;
		if (has(k_building_creature_portal))
			m_portal_experience = k_start_portal_experience;
	}
	else
	{
		m_portal_creature = static_cast<t_creature_type>(get<i16>(stream));
		m_portal_experience = get<i32>(stream);
	}
	if (version < k_version_with_tavern_delay)
	{
		m_tavern_delay = 0;
	}
	else
	{
		m_tavern_delay = get<u8>(stream);
	}
	if (version < k_version_with_school_skills)
	{
		// The seminary of Life and the university of Order each had their own skills.
		std::vector<t_skill_type> seminary_skills;
		bool                      has_seminary_skills;

		if (version < k_version_with_seminary_skills)
		{
			has_seminary_skills = false;
		}
		else
		{
			has_seminary_skills = true;
			count = get<u8>(stream);
			seminary_skills.reserve(count);
			while (count--)
				seminary_skills.push_back(static_cast<t_skill_type>(get<u8>(stream)));
		}

		std::vector<t_skill_type> university_skills;
		bool                      has_university_skills;

		if (version < k_version_with_university_skills)
		{
			has_university_skills = false;
		}
		else
		{
			has_university_skills = true;
			count = get<u8>(stream);
			university_skills.reserve(count);
			while (count--)
				university_skills.push_back(static_cast<t_skill_type>(get<u8>(stream)));
		}
		if (get_type() == k_town_life || get_type() == k_town_order)
		{
			bool needs_skills;

			if (get_type() == k_town_life)
			{
				needs_skills = !has_seminary_skills;
			}
			else
			{
				needs_skills = !has_university_skills;
			}
			if (needs_skills)
			{
				t_skill_set allowed_skills;
				t_skill_set required_skills;
				t_skill_set map_skills;

				allowed_skills.set();
				map_skills.set();
				setup_school_skills(allowed_skills, required_skills, map_skills);
			}
			else if (get_type() == k_town_life)
			{
				m_school_skills = seminary_skills;
			}
			else
			{
				m_school_skills = university_skills;
			}
		}
	}
	else
	{
		count = get<u8>(stream);
		m_school_skills.reserve(count);
		while (count--)
			m_school_skills.push_back(static_cast<t_skill_type>(get<u8>(stream)));
	}
	assert(!has(k_building_grove) || !has(k_building_arena));
	assert(!has(k_building_grove) || !has(k_building_academy));
	assert(!has(k_building_arena) || !has(k_building_academy));
	if (version < k_version_with_single_use_ids)
	{
		m_single_use_id = k_no_single_use_id;
		m_training_grounds_id = k_no_single_use_id;
	}
	else
	{
		if (has(k_building_grove) || has(k_building_arena) || has(k_building_academy))
			m_single_use_id = get<i32>(stream);
		if (has(k_building_training_grounds))
			m_training_grounds_id = get<i32>(stream);
	}
	if (version == k_first_version_with_unused_flag || version == k_last_version_with_unused_flag)
	{
		bool unused = get<bool>(stream); // Never read: only these two versions have it
	}
	if (version < k_version_with_prisoners)
	{
		m_prisoner_list.clear();
	}
	else
	{
		count = get<u8>(stream);
		m_prisoner_list.clear();
		while (count--)
		{
			t_town_prisoner prisoner;
			t_hero*         hero = new t_hero;

			prisoner.hero = hero;
			prisoner.player_number = get<i32>(stream);
			prisoner.hero->read(stream);
			m_prisoner_list.push_back(prisoner);
		}
	}
	if (version < k_version_with_treasury_income)
	{
		m_last_treasury_bonus = 0;
	}
	else
	{
		m_last_treasury_bonus = get<u32>(stream);
	}
	if (version < k_version_with_mana_vortex_delay)
	{
		m_mana_vortex_delay = 0;
	}
	else
	{
		m_mana_vortex_delay = get<u8>(stream);
	}
	if (version < k_version_with_building_delay)
	{
		m_building_delay = 0;
	}
	else
	{
		m_building_delay = get<u8>(stream);
	}
	remove_mage_guilds();
	return true;
}

void t_town::execute_script(t_town_scriptable_event event, t_army* army)
{
	assert(event >= 0 && event < k_town_scriptable_event_count && m_built_in_events[event] != NULL);

	t_counted_ptr<t_ownable_built_in_event>& trigger = m_built_in_events[event];

	if (!trigger->ownership_test(get_owner()))
		return;

	t_adventure_frame* frame = get_adventure_frame();

	trigger->execute_effects(get_map()->get_current_player(), frame);
	frame->update();

	t_abstract_script_action const& script = trigger->get_script();

	t_adv_map_point map_position = army->get_position();
	script.execute(t_script_context_town(get_map(), this, this, army, army->get_owner(), &map_position, this));
	if (get_map()->is_game_over())
		return;
	frame->update();
	post_execute_validate(this);
	post_execute_validate(army);
	if (t_abstract_script_action::pending_removal())
	{
		t_abstract_script_action::clear_removal();
		trigger = new t_ownable_built_in_event;
	}
	get_map()->process_continuous_events(frame);
	if (get_map()->is_game_over())
		return;
	frame->update();
}

// Retail bug: the owner must be the player whose day begins, so the events for "no player" of a
// town that nobody owns never run.
bool t_town::process_timed_events(t_adventure_map& map, bool new_day)
{
	bool result = false;
	i32  count = m_timed_events.size();
	i32  i;

	for (i = 0; i < count; i++)
	{
		t_counted_ptr<t_ownable_timed_event>& event = m_timed_events[i];

		if (event->is_active_on_day(map.get_day()) && &map.get_current_player() == get_owner()
      && event->ownership_test(get_owner()))
		{
			if (new_day || !event->has_executed())
			{
				t_counted_ptr<t_adventure_frame> frame = get_adventure_frame();

				result = true;
				event->set_execution_flag();
				event->execute_effects(map.get_current_player(), frame);
				if (frame)
					frame->update();

				t_abstract_script_action const& script = event->get_script();

				t_adv_map_point map_position = get_position();
				script.execute(t_script_context_town(&map, this, this, NULL, NULL, &map_position, this));
				if (map.is_game_over())
					return false;
				if (frame)
					frame->update();
				post_execute_validate(this);
				if (t_abstract_script_action::pending_removal())
				{
					t_abstract_script_action::clear_removal();
					event = new t_ownable_timed_event;
				}
			}
		}
		else if (new_day)
			event->clear_execution_flag();
	}
	for (i = 0; i < k_size; i++)
	{
		t_hero* hero = (*this)[i].get_hero();

		t_adv_map_point map_position = get_position();
		if (hero != NULL && hero->process_timed_events(map, this, get_owner(), &map_position, new_day))
			result = true;
	}
	return result;
}

bool t_town::process_continuous_events(t_adventure_map& map)
{
	bool result = false;
	i32  count = m_continuous_events.size();
	i32  i;

	for (i = 0; i < count; i++)
	{
		t_counted_ptr<t_ownable_continuous_event>& event = m_continuous_events[i];

		if (!event->get_run_only_during_owners_turn() || &map.get_current_player() == get_owner())
		{
			if (event->ownership_test(get_owner()))
			{
				result = true;

				t_abstract_script_action const& script = event->get_script();

				t_adv_map_point map_position = get_position();
				script.execute(t_script_context_town(&map, this, this, NULL, NULL, &map_position, this));
				if (map.is_game_over())
					return false;
				get_adventure_frame()->update();
				post_execute_validate(this);
				if (t_abstract_script_action::pending_removal())
				{
					t_abstract_script_action::clear_removal();
					event = new t_ownable_continuous_event;
				}
			}
		}
	}
	for (i = 0; i < k_size; i++)
	{
		t_hero* hero = (*this)[i].get_hero();

		t_adv_map_point map_position = get_position();
		if (hero != NULL && hero->process_continuous_events(map, &get_garrison(), get_owner(), &map_position))
			result = true;
	}
	return result;
}

bool t_town::process_triggerable_events(t_adventure_map& map, std::string const& name)
{
	bool result = false;
	i32  count = m_triggerable_events.size();
	i32  i;

	for (i = 0; i < count; i++)
	{
		t_counted_ptr<t_ownable_triggerable_event>& event = m_triggerable_events[i];

		if (string_insensitive_compare(event->get_name(), name) == 0 && event->ownership_test(get_owner()))
		{
			result = true;
			event->execute_effects(map.get_current_player(), get_adventure_frame());
			get_adventure_frame()->update();

			t_abstract_script_action const& script = event->get_script();

			t_adv_map_point map_position = get_position();
			script.execute(t_script_context_town(&map, this, this, NULL, NULL, &map_position, this));
			if (map.is_game_over())
				return false;
			get_adventure_frame()->update();
			post_execute_validate(this);
			if (t_abstract_script_action::pending_removal())
			{
				t_abstract_script_action::clear_removal();
				event = new t_ownable_triggerable_event;
			}
		}
	}
	for (i = 0; i < k_size; i++)
	{
		t_hero* hero = (*this)[i].get_hero();

		t_adv_map_point map_position = get_position();
		if (hero != NULL && hero->process_triggerable_events(map, name, this, get_owner(), &map_position))
			result = true;
	}
	return result;
}

static bool find_new_ship_position(t_adventure_map const* map, t_adv_map_point& result, t_map_rect_2d const& rect,
                                   bool ignore_objects)
{
	for (result.row = rect.top(); result.row < rect.bottom(); result.row++)
	{
		for (result.column = rect.left(); result.column < rect.right(); result.column++)
		{
			if (map->can_place_new_boat(result, ignore_objects))
				return true;
		}
	}
	return false;
}

// A free place for a boat, at most three cells from the town.
bool t_town::find_new_ship_position(t_adv_map_point& result, bool ignore_objects) const
{
	t_map_rect_2d   rect;
	t_adv_map_point position = get_position();
	t_map_point_2d  size = get_footprint().get_size();

	result.level = get_position().level;
	result.on_bridge = false;
	rect.top_left.row = position.row + size.row;
	rect.top_left.column = position.column - 3;
	rect.bottom_right.row = rect.top_left.row + 3;
	rect.bottom_right.column = position.column + size.column + 3;
	if (::find_new_ship_position(m_map, result, rect, ignore_objects))
		return true;
	rect.top_left.row = position.row - 3;
	rect.top_left.column = position.column + size.column;
	rect.bottom_right.row = position.row + size.row;
	rect.bottom_right.column = rect.top_left.column + 3;
	if (::find_new_ship_position(m_map, result, rect, ignore_objects))
		return true;
	rect.top_left.row = position.row;
	rect.top_left.column = position.column - 3;
	rect.bottom_right.row = position.row + size.row;
	rect.bottom_right.column = position.column;
	if (::find_new_ship_position(m_map, result, rect, ignore_objects))
		return true;
	rect.top_left.row = position.row - 3;
	rect.top_left.column = position.column - 3;
	rect.bottom_right.row = position.row;
	rect.bottom_right.column = position.column + size.column;
	if (::find_new_ship_position(m_map, result, rect, ignore_objects))
		return true;
	return false;
}

static void add_pathing_destinations(t_adventure_map const* map, i32 level, t_adventure_path_point const& point,
                                     t_adventure_path_finder& finder, t_map_rect_2d const& rect)
{
	t_adv_map_point destination;

	destination.on_bridge = false;
	destination.level = level;
	for (destination.row = rect.top(); destination.row < rect.bottom(); destination.row++)
	{
		for (destination.column = rect.left(); destination.column < rect.right(); destination.column++)
		{
			if (map->can_place_new_boat(destination, false))
				finder.push(destination, point, point.movement_left, 0, 0, k_army_path_at_sea);
		}
	}
}

// An army can go on by ship from a town with a shipyard. The computer also thinks of the ships that
// it could build after it has taken the town.
//
// Retail bug: it does so for an army without a hero, too, which cannot take a town. A shipyard asks
// for the hero (t_adv_shipyard::pathing_destination_query).
void t_town::pathing_destination_query(t_adventure_path_point const& point, t_adventure_path_finder& finder) const
{
	if (!has(k_building_shipyard))
		return;

	t_path_search_type type = finder.get_path_type();

	if (type == k_path_search_destinations)
	{
		if (!same_team(get_owner(), finder.get_army()->get_owner()))
		{
#if HOMM4_FIX_BUGS
			// Without a hero the army cannot take the town, as a shipyard knows.
			if (finder.get_army()->get_living_hero_count() == 0)
				return;
#endif
			t_adventure_tile& tile = get_map()->get_adv_tile(point); // Never read: only get_map() is called
			t_adv_map_point   position;

			position.on_bridge = false;
			if (find_new_ship_position(position, false))
				finder.push(position, point, point.movement_left, 0, get_ai()->get_ship_construction_barrier(),
                k_army_path_at_sea);
		}
	}
	else if (type == k_path_search_caravan)
	{
		if (point.state != k_army_path_on_land)
			return;
		if (!same_team(finder.get_army()->get_owner(), get_owner()))
			return;

		t_map_rect_2d        rect;
		t_level_map_point_2d position = get_position();
		t_map_point_2d       size = get_footprint().get_size();

		rect.top_left.row = position.row + size.row;
		rect.top_left.column = position.column - 3;
		rect.bottom_right.row = rect.top_left.row + 3;
		rect.bottom_right.column = position.column + size.column + 3;
		add_pathing_destinations(m_map, position.level, point, finder, rect);
		rect.top_left.row = position.row - 3;
		rect.top_left.column = position.column + size.column;
		rect.bottom_right.row = position.row + size.row;
		rect.bottom_right.column = rect.top_left.column + 3;
		add_pathing_destinations(m_map, position.level, point, finder, rect);
		rect.top_left.row = position.row;
		rect.top_left.column = position.column - 3;
		rect.bottom_right.row = position.row + size.row;
		rect.bottom_right.column = position.column;
		add_pathing_destinations(m_map, position.level, point, finder, rect);
		rect.top_left.row = position.row - 3;
		rect.top_left.column = position.column - 3;
		rect.bottom_right.row = position.row;
		rect.bottom_right.column = position.column + size.column;
		add_pathing_destinations(m_map, position.level, point, finder, rect);
	}
}

// Retail bug: the player whose turn it is gets the ship, which can be an ally of the owner.
bool t_town::build_ship() const
{
	t_adv_map_point position;

	if (!find_new_ship_position(position, false))
		return false;

	t_counted_ptr<t_army> ship;

	ship = new t_army(m_type);
	ship->set_owner(get_map()->get_current_player_number());
	ship->place(*get_map(), position);

	t_adventure_frame* frame = get_adventure_frame();

	frame->reset_pathfinder();
	frame->update();
	return true;
}

void t_town::add_prisoner(t_town_prisoner* prisoner)
{
	prisoner->hero->set_imprisoned(true);
	m_prisoner_list.push_back(*prisoner);
}

void t_town::read_postplacement(t_adventure_map& map)
{
	i32 i;

	t_abstract_town::read_postplacement(map);
	if (m_name_is_custom)
		map.add_mapped_name(get_name(), this);
	for (i = 0; i < m_prisoner_list.size(); i++)
	{
		t_counted_ptr<t_hero> hero = m_prisoner_list[i].hero;

		if (hero->was_named_by_map())
			map.add_mapped_name(hero->get_name(false), hero);
	}
}

void t_town::use_up_mana_vortex()
{
	m_mana_vortex_delay = k_days_in_week;
}

static t_external_string const k_arrived_caravan_killed_both_victor("caravan_arrived.killed_both_victor");
static t_external_string const k_arrived_caravan_killed_both_loser("caravan_arrived.killed_both_loser");
static t_external_string const k_arrived_caravan_killed_heroes_victor("caravan_arrived.killed_heroes_victor");
static t_external_string const k_arrived_caravan_killed_heroes_loser("caravan_arrived.killed_heroes_loser");
static t_external_string const k_arrived_caravan_killed_creatures_victor("caravan_arrived.killed_creatures_victor");
static t_external_string const k_arrived_caravan_killed_creatures_loser("caravan_arrived.killed_creatures_loser");

namespace
{
struct t_caravaning_hero
{
	t_caravaning_hero(t_counted_ptr<t_hero> new_hero, t_counted_ptr<t_caravan> new_caravan)
		: hero(new_hero), caravan(new_caravan)
	{
	}

	t_counted_ptr<t_hero>    hero;
	t_counted_ptr<t_caravan> caravan;
};
} // namespace

// The caravans of other teams that wait in the town fall to the army that has taken it: the
// creatures die, and the heroes become prisoners.
void t_town::kill_arrived_caravans(t_army* army)
{
	std::vector<t_caravaning_hero> heroes;
	bool                           killed_creatures = false;
	std::set<t_player*>            losers;
	t_caravan_set                  caravans = m_map->get_caravans();
	t_caravan_set::iterator        caravan;
	i32                            i;

	for (caravan = caravans.get_lower_bound_of_destination(this);
      caravan != caravans.end() && (*caravan)->get_destination().get() == this; caravan++)
	{
		if (!(*caravan)->has_arrived())
			continue;
		if (!same_team((*caravan)->get_owner(), get_owner()))
		{
			losers.insert((*caravan)->get_owner());

			t_creature_array* creatures = (*caravan).get();

			for (i = 0; i < t_creature_array::k_size; i++)
			{
				t_creature* creature = (*creatures)[i].get_creature();
				t_hero*     captured_hero = (*creatures)[i].get_hero();

				if (creature != NULL)
					killed_creatures = true;
				else if (captured_hero != NULL)
				{
					heroes.push_back(t_caravaning_hero(captured_hero, *caravan));

					t_town_prisoner prisoner;

					prisoner.hero = captured_hero;
					prisoner.player_number = (*caravan)->get_owner_number();
					add_prisoner(&prisoner);
				}
			}
			m_map->remove_caravan(*caravan);
			(*caravan)->get_owner()->remove((*caravan).get());
		}
	}

	bool                                     victor_is_local = get_owner() != NULL && !get_owner()->is_computer()
	                                                          && get_owner()->is_local();
	bool                                     loser_is_local = false;
	std::vector<t_caravaning_hero>::iterator hero;

	if (!victor_is_local)
	{
		std::set<t_player*>::const_iterator loser;

		for (loser = losers.begin(); !loser_is_local && loser != losers.end(); loser++)
		{
			if (!(*loser)->is_computer() && (*loser)->is_local())
				loser_is_local = true;
		}
	}
	if (killed_creatures || !heroes.empty())
	{
		if (victor_is_local || loser_is_local)
		{
			std::string             text;
			t_hero_keyword_replacer replacer;

			replacer.add_keyword("%town", get_name());
			if (!heroes.empty())
			{
				for (hero = heroes.begin(); hero != heroes.end(); hero++)
					replacer.add_hero(hero->hero);
				if (killed_creatures)
				{
					if (victor_is_local)
						text = replacer(k_arrived_caravan_killed_both_victor);
					else
						text = replacer(k_arrived_caravan_killed_both_loser);
				}
				else
				{
					if (victor_is_local)
						text = replacer(k_arrived_caravan_killed_heroes_victor);
					else
						text = replacer(k_arrived_caravan_killed_heroes_loser);
				}
			}
			else
			{
				if (victor_is_local)
					text = replacer(k_arrived_caravan_killed_creatures_victor);
				else
					text = replacer(k_arrived_caravan_killed_creatures_loser);
			}
			ok_dialog(text);
		}

		std::set<t_player*>::const_iterator loser;

		for (loser = losers.begin(); loser != losers.end(); loser++)
		{
			if ((*loser)->is_computer() || (*loser)->is_local())
				continue;
			try
			{
				bool                             failed = false;
				t_counted_ptr<t_network_message> message = new t_network_message(k_message_caravans_killed);

				if (!write_string16(*message, get_name()))
					failed = true;
				put(*message, killed_creatures);
				put<u16>(*message, heroes.size());
				for (hero = heroes.begin(); hero != heroes.end(); hero++)
				{
					if (!hero->hero->write(*message))
						failed = true;
				}
				if (!failed)
					get_network_manager()->send((*loser)->get_network_id(), message);
			}
			catch (std::exception& error)
			{
				DEBUG_MESSAGE(error.what());
			}
		}
	}

	t_counted_ptr<t_adventure_map> map = get_map();

	for (hero = heroes.begin(); hero != heroes.end(); hero++)
	{
		t_adv_map_point position = army->get_position();

		t_script_context_hero context(map.get(), hero->hero, hero->caravan.get(), hero->caravan->get_owner(), army, get_owner(),
                                &position);

		hero->hero->execute_script(k_hero_event_lose_combat, context);
		if (map->is_game_over())
			return;
	}
}

// Another player has killed caravans of the local player.
void receive_killed_caravans(t_network_message* message)
{
	try
	{
		t_hero_keyword_replacer replacer;
		std::string             town_name;
		std::string             text;

		if (!read_string16(*message, town_name))
			return;

		bool           killed_creatures = get<bool>(*message);
		u16 count = get<u16>(*message);
		bool           killed_heroes = count > 0;

		while (count != 0)
		{
			t_counted_ptr<t_hero> hero = new t_hero;

			if (!hero->read(*message))
				return;
			replacer.add_hero(hero);
			count--;
		}
		replacer.add_keyword("%town", town_name);
		if (killed_heroes)
		{
			if (killed_creatures)
				text = replacer(k_arrived_caravan_killed_both_loser);
			else
				text = replacer(k_arrived_caravan_killed_heroes_loser);
		}
		else
			text = replacer(k_arrived_caravan_killed_creatures_loser);
		ok_dialog(text);
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
	}
}

static t_external_string const k_caravan_incoming_warning_singular_today("caravan.incoming_warning_singular_today");
static t_external_string const k_caravan_incoming_warning_singular_tomorrow("caravan.incoming_warning_singular_tomorrow");
static t_external_string const k_caravan_incoming_warning_singular_future("caravan.incoming_warning_singular_future");
static t_external_string const k_caravan_incoming_warning_plural_today("caravan.incoming_warning_plural_today");
static t_external_string const k_caravan_incoming_warning_plural_tomorrow("caravan.incoming_warning_plural_tomorrow");
static t_external_string const k_caravan_incoming_warning_plural_future("caravan.incoming_warning_plural_future");

// Tells the player about the caravans of others that are on their way to the town.
void t_town::warn_of_approaching_caravans()
{
	t_player* owner = get_owner();

	if (owner != NULL && owner->is_local() && !owner->is_computer())
	{
		t_caravan_set const&          caravans = m_map->get_caravans();
		t_caravan_set::const_iterator i;
		i32                           count = 0;
		i32                           day = std::numeric_limits<i32>::max();

		for (i = caravans.get_lower_bound_of_destination(this); i != caravans.end() && (*i)->get_destination().get() == this; i++)
		{
			if ((*i)->get_owner() != owner)
			{
				count++;
				if ((*i)->get_arrival_day() < day)
					day = (*i)->get_arrival_day();
			}
		}
		if (count != 0)
		{
			std::string text;

			if (count == 1)
			{
				if (day == m_map->get_day())
					text = replace_keywords(k_caravan_incoming_warning_singular_today, "%town", get_name());
				else if (day == m_map->get_day() + 1)
					text = replace_keywords(k_caravan_incoming_warning_singular_tomorrow, "%town", get_name());
				else
				{
					assert(day > m_map->get_day());
					text = replace_keywords(k_caravan_incoming_warning_singular_future, "%town", get_name(), "%days",
                             format_string("%d", day - m_map->get_day()));
				}
			}
			else
			{
				if (day == m_map->get_day())
					text = replace_keywords(k_caravan_incoming_warning_plural_today, "%town", get_name(), "%count", format_string("%d", count));
				else if (day == m_map->get_day() + 1)
					text = replace_keywords(k_caravan_incoming_warning_plural_tomorrow, "%town", get_name(), "%count", format_string("%d", count));
				else
				{
					assert(day > m_map->get_day());
					text = replace_keywords(k_caravan_incoming_warning_plural_future, "%town", get_name(), "%count", format_string("%d", count), "%days",
                             format_string("%d", day - m_map->get_day()));
				}
			}
			ok_dialog(text);
		}
	}
}

bool t_town::get_virtual_position(t_adv_map_point& result) const
{
	if (find_adjacent_space(result, get_garrison()))
	{
		result.on_bridge = false;
		return true;
	}
	return false;
}

t_ai_town_data_cache* t_town::get_ai_town_data_cache() const
{
	return m_ai_town_data_cache.get();
}

// What a visit of the army is worth: for the owner the defense and the dead heroes that come back
// to life, for others the town.
float t_town::ai_value(t_adventure_ai const& ai, t_creature_array const& army, i32 move_cost) const
{
	float     value = 0;
	t_player* owner = get_owner();
	t_player* army_owner = army.get_owner();

	if (owner == NULL || owner != army_owner)
	{
		if (owner != NULL && army_owner != NULL && owner->get_team() == army_owner->get_team())
			return 0;
		if (army.get_living_hero_count() == 0)
			return 0;
		if (get_garrison().empty() || ai.impending_defeat())
			return k_ai_town_value;

		float result = value_of_combat(&army, &get_garrison());

		if (result >= 0)
			result = k_ai_town_value;
		return result;
	}

	bool has_dead_heroes = false;
	i32  i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (army[i].get_const_hero() != NULL && army[i].is_dead())
		{
			value += army[i].get_const_hero()->ai_value_including_dead() * 3.0f;
			has_dead_heroes = true;
		}
	}
	if (has_dead_heroes)
		value += army.ai_value_including_dead() - army.ai_value();
	if (m_ai_town_data_cache->is_threatened() && m_ai_town_data_cache->get_value_drop() >= 1.0f)
	{
		if (owner->get_town_count() == 1)
			value = k_ai_town_value;
		else
			value += k_ai_town_value / owner->get_town_count() + value_of_reinforcement(this, get_garrison(), army);
	}
	else
	{
		float reinforcement = value_of_reinforcement(this, army, get_garrison());

		if (army.ai_value() * 0.25f > reinforcement)
			return reinforcement * 0.05f + value;
		return reinforcement + value;
	}
	return value;
}

// What the buildings of the town have cost, by the standard values of the materials
// or by those of the owner.
float t_town::ai_value(bool for_owner) const
{
	float           result = 0;
	t_town_building building;

	for (building = k_building_village_hall; building < k_town_building_count; enum_incr(building))
	{
		if (has(building))
		{
			t_building_traits const& traits = get_traits(get_type(), building);
			t_material_array         cost = traits.cost;

			if (for_owner)
			{
				get_owner()->get_material_values().adjust_material_values(cost);
				result += cost.get_sum();
			}
			else
			{
				result += cost[k_gold];
				for (i32 i = k_gold + 1; i < k_material_count; i++)
					result += cost[i] * k_material_value[i];
			}
		}
	}
	return result;
}

void t_town::on_begin_turn()
{
	t_creature_array::on_begin_turn();
	t_owned_adv_object::on_begin_turn();
}

void t_town::on_end_turn()
{
	t_creature_array::on_end_turn();
	t_owned_adv_object::on_end_turn();
}

float t_town::ai_activation_value_drop(t_creature_array const& army) const
{
	if (same_team(get_owner(), army.get_owner()) || empty())
		return 0;
	return value_lost_in_combat(&army, this, true);
}

void t_town::apply_building_delay()
{
	t_player* owner = get_owner();

	if (owner != NULL)
		m_building_delay = owner->get_building_delay();
}

bool t_town::select_on_map()
{
	t_adventure_frame* frame = get_adventure_frame();

	if (frame == NULL)
		return false;
	frame->select_town(this, true);
	return true;
}

t_skill_mastery t_town::get_anti_stealth_level() const
{
	return t_creature_array::get_anti_stealth_level();
}

bool t_outpost::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	i32 const k_outpost_map_version = 1;
	i32       version = get<u16>(stream);

	if (version < 0 || version > k_outpost_map_version)
		return false;

	t_player_color color;

	if (version >= 1)
	{
		color = static_cast<t_player_color>(get<u8>(stream));
		if (color < 0 || color >= k_player_color_count)
			return false;
	}
	else
		color = k_player_gray;
	set_player_color(color);
	return true;
}

i32 t_outpost::get_version() const
{
	return 1;
}

bool t_outpost::read(std::streambuf& stream, t_qualified_adv_object_type const& type, i32 version)
{
	if (version < 1)
		return true;
	return t_owned_adv_object::read(stream, type, version);
}
