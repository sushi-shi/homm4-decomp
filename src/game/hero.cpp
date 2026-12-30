#include "precompiled.h"

#include "hero.h"

#include <algorithm>
#include <assert.h>
#include <map>
#include <math.h>

#include "abstract_grail_data_source.h"
#include "abstract_script_action.h"
#include "adv_actor_model.h"
#include "adv_actor_model_cache.h"
#include "adventure_ai.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "adventure_object_global_id.h"
#include "ai_value.h"
#include "adventure_tile.h"
#include "army.h"
#include "artifact_properties.h"
#include "artifact_props.h"
#include "automatic_spells.h"
#include "basic_dialog.h"
#include "combat_actor_model_cache.h"
#include "creature_array.h"
#include "creature_traits.h"
#include "default_artifacts.h"
#include "default_heroes.h"
#include "elements_of.h"
#include "enum_operators.h"
#include "external_string.h"
#include "get_artifact_damage_modifier.h"
#include "carryover_data.h"
#include "hero_class_properties.h"
#include "hero_events.h"
#include "hero_ids.h"
#include "hero_messages.h"
#include "hero_portrait.h"
#include "map_version.h"
#include "missile_type.h"
#include "network_manager.h"
#include "network_message.h"
#include "network_message_processor.h"
#include "offense_type.h"
#include "player.h"
#include "random.h"
#include "replace_keywords.h"
#include "script_targeting.h"
#include "simple_dialog.h"
#include "single_use_object.h"
#include "skill_choice_dialog.h"
#include "skill_properties.h"
#include "sound_cache.h"
#include "spell_properties.h"
#include "spell_set.h"
#include "streambuf_operators.h"
#include "string_insensitive_compare.h"
#include "town.h"
#include "turn_duration_timer.h"

#include "debug_message.h"

static int const k_map_version = k_hero_map_version_with_small_bonuses;
static int const k_max_level = 70;
static int const k_archery_shots = 12;
static int const k_skill_choice_count = 3; // after a new level
static int const k_mining_divisor = 200;   // of k_mining_income

// The versions of a hero in a saved game, by what came with them. t_stack_with_backpack reads the
// number, which counts for a creature as well.
static int const k_version_with_death = 3; // and with the wounds
static int const k_version_with_events = 4;
static int const k_version_with_map_name_flag = 8;
static int const k_version_with_nobility_town = 9; // by its place
static int const k_version_with_event_versions = 10;
static int const k_version_with_nobility_priority = 11;
static int const k_version_with_toughness_offer = 12;
static int const k_version_with_nobility_town_id = 14;
static int const k_version_with_ai_importance = 14;
static int const k_version_with_biography_id = 15;
static int const k_version_with_spellcaster_model = 16;
static int const k_version_with_diplomas = 17;
static int const k_version_with_eluded_armies = 19;
static int const k_version_with_imprisonment = 20;
static int const k_version_with_summoning_points = 21;
static int const k_version_with_experience_limit = 22;
static int const k_version_with_model_names = 23;

DATA_AT(0x00abaeb0)
t_level_map_point_2d const t_hero::k_nobility_town_position_none(-1, -1, -1);
DATA_AT(0x00abaea0)
t_level_map_point_2d const t_hero::k_nobility_town_position_not_in_use(-2, -3, -4); // the town of the hero is known already

// For the choice of a skill, while a player at another computer chooses.
DATA_AT(0x00abae88)
t_external_string const k_waiting_for_remote_player("waiting_for_remote_player");

// By the mastery of the skill, from none.
//
//     index      0      1       2        3       4         5
//     mastery   none  basic  advanced  expert  master  grandmaster
//
// Offense and defense are percent and count for each creature of the army, the others are points.
// Of two heroes in an army only the higher bonus of a kind counts, so they do not add up. The move
// belongs to a combat, where a hero has 2400 points of its own.
DATA_AT(0x00988f70)
extern int const k_tactics_defense_bonus[k_skill_mastery_count + 1] = {0, 10, 20, 30, 40, 50};
DATA_AT(0x00988f88)
extern int const k_tactics_offense_bonus[k_skill_mastery_count + 1] = {0, 10, 20, 30, 40, 50};
DATA_AT(0x00988fa0)
extern int const k_tactics_speed[k_skill_mastery_count + 1] = {0, 1, 2, 3, 4, 5};
DATA_AT(0x00988fb8)
extern int const k_leadership_morale_bonus[k_skill_mastery_count + 1] = {0, 1, 2, 3, 4, 5};
DATA_AT(0x00988fd0)
extern int const k_tactics_move_bonus[k_skill_mastery_count + 1] = {0, 300, 450, 600, 750, 900};
DATA_AT(0x00988fe8)
extern int const k_leadership_luck_bonus[k_skill_mastery_count + 1] = {0, 1, 2, 3, 4, 5};

// The skills that give spell points.
DATA_AT(0x00989000)
static t_skill_type const k_spell_point_skills[] = {k_skill_healing, k_skill_enchantment, k_skill_black,
                                                    k_skill_conjuration, k_skill_herbalism};
static int const          k_spell_point_skill_count = ELEMENTS_OF(k_spell_point_skills);

// The skills that make the spells of an alignment stronger.
DATA_AT(0x00989014)
static t_skill_type const k_spell_power_skills[] = {k_skill_spirit, k_skill_mind, k_skill_demonology, k_skill_pyromancy,
                                                    k_skill_meditation};

DATA_AT(0x00989028)
static int const k_estates_income[k_skill_mastery_count + 1] = {0, 100, 200, 300, 400, 500};
// What a hero with Mining brings, by the material and the mastery. On one day it is
//
//     entry * (level + 9) / k_mining_divisor
//
// so an entry is the yield of a hero of level 1 in twenty days.
//
//                 none  basic  advanced  expert  master  grandmaster
//     gold          0     0       0        0       0         0
//     wood, ore     0     8       8        8      12        16
//     the others    0     0       2        4       5         6
DATA_AT(0x00989040)
static int const k_mining_income[k_material_count][k_skill_mastery_count + 1] = {
	{0, 0, 0,  0,  0,  0 },
	{0, 8, 8,  8,  12, 16},
	{0, 8, 8,  8,  12, 16},
	{0, 0, 2,  4,  5,  6 },
	{0, 0, 2,  4,  5,  6 },
	{0, 0, 2,  4,  5,  6 },
	{0, 0, 2,  4,  5,  6 }
};

// The creatures that Summoning brings to the army, by half of the mastery:
//
//     k_summoned_creatures   mastery
//       0                    basic, advanced   leprechaun, sprite, wolf
//       1                    expert, master    elf, satyr, white tiger
//       2                    grandmaster       air, earth, fire and water elemental
//
// The skill gives points each day, which are kept until they pay for a creature: it costs its
// experience. The creature is drawn from those of the row that the army has room for. If it has
// room for none of them, the row above is tried.
DATA_AT(0x009890e8)
static t_creature_type const k_summoned_creatures_1[] = {k_creature_leprechaun, k_creature_sprite, k_creature_wolf};
DATA_AT(0x009890f4)
static t_creature_type const k_summoned_creatures_2[] = {k_creature_elf, k_creature_satyr, k_creature_white_tiger};
DATA_AT(0x00989100)
static t_creature_type const k_summoned_creatures_3[] = {k_creature_air_elemental, k_creature_earth_elemental,
                                                         k_creature_fire_elemental, k_creature_water_elemental};
DATA_AT(0x00a6e330)
static t_creature_type const* k_summoned_creatures[] = {k_summoned_creatures_1, k_summoned_creatures_2,
                                                        k_summoned_creatures_3};
DATA_AT(0x00a6e33c)
static int k_summoned_creature_counts[] = {3, 3, 4};

DATA_AT(0x00989110)
static int const k_sorcery_bonus[k_skill_mastery_count + 1] = {0, 20, 40, 60, 80, 100};
DATA_AT(0x00989128)
static int const k_seamanship_move_bonus[k_skill_mastery_count + 1] = {100, 125, 150, 200, 250, 300};
DATA_AT(0x00989140)
static int const k_pathfinding_move_bonus[k_skill_mastery_count + 1] = {100, 100, 100, 100, 125, 150};
DATA_AT(0x00989158)
static int const k_pathfinding_cost_reduction[k_skill_mastery_count + 1] = {0, 25, 50, 100, 100, 100};
DATA_AT(0x00989170)
static float const k_toughness_defense[k_skill_mastery_count + 1] = {1, 1.5, 2, 3, 4, 6};
// Retail bug: the text of Grandmaster Melee says 4. Only the Megadragon has a defense that
// shows it.
DATA_AT(0x00989188)
static float const k_combat_defense_reduction[k_skill_mastery_count + 1] = {1, 1.5, 2, 3, 4, 6};
DATA_AT(0x009891a0)
static float const k_archery_defense_reduction[k_skill_mastery_count + 1] = {1, 1, 1.5, 2, 2, 2};
DATA_AT(0x009891b8)
static float const k_combat_offense[k_skill_mastery_count + 1] = {1, 1.5, 2, 3, 4, 4};
DATA_AT(0x009891d0)
static float const k_archery_offense[k_skill_mastery_count + 1] = {0.7f, 1, 1.5, 2, 3, 3};
DATA_AT(0x009891e8)
static int const k_charm_power[k_skill_mastery_count + 1] = {0, 15, 20, 25, 30, 35};
DATA_AT(0x00989200)
static int const k_necromancy_power[k_skill_mastery_count + 1] = {0, 10, 15, 20, 25, 30};
DATA_AT(0x00989218)
static int const k_summoning_power[k_skill_mastery_count + 1] = {0, 10, 20, 30, 40, 50};
DATA_AT(0x00989230)
static int const k_resurrection_power[k_skill_mastery_count + 1] = {0, 20, 30, 40, 45, 50};
DATA_AT(0x00989248)
static int const k_nobility_power[k_skill_mastery_count + 1] = {0, 10, 20, 30, 40, 50};
DATA_AT(0x00989260)
static int const k_magic_resistance[k_skill_mastery_count + 1] = {0, 30, 50, 70, 80, 100};

namespace
{

// The events of the oldest saved games: a script without conditions and effects.
bool read_old_built_in_event(std::streambuf& stream, int script_version, t_ownable_built_in_event& event)
{
	if (!get<unsigned char>(stream))
		return true;

	t_counted_ptr<t_abstract_script_action> script = t_abstract_script_action::reconstruct(stream, script_version);

	if (script.get() == NULL)
		return false;
	event.set_script(script);
	return true;
}

VA(0x00727d60, 0x1b4)
bool read_old_timed_event(std::streambuf& stream, int script_version, t_ownable_timed_event& event)
{
	int  first_occurrence = get<unsigned short>(stream);
	int  recurrence_interval = get<unsigned short>(stream);
	bool has_executed = false;

	if (script_version >= 1)
	{
		get<bool>(stream);
		has_executed = get<bool>(stream);
	}

	t_counted_ptr<t_abstract_script_action> script = t_abstract_script_action::reconstruct(stream, script_version);

	if (script.get() == NULL)
		return false;
	event.set_first_occurrence(first_occurrence);
	event.set_recurrence_interval(recurrence_interval);
	if (has_executed)
		event.set_execution_flag();
	else
		event.clear_execution_flag();
	event.set_script(script);
	return true;
}

} // namespace

namespace
{
// Waits until a player at another computer has chosen a skill.
class t_level_up_listener : private t_network_message_processor
{
public:
	t_level_up_listener(t_window* parent, t_adventure_frame* frame, unsigned long player_id);
	~t_level_up_listener();

	t_basic_dialog* get_dialog() const
	{
		return m_dialog.get();
	}
	t_skill const& get_skill() const
	{
		return m_skill;
	}
	bool has_failed() const
	{
		return m_has_failed;
	}

	virtual bool process_message(t_counted_ptr<t_network_message> message);

private:
	t_skill                         m_skill;
	bool                            m_has_failed;
	unsigned long                   m_player_id;
	t_turn_duration_timer_suspender m_timer_suspender;
	t_counted_ptr<t_basic_dialog>   m_dialog;
};
} // namespace

VA(0x00727f20, 0x148)
t_level_up_listener::t_level_up_listener(t_window* parent, t_adventure_frame* frame, unsigned long player_id)
	: m_has_failed(false), m_player_id(player_id), m_timer_suspender(frame->get_turn_duration_timer())
{
	m_dialog = new t_basic_dialog(parent);
	m_dialog->set_text(k_waiting_for_remote_player);
	m_dialog->open();
	get_network_manager()->add_message_processor(this);
}

VA(0x00728070, 0xf0)
t_level_up_listener::~t_level_up_listener()
{
	get_network_manager()->remove_message_processor(this);
	if (m_dialog->is_open())
		m_dialog->close();
}

VA(0x00728160, 0x14a)
bool t_level_up_listener::process_message(t_counted_ptr<t_network_message> message)
{
	switch (message->get_type())
	{
	case k_message_player_left:
		if (get<unsigned long>(*message) == m_player_id)
		{
			m_has_failed = true;
			m_dialog->close();
		}
		return false;
	case k_message_skill_chosen:
		if (!::read(*message, m_skill))
			m_has_failed = true;
		m_dialog->close();
		return true;
	}
	return false;
}

VA(0x007282b0, 0x1ba)
void t_hero::initialize()
{
	m_ai_player_number = k_no_player_number;
	m_ai_spell_offense = -1;
	m_alignment = k_town_none;
	m_biography_id = k_no_biography;
	m_hero_class = k_hero_class_none;
	m_dead = false;
	m_portrait_id = k_random_portrait;
	m_gender = k_gender_unknown;
	m_last_toughness_offer = 0;
	m_level = 1;
	m_experience = 0;
	m_is_imprisoned = false;
	m_max_experience_flag = false;
	m_nobility_town = NULL;
	m_nobility_town_id = k_no_global_id;
	m_nobility_town_location = k_nobility_town_position_not_in_use;
	m_nobility_priority = 0;
	m_well_recharge_level = 0;
	m_wounds = 0;
	m_sphinx_count = 0;
	m_summoning_points = 0;
	m_named_by_map = false;
	m_uses_spellcaster_model = false;
	m_ai_importance = k_ai_importance_normal;
	std::fill(m_skills, m_skills + k_skill_type_count, k_mastery_none);
	std::fill(m_built_in_events, m_built_in_events + k_hero_scriptable_event_count,
	          t_counted_ptr<t_ownable_built_in_event>(new t_ownable_built_in_event));
}

VA(0x00728470, 0x291)
t_hero::t_hero()
{
	initialize();
}

VA(0x00728960, 0x441)
t_hero::t_hero(t_default_hero const& hero, t_town_type alignment)
{
	initialize();
	m_name = hero.name;
	m_alignment = alignment;
	m_biography = hero.biography;
	m_biography_id = hero.biography_id;
	set_class(hero.hero_class);
	m_portrait_id = hero.portrait_id;
	m_gender = hero.is_male ? k_gender_male : k_gender_female;
	m_uses_spellcaster_model = is_spellcaster(get_class());
	m_custom_ranged_model_name = hero.ranged_model_name;
	m_custom_model_name = hero.model_name;
	if (get_class() < k_hero_class_basic_count)
	{
		std::vector<t_skill> const& skills = get_starting_skills(get_class());

		for (int i = 0; i < skills.size(); i++)
			learn_skill(skills[i]);
	}
	m_spell_points = get_maximum_spell_points();
	m_ai_player_number = k_no_player_number;
	m_ai_spell_offense = 0;
}

// Retail bug: unlike equip(), remove() and the two that read a hero, it does not call
// update_artifact_spells(). So the spells of a book or a scroll that a hero wears into the next map
// of a campaign are missing until the hero puts something on or takes something off.
VA(0x00728db0, 0x6c8)
t_hero::t_hero(t_hero_carryover_data const& data)
{
	initialize();
	m_alignment = data.get_alignment();
	m_name = data.get_name();
	m_named_by_map = data.is_named_by_map();
	m_biography = data.get_biography();
	m_biography_id = data.get_biography_id();
	set_class(data.get_class());
	m_portrait_id = data.get_portrait_id();
	m_gender = data.is_male() ? k_gender_male : k_gender_female;
	m_experience = data.get_experience();
	m_level = get_level(m_experience);
	m_spellbook = data.get_spellbook();
	m_uses_spellcaster_model = data.use_spellcaster_model();
	if (m_biography_id >= 0)
	{
		t_default_hero hero = get_default_hero(m_biography_id);

		m_custom_ranged_model_name = hero.ranged_model_name;
		m_custom_model_name = hero.model_name;
	}
	else
	{
		m_custom_ranged_model_name.erase();
		m_custom_model_name.erase();
	}
	for (t_artifact_slot slot = t_artifact_slot(0); slot < k_artifact_slot_hero_count; enum_incr(slot))
		m_artifacts[slot] = data.get_artifact(slot);

	std::vector<t_artifact> const&          backpack = data.get_backpack();
	std::vector<t_artifact>::const_iterator end = backpack.end();
	std::vector<t_artifact>::const_iterator artifact = backpack.begin();

	// This turns the order around.
	for (; artifact != end; ++artifact)
		add_to_backpack(*artifact, k_front_of_backpack);
	for (t_skill_type skill = t_skill_type(0); skill < k_skill_type_count; enum_incr(skill))
		m_skills[skill] = data.get_mastery(skill);
	for (t_stat_type stat = t_stat_type(0); stat < k_stat_type_count; enum_incr(stat))
	{
		int bonus = data.get_bonus(stat);

		if (bonus != 0)
			add_bonus(stat, bonus);
	}
}

VA(0x00729480, 0x2cd)
t_hero::~t_hero()
{
	clear_nobility_town();
}

VA(0x00729750, 0x21c)
void t_hero::set_class(t_hero_class new_class)
{
	m_hero_class = new_class;
	if (m_hero_class != k_hero_class_none)
		m_hero_class_ability = get_class_ability(new_class);
}

VA(0x00729970, 0x12e)
std::string t_hero::get_name(bool with_article, int count) const
{
	return m_name;
}

VA(0x00729aa0, 0x55)
t_cached_ptr<t_bitmap_layer> t_hero::get_portrait(int size, bool as_living) const
{
	if (!as_living && m_dead)
		return get_dead_portrait(size);
	return get_hero_portrait(m_portrait_id, size);
}

VA(0x00729b00, 0xf3)
std::vector<t_skill> t_hero::get_skills() const
{
	std::vector<t_skill> result;

	for (int i = 0; i < k_skill_type_count; i++)
	{
		if (m_skills[i] > k_mastery_none)
			result.push_back(t_skill(t_skill_type(i), m_skills[i]));
	}
	return result;
}

VA(0x00729c00, 0x113)
t_cached_ptr<t_sound> t_hero::get_sound(t_adv_actor_action_id)
{
	DATA_AT(0x00abae78)
	static t_sound_cache sound("hero horse.walk");

	return sound.get();
}

VA(0x00729d30, 0xf2)
std::vector<t_skill> t_hero::get_primary_skills() const
{
	std::vector<t_skill> result;

	for (t_skill_type skill = t_skill_type(0); skill < k_primary_skill_count; enum_incr(skill))
	{
		if (m_skills[skill] >= k_mastery_basic)
			result.push_back(t_skill(skill, m_skills[skill]));
	}
	return result;
}

VA(0x00729e30, 0x159)
std::vector<t_skill> t_hero::get_upgradable_skills() const
{
	std::vector<t_skill> result;
	t_skill              skill;

	for (skill.type = t_skill_type(0); skill.type < k_skill_type_count; enum_incr(skill.type))
	{
		skill.mastery = m_skills[skill.type];

		t_skill_type primary_skill = get_primary_skill(skill.type); // Dead in retail (never read)

		if (skill.mastery < k_mastery_basic || skill.mastery >= k_mastery_grandmaster)
			continue;
		enum_incr(skill.mastery);
		if (can_learn(skill))
			result.push_back(t_skill(skill));
	}
	return result;
}

VA(0x00729f90, 0x7)
int t_hero::get_spell_points() const
{
	return m_spell_points;
}

bool t_hero::can_add(t_creature_type type) const
{
	return false;
}

bool t_hero::can_add(t_creature_stack const& stack) const
{
	return false;
}

VA(0x00729fa0, 0x33)
bool t_hero::can_cast(t_spell spell) const
{
	return knows_spell(spell) && m_spell_points >= get_spell_cost(spell);
}

VA(0x00729fe0, 0x4)
t_hero const* t_hero::get_const_hero() const
{
	return this;
}

int t_hero::get_number() const
{
	return 1;
}

VA(0x00729ff0, 0x4d)
int t_hero::get_maximum_spell_points() const
{
	int result = 10;

	for (unsigned int i = 0; i < k_spell_point_skill_count; i++)
	{
		t_skill_mastery mastery = m_skills[k_spell_point_skills[i]];

		if (mastery == k_mastery_none)
			continue;
		result += 10 * (mastery + 1);
	}
	result += get_artifact_spell_point_modifier(*this);
	result += m_bonuses[k_stat_maximum_spell_points];
	if (result < 0)
		result = 0;
	return result;
}

VA(0x0072a040, 0x42)
int t_hero::get_damage_low(int level) const
{
	int result = 16;

	result += result * (level - 1) / 10;

	if (is_spell_active(k_spell_strength))
		result += result / 4;
	return result;
}

VA(0x0072a090, 0x47)
int t_hero::get_damage_low() const
{
	return get_damage_low(m_level);
}

VA(0x0072a0e0, 0x47)
int t_hero::get_damage_high(int level) const
{
	int result = 24;

	result += result * (level - 1) / 10;

	if (is_spell_active(k_spell_strength))
		result += (result + 3) / 4;
	return result;
}

VA(0x0072a130, 0x4c)
int t_hero::get_damage_high() const
{
	return get_damage_high(m_level);
}

VA(0x0072a180, 0x6b)
int t_hero::get_hit_points(int level) const
{
	int result = 100;

	result += result * (level - 1) / 10;
	result = result * (get_artifact_health_bonus(*this) + 100) / 100;
	if (is_spell_active(k_spell_health_boost))
		result += (result + 2) >> 2;
	return result;
}

VA(0x0072a1f0, 0x6c)
int t_hero::get_hit_points() const
{
	return get_hit_points(m_level);
}

VA(0x0072a260, 0x6)
int t_hero::get_combat_movement() const
{
	return 2400;
}

VA(0x0072a270, 0x3e)
int t_hero::get_speed() const
{
	int result = 6 + m_bonuses[k_stat_speed] + get_artifact_speed_modifier(*this, k_artifact_target_owner);

	if (is_spell_active(k_spell_speed))
		result += 3;
	if (result < 1)
		return 1;
	return result;
}

VA(0x0072a2b0, 0x31)
int t_hero::compute_scouting_range() const
{
	if (is_dead())
		return 0;
	return get_skill(k_skill_scouting) + get_artifact_scouting_bonus(*this) + 10;
}

VA(0x0072a2f0, 0x38)
int t_hero::get_shots() const
{
	if (m_skills[k_skill_archery] == k_mastery_none && !artifact_gives_ability(*this, k_ability_ranged))
		return 0;
	if (m_skills[k_skill_archery] < k_mastery_grandmaster)
		return k_archery_shots;
	return 2 * k_archery_shots;
}

VA(0x0072a330, 0x1bc)
bool t_hero::equip(t_artifact const& artifact, t_artifact_slot slot)
{
	if (m_artifacts[slot].get_icon() != k_artifact_none)
		return false;
	if (slot == k_artifact_slot_left_hand)
	{
		t_artifact_type right_hand = m_artifacts[k_artifact_slot_right_hand].get_icon();

		if (right_hand != k_artifact_none && get_slot(right_hand) == k_artifact_slot_both_hands)
			return false;
	}
	m_artifacts[slot] = artifact;
	update_artifact_spells();
	return true;
}

VA(0x0072a4f0, 0x1f7)
bool t_hero::equip(t_artifact const& artifact)
{
	t_artifact_slot slot = get_slot(artifact.get_icon());

	if (slot < k_artifact_slot_hero_count)
		return equip(artifact, slot);

	switch (slot)
	{
	case k_artifact_slot_both_hands:
		if (m_artifacts[k_artifact_slot_left_hand].get_icon() != k_artifact_none)
			return false;
		return equip(artifact, k_artifact_slot_right_hand);
	case k_artifact_slot_miscellaneous:
		for (slot = k_artifact_slot_misc_1; slot <= k_artifact_slot_misc_4; enum_incr(slot))
		{
			if (equip(artifact, slot))
				return true;
		}
		return false;
	case k_artifact_slot_ring:
		if (equip(artifact, k_artifact_slot_right_ring))
			return true;
		return equip(artifact, k_artifact_slot_left_ring);
	}
	return false;
}

VA(0x0072a6f0, 0x32)
bool t_hero::add(t_artifact const& artifact, bool equip_it)
{
	if (equip_it && equip(artifact))
		return true;
	return t_stack_with_backpack::add(artifact, equip_it);
}

VA(0x0072a730, 0x40)
bool t_hero::can_learn(t_skill const& skill) const
{
	std::vector<t_skill> const&          requirements = get_requirements(skill);
	std::vector<t_skill>::const_iterator requirement;

	for (requirement = requirements.begin(); requirement != requirements.end(); ++requirement)
	{
		if (m_skills[requirement->type] < requirement->mastery)
			return false;
	}
	return true;
}

VA(0x0072a770, 0xeb)
t_skill t_hero::choose_skill(std::vector<t_skill> const& choices) const
{
	int                                  total = 0;
	int                                  weight;
	std::vector<t_skill>::const_iterator choice;

	for (choice = choices.begin(); choice != choices.end(); ++choice)
	{
		weight = get_skill_weight(get_class(), choice->type);
		if (m_skills[choice->type] > k_mastery_none && weight < 2)
			weight = 2;
		total += weight;
	}
	if (total == 0)
		return t_skill();
	total = random(0, total - 1);
	for (choice = choices.begin(); choice != choices.end(); ++choice)
	{
		weight = get_skill_weight(get_class(), choice->type);
		if (m_skills[choice->type] > k_mastery_none && weight < 2)
			weight = 2;
		total -= weight;
		if (total < 0)
			return *choice;
	}
	return t_skill();
}

VA(0x0072a860, 0x1a)
int t_hero::get_primary_skill_count() const
{
	int result = 0;

	for (t_skill_type i = t_skill_type(0); i < k_primary_skill_count; enum_incr(i))
	{
		if (m_skills[i] >= k_mastery_basic)
			result++;
	}
	return result;
}

VA(0x0072a880, 0x18c)
void t_hero::add_primary_skill(std::vector<t_skill>& choices, t_adventure_map const& map, bool* chosen) const
{
	std::vector<t_skill> skills;
	t_skill              skill;

	for (skill.type = t_skill_type(0); skill.type < k_primary_skill_count; enum_incr(skill.type))
	{
		if (chosen[skill.type])
			continue;
		skill.mastery = t_skill_mastery(get_skill(skill.type) + 1);
		if (skill.mastery != k_mastery_basic || !map.get_allowed_skills()[skill.type])
			continue;
		if (skill.mastery < k_skill_mastery_count && can_learn(skill))
			skills.push_back(skill);
	}
	skill = choose_skill(skills);
	if (skill.type != k_skill_none)
	{
		chosen[skill.type] = true;
		choices.push_back(skill);
	}
}

// Offers one more level of a skill that the hero can learn at once: one of a primary skill that has
// none among the choices yet, and at first one of the class. False if there is none.
//
// Retail bug: a primary skill is drawn, but then its number is not used, and the
// skill comes from all of them.
VA(0x0072b010, 0x44b)
static bool increase_existing_skills(t_hero const& hero, std::vector<t_skill>& choices, t_adventure_map const& map,
                                     bool* chosen)
{
	std::bitset<k_primary_skill_count> not_offered;
	std::bitset<k_primary_skill_count> available;
	std::vector<t_skill>               skills;
	t_skill                            skill;
	int                                i;

	not_offered.set();
	available.reset();
	for (i = 0; i < choices.size(); i++)
		not_offered[get_primary_skill(choices[i].type)] = false;
	for (skill.type = t_skill_type(0); skill.type < k_skill_type_count; enum_incr(skill.type))
	{
		if (chosen[skill.type])
			continue;

		t_skill_type primary_skill = get_primary_skill(skill.type);

		if (hero.get_skill(primary_skill) == k_mastery_none)
			continue;
		skill.mastery = t_skill_mastery(hero.get_skill(skill.type) + 1);
		if (skill.mastery >= k_skill_mastery_count || !hero.can_learn(skill))
			continue;
		if (skill.mastery == k_mastery_basic && !map.get_allowed_skills()[skill.type])
			continue;
		skills.push_back(skill);
		available[primary_skill] = true;
	}
	if (skills.empty())
		return false;
	if (choices.size() < 2)
	{
		std::vector<t_skill> const&        starting_skills = get_starting_skills(hero.get_class());
		std::bitset<k_primary_skill_count> of_class;

		of_class.reset();
		for (i = 0; i < starting_skills.size(); i++)
		{
			if (starting_skills[i].type >= k_primary_skill_count)
				continue;
			of_class[starting_skills[i].type] = true;
		}
		of_class &= available;
		if (of_class.count() > 0)
			available = of_class;
	}
	not_offered &= available;
	if (not_offered.count() > 0)
		available = not_offered;

	int number = random(available.count());

	for (skill.type = t_skill_type(0); skill.type < k_primary_skill_count; enum_incr(skill.type))
	{
		if (!available[skill.type])
			continue;
		if (number-- == 0)
			break;
	}
	i = skills.size();
	while (i--)
	{
		t_skill_type primary_skill = get_primary_skill(skills[i].type);

		if (!available[primary_skill])
			skills.erase(skills.begin() + i);
	}
	assert(!skills.empty());
	skill = skills[random(skills.size())];
	chosen[skill.type] = true;
	choices.push_back(skill);
	return true;
}

// Up to three skills: levels of the skills that the hero has, or a new primary skill. If the hero
// has few levels for its primary skills and only two such skills can grow, the game offers these
// two and does not look for a new one.
VA(0x0072aa10, 0x5fc)
std::vector<t_skill> t_hero::get_skill_choices(t_adventure_map const& map)
{
	std::vector<t_skill> choices;
	std::vector<t_skill> skills;
	t_skill              skill;
	bool                 has_new_skill = false;
	int                  primary_skill_count = 0;
	t_skill_set const&   allowed_skills = map.get_allowed_skills();
	bool                 chosen[k_skill_type_count];

	memset(chosen, 0, sizeof(chosen));

	primary_skill_count = get_primary_skill_count();
	increase_existing_skills(*this, choices, map, chosen);
	increase_existing_skills(*this, choices, map, chosen);
	if (primary_skill_count == k_primary_skill_limit)
		increase_existing_skills(*this, choices, map, chosen);
	if (choices.size() < k_skill_choice_count && !chosen[k_skill_toughness])
	{
		// Combat (toughness here) comes back every third level.
		if (m_skills[k_skill_toughness] < k_mastery_grandmaster
		    && (primary_skill_count < k_primary_skill_limit || get_skill(k_skill_toughness) > k_mastery_none)
		    && m_level >= m_last_toughness_offer + 3 && allowed_skills[k_skill_toughness])
		{
			skill.type = k_skill_toughness;
			skill.mastery = t_skill_mastery(get_skill(k_skill_toughness) + 1);
			chosen[skill.type] = true;
			choices.push_back(skill);
			// Retail bug: the type stands where the mastery is meant, so toughness never
			// counts as a new skill here.
			if (skill.type == k_mastery_basic)
				has_new_skill = true;
		}
	}
	if (choices.size() < k_skill_choice_count)
	{
		int total = 0;

		for (skill.type = t_skill_type(0); skill.type < k_skill_type_count; enum_incr(skill.type))
			total += m_skills[skill.type] + 1;
		if (total / 6 < primary_skill_count)
			increase_existing_skills(*this, choices, map, chosen);
		else if (primary_skill_count < k_primary_skill_limit)
		{
			add_primary_skill(choices, map, chosen);
			has_new_skill = true;
		}
	}
	if (choices.size() >= 2 && !has_new_skill)
		return choices;
	while (choices.size() < k_skill_choice_count)
	{
		skills.clear();
		for (skill.type = t_skill_type(0); skill.type < k_skill_type_count; enum_incr(skill.type))
		{
			if (chosen[skill.type])
				continue;
			skill.mastery = t_skill_mastery(m_skills[skill.type] + 1);
			if (skill.mastery == k_mastery_basic && !map.get_allowed_skills()[skill.type])
				continue;
			if (primary_skill_count >= k_primary_skill_limit && skill.type < k_primary_skill_count
			    && skill.mastery == k_mastery_basic)
				continue;
			if (skill.mastery < k_skill_mastery_count && can_learn(skill))
				skills.push_back(skill);
		}
		skill = choose_skill(skills);
		if (skill.type == k_skill_none)
			break;
		chosen[skill.type] = true;
		choices.push_back(skill);
	}
	while (choices.size() < k_skill_choice_count)
	{
		skills.clear();
		for (skill.type = t_skill_type(0); skill.type < k_skill_type_count; enum_incr(skill.type))
		{
			if (chosen[skill.type])
				continue;
			skill.mastery = t_skill_mastery(m_skills[skill.type] + 1);
			if (skill.mastery == k_mastery_basic && !map.get_allowed_skills()[skill.type])
				continue;
			if (primary_skill_count >= k_primary_skill_limit && skill.type < k_primary_skill_count
			    && skill.mastery == k_mastery_basic)
				continue;
			if (skill.mastery < k_skill_mastery_count && can_learn(skill))
				skills.push_back(skill);
		}
		if (skills.size() == 0)
			break;
		skill = skills[random(skills.size())];
		chosen[skill.type] = true;
		choices.push_back(skill);
	}
	for (int i = 0; i < choices.size(); i++)
	{
		if (choices[i].type == k_skill_toughness)
			m_last_toughness_offer = m_level;
	}
	return choices;
}

VA(0x0072b460, 0x25)
std::string t_hero::get_class_name() const
{
	return ::get_class_name(get_class());
}

// The experience at which each level begins. The first three are given. From there on each step is
// the one before it times 1.2, cut to whole hundreds. get_experience() adds the entries when they
// are asked for.
//
//     index         0     1     2     3     4     5     6      7      8      9
//     level         1     2     3     4     5     6     7      8      9      10
//     experience    0  1000  2000  3200  4600  6200  8100  10300  12900  16000
//     step           1000  1000  1200  1400  1600  1900  2200   2600   3100
DATA_AT(0x00abae68)
static std::vector<int> k_experience_table;

VA(0x0072b4e0, 0xee)
int t_hero::get_experience(int level)
{
	if (level < 2)
		return 0;
	if (level > k_max_level)
		level = k_max_level;
	level--;
	if (k_experience_table.size() < 3)
	{
		k_experience_table.push_back(0);
		k_experience_table.push_back(1000);
		k_experience_table.push_back(2000);
	}
	while (level >= k_experience_table.size())
	{
		int count = k_experience_table.size();
		int last = k_experience_table[count - 1];
		int difference = last - k_experience_table[count - 2];
		int step = int(difference * 0.012);

		step *= 100;
		k_experience_table.push_back(last + step);
	}
	return k_experience_table[level];
}

// The level that belongs to this experience.
int t_hero::get_level(int experience)
{
	int       level = k_experience_table.size();
	int const k_last_level = k_max_level - 1;

	if (level == 0)
		level = 10;
	while (get_experience(level) < experience && k_experience_table.size() < k_last_level)
		level *= 2;

	std::vector<int>::iterator next = std::lower_bound(k_experience_table.begin(), k_experience_table.end(), experience);

	if (*next == experience)
		++next;
	return next - k_experience_table.begin();
}

VA(0x0072b5d0, 0x99)
std::string t_hero::get_class_description() const
{
	std::string description = ::get_class_description(get_class());

	return replace_keywords(description, this);
}

VA(0x0072b670, 0x1a7)
bool t_hero::update_class()
{
	std::vector<t_skill> skills = get_skills();
	t_hero_class         best = get_best_class(skills);

	if (best == get_class())
		return false;

	int weight = get_class_weight(get_class(), skills);
	int new_weight = get_class_weight(best, skills);

	if (new_weight <= weight)
		return false;
	if (best < k_hero_class_basic_count)
		return false;
	set_class(best);
	return true;
}

VA(0x0072b820, 0x40)
bool t_hero::update_class(t_player* player)
{
	if (!update_class())
		return false;
	if (player != NULL)
	{
		if (player->is_local())
			show_new_class(this);
		else
			send_new_class(player, this);
	}
	return true;
}

DATA_AT(0x00abae50)
t_external_string const k_max_level_reached("hero_max_level_reached.misc");
DATA_AT(0x00abae38)
t_external_string const k_max_level_reached_title("hero_max_level_reached_title.misc");

VA(0x0072ba80, 0x131)
void show_max_level_reached(t_hero const& hero, t_window* window)
{
	t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(window);

	dialog->add_experience_icon();

	std::string text = replace_keywords(k_max_level_reached, &hero);

	dialog->set_text(text);
	dialog->add_ok_button();
	dialog->set_title(k_max_level_reached_title);
	dialog->open();
	dialog->run_modal();
}

VA(0x0072bbc0, 0xb4)
void receive_max_level_reached(t_network_message* message, t_window* window)
{
	try
	{
		t_counted_ptr<t_hero> hero = new t_hero;

		if (hero->read(*message))
			show_max_level_reached(*hero, window);
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
	}
}

VA(0x0072bc80, 0x18)
void t_hero::check_level(t_adventure_map const& map, t_adventure_frame* frame, t_player* player)
{
	check_level(map, frame, frame, player);
}

// Chooses when nobody can be asked: for the computer, for the levels that a map gives any hero, and
// for a player who does not answer. Combat (toughness here) and Magic Resistance come first as the
// hero grows; anything else is left to chance.
//
// The level that the hero has before the new one opens the masteries, one after another:
//
//     level          3      6         9       12       15           18      24      30
//     Combat         basic  advanced  expert  master   grandmaster
//     Resistance            basic             advanced              expert  master  grandmaster
static inline t_skill ai_choose_skill(t_hero const& hero, std::vector<t_skill> const& choices)
{
	int i;
	int toughness = hero.get_level() / 3 - 1;

	for (i = 0; i < choices.size(); i++)
	{
		if (choices[i].type == k_skill_toughness && choices[i].mastery <= toughness)
			return choices[i];
	}

	int resistance = hero.get_level() / 6 - 1;

	for (i = 0; i < choices.size(); i++)
	{
		if (choices[i].type == k_skill_resistance && choices[i].mastery <= resistance)
			return choices[i];
	}
	return choices[random(choices.size())];
}

// Retail bug: the health is kept in whole percent. A hero who comes out of a combat with less than
// one percent of the hit points and gains a level there has none left: it is not dead, but takes
// part in no combat until the next day.
//
// Retail bug: only a player who is asked gets the new class here. A hero of the computer keeps the
// class it began with, whatever it learns, and so goes without the gift of the pair. It gets the
// class at an altar, a school, a university or a hut, after a script of the map for its army, or
// when it has passed an army unseen.
VA(0x0072bca0, 0x700)
void t_hero::check_level(t_adventure_map const& map, t_window* window, t_adventure_frame* frame, t_player* player)
{
	int level = get_level(m_experience);

	if (player != NULL && player->has_max_level() && level > player->get_max_level())
		level = player->get_max_level();

	bool ask = player != NULL && !player->is_computer() && window != NULL && frame != NULL && !m_max_experience_flag;

	if (ask && level > m_level && frame->get_map_window() != NULL)
		frame->get_map_window()->halt_movement();
	while (level > m_level)
	{
		t_skill skill;
		bool    choose = false;

		if (ask)
		{
			if (player->is_local())
			{
				t_counted_ptr<t_skill_choice_dialog> dialog;

				dialog = new t_skill_choice_dialog(*this, window, map);
				dialog->run_modal();
				skill = dialog->get_choice();
			}
			else
			{
				try
				{
					t_level_up_listener              listener(window, frame, player->get_network_id());
					t_counted_ptr<t_network_message> message = new t_network_message(k_message_choose_skill);

					if (!write(*message)
					    || !get_network_manager()->send(player->get_network_id(), message))
						choose = true;
					else
					{
						t_basic_dialog* dialog = listener.get_dialog();

						if (dialog->is_open())
							dialog->run_modal();
						if (listener.has_failed())
							choose = true;
						else
							skill = listener.get_skill();
					}
				}
				catch (...)
				{
					choose = true;
				}
			}
		}
		if (!ask || choose)
		{
			std::vector<t_skill> choices = get_skill_choices(map);

			if (choices.empty())
				skill.type = k_skill_none;
			else
				skill = ai_choose_skill(*this, choices);
		}

		int health = (get_hit_points() - get_wounds()) * 100 / get_hit_points();

		m_level++;
		if (skill.type != k_skill_none)
			learn_skill(skill, player, ask);
		set_wounds(get_hit_points() - get_hit_points() * health / 100);
	}
	if (player != NULL && player->has_max_level() && m_experience > get_experience(player->get_max_level()))
	{
		m_experience = get_experience(player->get_max_level());
		if (ask)
		{
			if (player->is_local())
			{
				set_max_experience_flag();
				show_max_level_reached(*this, window);
			}
			else
			{
				set_max_experience_flag();
				try
				{
					t_counted_ptr<t_network_message> message = new t_network_message(k_message_max_level_reached);

					if (write(*message))
						get_network_manager()->send(player->get_network_id(), message);
				}
				catch (...)
				{
				}
			}
		}
	}
}

VA(0x0072c3a0, 0x53)
bool t_hero::can_add_experience(t_player* player) const
{
	if (player != NULL && player->has_max_level() && m_experience >= get_experience(player->get_max_level()))
		return false;
	if (m_experience < get_experience(k_max_level))
		return true;
	return false;
}

VA(0x0072c400, 0x1d)
int t_hero::get_experience_needed_for_next_level() const
{
	return get_experience(m_level + 1) - m_experience;
}

// Evidence: the debug build lacks the function. There these statements stand in
// t_dialog_tree_of_knowledge::buy_clicked, which has the same size and calls with them.
VA(0x0072c420, 0x5f)
int t_hero::add_experience_level()
{
	int level = get_level();
	int experience = get_experience();
	int base = get_experience(level);
	int result;

	if (base <= experience)
		result = get_experience(level + 1) - base;
	else
		result = get_experience(level + 1) - experience;
	add_experience(result);
	return result;
}

VA(0x0072c480, 0x30)
bool t_hero::has_visited(t_single_use_object const& object) const
{
	return has_visited(object.get_single_use_id());
}

VA(0x0072c4b0, 0x2b)
bool t_hero::has_visited(int number) const
{
	if (number >= m_visited.size())
		return false;
	return m_visited[number];
}

VA(0x0072c4e0, 0x202)
void t_hero::set_visited(t_single_use_object const& object, bool visited)
{
	set_visited(object.get_single_use_id(), visited);
}

VA(0x0072c6f0, 0x1f4)
void t_hero::set_visited(int number, bool visited)
{
	if (number >= m_visited.size())
		m_visited.insert(m_visited.end(), number - m_visited.size() + 1, false);
	m_visited[number] = visited;
}

DATA_AT(0x00abae20)
static t_external_string const k_text_he("he.hero");
DATA_AT(0x00abae08)
static t_external_string const k_text_she("she.hero");

VA(0x0072cb10, 0x155)
std::string t_hero::get_pronoun() const
{
	if (is_male())
		return k_text_he;
	return k_text_she;
}

DATA_AT(0x00abadf0)
static t_external_string const k_text_his("his.hero");
DATA_AT(0x00abadd8)
static t_external_string const k_text_her("her.hero");

VA(0x0072ce90, 0x155)
std::string t_hero::get_possessive_pronoun() const
{
	if (is_male())
		return k_text_his;
	return k_text_her;
}

DATA_AT(0x00abadc0)
static t_external_string const k_text_him("him.hero");
// Dead in retail (never used).
DATA_AT(0x00abada8)
static t_external_string const k_text_her_accusative("her.accusative.hero");

// Retail bug: it answers with the possessive form, and k_text_her_accusative is never used.
// In English both are "her".
VA(0x0072d210, 0x155)
std::string t_hero::get_accusative_pronoun() const
{
	if (is_male())
		return k_text_him;
	return k_text_her;
}

DATA_AT(0x00abad90)
static t_external_string const k_text_himself("himself.hero");
DATA_AT(0x00abad78)
static t_external_string const k_text_herself("herself.hero");

VA(0x0072d590, 0x155)
std::string t_hero::get_reflexive_pronoun() const
{
	if (is_male())
		return k_text_himself;
	return k_text_herself;
}

VA(0x0072d6f0, 0x175)
void t_hero::get_income(int day, t_material_array& result) const
{
	if (is_dead())
		return;

	t_material_array artifact_income;

	get_artifact_income(*this, artifact_income);
	result += artifact_income;

	t_skill_mastery estates = m_skills[k_skill_estates];

	result[k_gold] += k_estates_income[estates + 1] * (m_level + 9) / 10;

	t_skill_mastery mining = m_skills[k_skill_mining];

	if (mining > k_mastery_none)
	{
		for (t_material i = k_wood; i < k_material_count; enum_incr(i))
		{
			int amount = k_mining_income[i][mining + 1] * (m_level + 9);

			result[i] += amount / k_mining_divisor;

			int remainder = amount % k_mining_divisor;

			if (remainder == 0)
				continue;

			// The rest comes as one piece on some of the days, and not all
			// materials come on the same day.
			//
			// A hero of level 1 with expert Mining, by the number of the day:
			//
			//     day       1  2  3  4  5  6  7  8  9 10
			//     wood      .  .  #  .  #  .  .  #  .  #
			//     ore       .  #  .  #  .  .  #  .  #  .
			//     crystal   .  .  .  .  #  .  .  .  .  #
			//     sulfur    .  .  .  #  .  .  .  .  #  .
			//     mercury   .  .  #  .  .  .  .  #  .  .
			//     gems      .  #  .  .  .  .  #  .  .  .
			int period = k_mining_divisor / remainder;
			int shifted_day;

			if (i <= k_ore)
				shifted_day = day + period * (i - 1) / 2;
			else
				shifted_day = day + period * (i - 3) / 4;
			if (shifted_day * remainder / k_mining_divisor > (shifted_day - 1) * remainder / k_mining_divisor)
				result[i]++;
		}
	}
}

VA(0x0072d920, 0xf2)
static t_creature_type choose_summoned_creature(t_creature_array& army, int level)
{
	t_creature_type const*       creature = k_summoned_creatures[level];
	std::vector<t_creature_type> choices;
	int                          count = k_summoned_creature_counts[level];

	for (int i = 0; i < count; i++, creature++)
	{
		if (!army.can_add(*creature))
			continue;
		choices.push_back(*creature);
	}
	if (choices.size() == 0)
		return k_creature_none;
	return choices[random(choices.size())];
}

VA(0x0072d870, 0xa5)
void t_hero::do_summoning(t_creature_array& army)
{
	int points = get_skill_power(k_skill_summoning);

	if (points <= 0)
		return;
	m_summoning_points += points;

	int             level = get_skill(k_skill_summoning) / 2;
	t_creature_type type;

	do
	{
		type = choose_summoned_creature(army, level);
		level--;
	} while (level >= 0 && type == k_creature_none);
	if (type == k_creature_none)
		return;

	int cost = get_traits(type).experience;
	int number = m_summoning_points / cost;

	if (number == 0)
		return;
	army.add(type, number);
	m_summoning_points -= number * cost;
}

VA(0x0072da20, 0x114)
void t_hero::process_new_day(t_player* player, bool creatures_grow, t_creature_array* army, int day)
{
	t_creature_stack::process_new_day(player, creatures_grow, army, day);
	assert(m_nobility_town == NULL || m_nobility_town->is_hero_in_nobility_list(this));
	if (m_dead)
		return;
	int hit_points = get_hit_points(); // Dead in retail (never used)
	m_wounds = 0;
	if (player != NULL)
	{
		t_material_array income;

		income.set(0);
		get_income(day, income);
		player->gain(income);
	}
	if (army != NULL)
		do_summoning(*army);

	int maximum = get_maximum_spell_points();

	m_well_recharge_level = 0;
	if (m_spell_points >= maximum)
		return;
	m_spell_points += 2;
	for (int i = 0; i < k_spell_point_skill_count; i++)
	{
		t_skill_mastery mastery = m_skills[k_spell_point_skills[i]];

		if (mastery == k_mastery_none)
			continue;
		m_spell_points += 2 * (mastery + 1);
	}
	m_spell_points += get_artifact_spell_point_recovery(*this);
	if (m_spell_points > maximum)
		m_spell_points = maximum;
}

VA(0x0072db40, 0x43)
void t_hero::learn_spells(t_town const* town)
{
	std::vector<t_guild_spell> const& spells = town->get_spells();

	for (int i = 0; i < spells.size(); i++)
	{
		if (!spells[i].is_available)
			continue;
		learn_spell(spells[i].spell);
	}
}

VA(0x0072db90, 0x7e)
int t_hero::get_spell_power(t_spell spell, t_abstract_grail_data_source const& grail_data, int number) const
{
	t_town_type alignment = get_spell_alignment(spell);
	int         percentage = 0;

	percentage += 20 * (m_skills[k_spell_power_skills[alignment]] + 1);
	if (is_damage(spell))
		percentage += k_sorcery_bonus[m_skills[k_skill_sorcery] + 1];
	percentage += get_artifact_spell_power_modifier(*this, spell);
	percentage += grail_data.get_grail_spell_bonus(alignment);
	return get_basic_spell_power(spell, m_level, percentage + 100);
}

VA(0x0072dc10, 0xa9)
bool t_hero::knows_spell(t_spell spell) const
{
	if (m_scroll_spells.test(spell))
		return true;
	if (!m_spellbook.test(spell) && !m_book_spells.test(spell))
		return false;

	t_town_type alignment = get_spell_alignment(spell);
	int         level = get_spell_level(spell);

	if (m_skills[k_skill_life + alignment] + 1 < level)
		return false;
	return true;
}

VA(0x0072dcc0, 0x64)
bool t_hero::can_learn(t_spell spell) const
{
	if (m_spellbook.test(spell))
		return false;

	t_town_type alignment = get_spell_alignment(spell);
	int         level = get_spell_level(spell);

	return m_skills[k_skill_life + alignment] + 1 >= level;
}

VA(0x0072dd30, 0x92)
bool t_hero::learn_spell(t_spell spell)
{
	if (!can_learn(spell))
		return false;
	m_spellbook.set(spell);
	return true;
}

VA(0x0072ddd0, 0x53)
void t_hero::learn_all_spells_cheat()
{
	for (t_spell i = t_spell(0); i < k_spell_count; enum_incr(i))
	{
		if (is_teachable(i))
			m_spellbook.set(i);
	}
}

VA(0x0072de30, 0x14)
int t_hero::get_spell_cost(t_spell spell) const
{
	return get_artifact_spell_cost(*this, spell);
}

VA(0x0072de50, 0x228)
t_cached_ptr<t_combat_actor_model> t_hero::get_combat_model(double scale) const
{
	bool               is_ranged = get_skill(k_skill_archery) > k_mastery_none || artifact_gives_ability(*this, k_ability_ranged);
	std::string const& name = is_ranged ? m_custom_ranged_model_name : m_custom_model_name;

	if (name.size() != 0)
	{
		t_cached_ptr<t_combat_actor_model> model;

		model = get_combat_actor_model(name, scale);
		if (model.get() != NULL)
			return model;
	}
	return get_combat_actor_model(m_alignment, is_male(), is_ranged, m_uses_spellcaster_model, scale);
}

VA(0x0072e080, 0x19b)
t_cached_ptr<t_adv_actor_model> t_hero::get_adv_model() const
{
	if (m_custom_model_name.size() != 0)
	{
		t_cached_ptr<t_adv_actor_model> model = get_adv_actor_model_cache(m_custom_model_name).get();

		if (model.get() != NULL)
			return model;
	}
	return ::get_adv_model(m_alignment, is_male(), m_uses_spellcaster_model);
}

VA(0x0072e220, 0xf)
t_missile_type t_hero::get_missile_type() const
{
	if (m_uses_spellcaster_model)
		return k_missile_magic;
	return k_missile_arrow;
}

VA(0x0072e230, 0x75e)
bool t_hero::write(std::streambuf& stream) const
{
	int i;

	write_header(stream);
	put(stream, m_alignment);
	for (i = 0; i < k_artifact_slot_hero_count; i++)
		m_artifacts[i].write(stream);
	write_string16(stream, m_biography);
	put<short>(stream, m_biography_id);
	put(stream, get_class());
	put(stream, m_uses_spellcaster_model);
	put<unsigned long>(stream, m_experience);
	put(stream, is_male());
	put<unsigned short>(stream, m_level);
	write_string16(stream, m_name);
	put<unsigned short>(stream, m_portrait_id);
	::write(stream, m_skills, sizeof(m_skills));
	put<unsigned short>(stream, m_university_diplomas.size());

	for (t_university_diploma_array::const_iterator diploma = m_university_diplomas.begin(); diploma != m_university_diplomas.end(); ++diploma)
	{
		put<unsigned long>(stream, diploma->first);
		::write(stream, &diploma->second, sizeof(diploma->second));
	}
	::write(stream, m_spellbook);
	put<unsigned short>(stream, m_spell_points);
	put<unsigned short>(stream, m_summoning_points);
	put(stream, m_dead);
	put<unsigned short>(stream, m_wounds);
	put<unsigned long>(stream, m_visited.size());
	::write(stream, m_visited.begin(), m_visited.size());
	put<unsigned long>(stream, m_eluded_armies.size());

	for (std::set<int>::const_iterator army = m_eluded_armies.begin(); army != m_eluded_armies.end(); ++army)
		put<unsigned long>(stream, *army);
	put<unsigned char>(stream, m_well_recharge_level);
	put<unsigned char>(stream, m_sphinx_count);
	put<unsigned char>(stream, m_is_imprisoned);
	put(stream, m_named_by_map);
	if (!m_nobility_town)
		write_adventure_global_id(stream, k_no_global_id);
	else
		write_adventure_global_id(stream, m_nobility_town->get_global_id());
	put(stream, m_nobility_priority);
	put<unsigned short>(stream, m_last_toughness_offer);
	write_events(stream);
	put<unsigned char>(stream, m_ai_importance);
	put<unsigned char>(stream, m_max_experience_flag);

	if (!write_string16(stream, m_custom_ranged_model_name) || !write_string16(stream, m_custom_model_name))
		return false;
	return true;
}

// Reads a hero of a saved game; what the version of the file does not have yet gets a default.
// Version 3 brings death and wounds, 8 whether the map named the hero, 11 the nobility
// priority, 12 the last offer of toughness, 15 the number of the biography, 17 the diplomas, 19
// the armies eluded, 20 imprisonment, 21 the summoning points and 22 the flag of the experience
// limit. The town the hero governs is a position on the map from version 9 and the id of the
// town from 14, which also brings the importance for the computer player. Before 16 the class
// decides whether the spellcaster model is used, and before 23 the two model names come from
// the standard hero of that biography, or stay empty without one.
VA(0x0072e990, 0xb46)
bool t_hero::read(std::streambuf& stream)
{
	int version;

	if (!read_header(stream, version))
		return false;
	m_alignment = get<t_town_type>(stream);
	for (int i = 0; i < k_artifact_slot_hero_count; i++)
	{
		if (!m_artifacts[i].read(stream))
			return false;
	}
	if (!read_string16(stream, m_biography))
		return false;
	if (version >= k_version_with_biography_id)
		m_biography_id = get<short>(stream);
	else
		m_biography_id = k_no_biography;
	set_class(get<t_hero_class>(stream));
	if (version >= k_version_with_spellcaster_model)
		m_uses_spellcaster_model = get<bool>(stream);
	else
		m_uses_spellcaster_model = is_spellcaster(get_class());
	m_experience = get<unsigned long>(stream);
	m_gender = get<bool>(stream) ? k_gender_male : k_gender_female;
	m_level = get<unsigned short>(stream);
	if (!read_string16(stream, m_name))
		return false;
	m_portrait_id = get<unsigned short>(stream);
	::read(stream, m_skills, sizeof(m_skills));
	if (version >= k_version_with_diplomas)
	{
		int                  count = get<unsigned short>(stream);
		t_university_diploma diploma;

		while (count--)
		{
			int university = get<unsigned long>(stream);

			::read(stream, &diploma, sizeof(diploma));
			m_university_diplomas.insert(std::make_pair(university, diploma));
		}
	}
	if (version == 0)
	{
		if (!read_version(stream, m_spellbook, 0))
			return false;
	}
	else
		::read(stream, m_spellbook);
	m_spell_points = get<unsigned short>(stream);
	if (version < k_version_with_summoning_points)
		m_summoning_points = 0;
	else
		m_summoning_points = get<unsigned short>(stream);
	if (version < k_version_with_death)
	{
		m_dead = false;
		m_wounds = 0;
	}
	else
	{
		m_dead = get<bool>(stream);
		m_wounds = get<unsigned short>(stream);
	}

	int visited_count = get<unsigned long>(stream);

	m_visited.resize(visited_count);
	::read(stream, m_visited.begin(), m_visited.size());
	if (version >= k_version_with_eluded_armies)
	{
		int count = get<unsigned long>(stream);

		m_eluded_armies.clear();
		while (count--)
			m_eluded_armies.insert(get<unsigned long>(stream));
	}
	m_well_recharge_level = get<unsigned char>(stream);
	m_sphinx_count = get<unsigned char>(stream);
	if (version < k_version_with_imprisonment)
		m_is_imprisoned = false;
	else
		m_is_imprisoned = get<unsigned char>(stream) != 0;
	if (version < k_version_with_map_name_flag)
		m_named_by_map = false;
	else
		m_named_by_map = get<bool>(stream);
	if (version < k_version_with_nobility_town)
	{
		m_nobility_town_id = k_no_global_id;
		m_nobility_town_location = k_nobility_town_position_none;
	}
	else if (version < k_version_with_nobility_town_id)
	{
		m_nobility_town_id = k_no_global_id;
		m_nobility_town_location.row = get<int>(stream);
		m_nobility_town_location.column = get<int>(stream);
		m_nobility_town_location.level = get<int>(stream);
	}
	else
	{
		m_nobility_town_id = read_adventure_global_id(stream);
		m_nobility_town_location = k_nobility_town_position_none;
	}
	if (version < k_version_with_nobility_priority)
		m_nobility_priority = 0;
	else
		m_nobility_priority = get<int>(stream);
	if (version < k_version_with_toughness_offer)
		m_last_toughness_offer = 0;
	else
		m_last_toughness_offer = get<unsigned short>(stream);
	if (!read_events(stream, version))
		return false;
	if (version < k_version_with_ai_importance)
		m_ai_importance = k_ai_importance_normal;
	else
		m_ai_importance = get<unsigned char>(stream);
	if (version < k_version_with_experience_limit)
		m_max_experience_flag = false;
	else
		m_max_experience_flag = get<unsigned char>(stream) != 0;
	if (version < k_version_with_model_names)
	{
		if (m_biography_id > k_no_biography)
		{
			t_default_hero const& hero = get_default_hero(m_biography_id);

			m_custom_ranged_model_name = hero.ranged_model_name;
			m_custom_model_name = hero.model_name;
		}
		else
		{
			m_custom_model_name.erase();
			m_custom_ranged_model_name.erase();
		}
	}
	else
	{
		if (!read_string16(stream, m_custom_ranged_model_name) || !read_string16(stream, m_custom_model_name))
			return false;
	}
	update_artifact_spells();
	return true;
}

static bool read_skills_from_map(std::streambuf& stream, int version, std::vector<t_skill>& skills)
{
	if (version < k_hero_map_version_with_skills || !get<bool>(stream))
		return true;
	for (t_skill_type skill = t_skill_type(0); skill < k_skill_type_count; enum_incr(skill))
	{
		t_skill_mastery mastery = t_skill_mastery(get<signed char>(stream));

		if (mastery == k_mastery_none)
			continue;
		if (mastery < 0)
			return false;
		if (mastery >= k_skill_mastery_count)
			return false;
		skills.push_back(t_skill(skill, mastery));
	}
	return true;
}

VA(0x0072f4e0, 0x460)
bool t_hero::read_from_map(std::streambuf& stream)
{
	int version = get<unsigned short>(stream);

	if (version < k_oldest_hero_map_version || version > k_map_version)
		return false;
	if (version < 1)
		get<unsigned short>(stream);

	std::vector<t_skill> skills;

	m_dead = false;
	m_wounds = 0;
	m_experience = 0;
	if (!read_portrait_id_from_map(stream) || !read_hero_class_from_map(stream) || !read_gender_from_map(stream)
	    || !read_level_from_map(stream, version) || !read_bonuses_from_map(stream, version)
	    || !read_string16(stream, m_biography) || !read_name_from_map(stream, version)
	    || !read_skills_from_map(stream, version, skills) || !read_spellbook_from_map(stream, version)
	    || !read_artifacts_from_map(stream, version)
	    || (version >= 1 && !t_stack_with_backpack::read_from_map(stream))
	    || !read_built_in_events_from_map(stream, version) || !read_timed_events_from_map(stream, version)
	    || !read_triggerable_events_from_map(stream, version) || !read_continuous_events_from_map(stream, version)
	    || !read_ai_importance_from_map(stream, version))
		return false;
	std::fill(m_skills, m_skills + k_skill_type_count, k_mastery_none);
	for (int i = 0; i < skills.size(); i++)
		learn_skill(skills[i]);
	update_artifact_spells();
	return true;
}

bool t_hero::read_name_from_map(std::streambuf& stream, int version)
{
	if (!read_string16(stream, m_name))
		return false;
	m_named_by_map = !m_name.empty();
	return true;
}

VA(0x0072f940, 0x1e1)
bool t_hero::read_artifacts_from_map(std::streambuf& stream, int version)
{
	std::fill(m_artifacts, m_artifacts + k_artifact_slot_hero_count, t_artifact());
	if (version < k_hero_map_version_with_artifacts)
		return true;
	for (t_artifact_slot slot = t_artifact_slot(0); slot < k_artifact_slot_hero_count; enum_incr(slot))
	{
		if (get<bool>(stream) && !::read_from_map(stream, m_artifacts[slot]))
			return false;
	}
	return true;
}

bool t_hero::read_bonuses_from_map(std::streambuf& stream, int version)
{
	if (version >= k_hero_map_version_with_level)
	{
		int attack;
		int defense;

		if (version >= k_hero_map_version_with_small_bonuses)
		{
			attack = get<unsigned char>(stream);
			defense = get<unsigned char>(stream);
		}
		else
		{
			attack = get<unsigned short>(stream);
			defense = get<unsigned short>(stream);
		}

		int speed = get<unsigned char>(stream);
		int spell_points = get<unsigned char>(stream);

		add_bonus(k_stat_attack, attack);
		add_bonus(k_stat_defense, defense);
		add_bonus(k_stat_speed, speed);
		add_bonus(k_stat_maximum_spell_points, spell_points);
	}
	return true;
}

bool t_hero::read_built_in_events_from_map(std::streambuf& stream, int version)
{
	assert(version >= 4);
	return read_hero_built_in_events_from_map(stream, m_built_in_events);
}

bool t_hero::read_continuous_events_from_map(std::streambuf& stream, int version)
{
	assert(version >= 4);
	return read_hero_continuous_events_from_map(stream, m_continuous_events);
}

bool t_hero::read_gender_from_map(std::streambuf& stream)
{
	m_gender = t_gender(get<signed char>(stream));
	return m_gender == k_gender_unknown || m_gender == k_gender_female || m_gender == k_gender_male;
}

bool t_hero::read_hero_class_from_map(std::streambuf& stream)
{
	set_class(t_hero_class(get<signed char>(stream)));
	return get_class() == k_hero_class_none || (get_class() >= 0 && get_class() < k_hero_class_count);
}

bool t_hero::read_level_from_map(std::streambuf& stream, int version)
{
	if (version >= k_hero_map_version_with_level)
		m_level = get<signed char>(stream);
	else
		m_level = 1;
	return true;
}

bool t_hero::read_portrait_id_from_map(std::streambuf& stream)
{
	m_portrait_id = get<short>(stream);
	if (m_portrait_id < k_random_portrait || m_portrait_id >= get_hero_portrait_count())
		return false;
	if (m_portrait_id != k_random_portrait && !is_hero_portrait_available(m_portrait_id))
	{
		ok_dialog(k_text_gathering_storm_required_error);
		throw t_adventure_map::t_read_failure_no_message();
	}
	return true;
}

bool t_hero::read_spellbook_from_map(std::streambuf& stream, int version)
{
	if (version < k_hero_map_version_with_spells)
	{
		m_spellbook.reset();
		return true;
	}
	return ::read(stream, m_spellbook);
}

bool t_hero::read_timed_events_from_map(std::streambuf& stream, int version)
{
	assert(version >= 4);
	return read_hero_timed_events_from_map(stream, m_timed_events);
}

bool t_hero::read_triggerable_events_from_map(std::streambuf& stream, int version)
{
	assert(version >= 4);
	return read_hero_triggerable_events_from_map(stream, m_triggerable_events);
}

// Retail bug: whether a timed event could be read is noted but not looked at, so a broken one is
// taken over as it is; the other events end the reading.
VA(0x0072fb50, 0xb38)
bool t_hero::read_events(std::streambuf& stream, int version)
{
	int                     script_version = 0;
	t_hero_scriptable_event type;

	if (version < k_version_with_events)
		return true;
	if (version > k_version_with_events)
		script_version = get<unsigned short>(stream);
	for (type = k_hero_event_begin_combat; type < k_hero_scriptable_event_count; enum_incr(type))
	{
		t_counted_ptr<t_ownable_built_in_event> event = new t_ownable_built_in_event;
		bool                                    succeeded;

		if (version < k_version_with_event_versions)
			succeeded = read_old_built_in_event(stream, script_version, *event);
		else
			succeeded = event->read(stream, script_version);
		if (!succeeded)
			return false;
		m_built_in_events[type] = event;
	}

	std::vector<t_counted_ptr<t_ownable_timed_event> >       timed_events;
	std::vector<t_counted_ptr<t_ownable_triggerable_event> > triggerable_events;
	std::vector<t_counted_ptr<t_ownable_continuous_event> >  continuous_events;
	int                                                      count = get<unsigned short>(stream);

	timed_events.reserve(count);
	while (count > 0)
	{
		t_counted_ptr<t_ownable_timed_event> event = new t_ownable_timed_event;
		bool                                 succeeded; // Dead in retail (never read): a failure is not noticed

		if (version < k_version_with_event_versions)
			succeeded = read_old_timed_event(stream, script_version, *event);
		else
			succeeded = event->read(stream, script_version);
		timed_events.push_back(event);
		count--;
	}
	count = get<unsigned short>(stream);
	if (version < k_version_with_event_versions)
	{
		// The triggerable and the continuous events stand in one list.
		while (count > 0)
		{
			std::string name;

			if (!read_string16(stream, name))
				return false;

			bool is_continuous = get<bool>(stream);
			bool run_only_during_owners_turn = true;

			if (version >= 1)
			{
				run_only_during_owners_turn = get<bool>(stream);
				get<bool>(stream);
			}

			t_counted_ptr<t_abstract_script_action> script = t_abstract_script_action::reconstruct(stream, script_version);

			if (script.get() == NULL)
				return false;
			if (is_continuous)
			{
				t_counted_ptr<t_ownable_continuous_event> event = new t_ownable_continuous_event;

				event->set_run_only_during_owners_turn(run_only_during_owners_turn);
				event->set_script(script);
				continuous_events.push_back(event);
			}
			else
			{
				t_counted_ptr<t_ownable_triggerable_event> event = new t_ownable_triggerable_event;

				event->set_name(name);
				event->set_script(script);
				triggerable_events.push_back(event);
			}
			count--;
		}
	}
	else
	{
		triggerable_events.reserve(count);
		while (count > 0)
		{
			t_counted_ptr<t_ownable_triggerable_event> event = new t_ownable_triggerable_event;

			if (!event->read(stream, script_version))
				return false;
			triggerable_events.push_back(event);
			count--;
		}
		count = get<unsigned short>(stream);
		continuous_events.reserve(count);
		while (count > 0)
		{
			t_counted_ptr<t_ownable_continuous_event> event = new t_ownable_continuous_event;

			if (!event->read(stream, script_version))
				return false;
			continuous_events.push_back(event);
			count--;
		}
	}
	m_timed_events.swap(timed_events);
	m_triggerable_events.swap(triggerable_events);
	m_continuous_events.swap(continuous_events);
	return true;
}

bool t_hero::read_ai_importance_from_map(std::streambuf& stream, int version)
{
	if (version < k_hero_map_version_with_ai_importance)
		m_ai_importance = k_ai_importance_normal;
	else
		m_ai_importance = get<unsigned char>(stream);
	return true;
}

VA(0x00730690, 0x1f6)
bool t_hero::write_events(std::streambuf& stream) const
{
	int                     i;
	int                     count;
	t_hero_scriptable_event type;

	put<unsigned short>(stream, t_abstract_script_action::get_version());
	for (type = k_hero_event_begin_combat; type < k_hero_scriptable_event_count; enum_incr(type))
	{
		if (!m_built_in_events[type]->write(stream))
			return false;
	}
	count = m_timed_events.size();
	put<unsigned short>(stream, count);
	for (i = 0; i < count; i++)
	{
		if (!m_timed_events[i]->write(stream))
			return false;
	}
	count = m_triggerable_events.size();
	put<unsigned short>(stream, count);
	for (i = 0; i < count; i++)
	{
		if (!m_triggerable_events[i]->write(stream))
			return false;
	}
	count = m_continuous_events.size();
	put<unsigned short>(stream, count);
	for (i = 0; i < count; i++)
	{
		if (!m_continuous_events[i]->write(stream))
			return false;
	}
	return true;
}

VA(0x00730890, 0x13)
int t_hero::get_experience_value(int count) const
{
	return (m_level + 1) * 100;
}

VA(0x007308b0, 0x23)
float t_hero::ai_value() const
{
	if (is_dead())
		return 0;
	return ai_value_including_dead();
}

VA(0x007308e0, 0x57)
float t_hero::ai_value(t_creature_array const* army) const
{
	return (ai_bonus_for_morale(m_bonuses[k_stat_morale]
	                            + army->get_ai()->get_cache().get_alignment_modifier(army, get_alignment()))
	        + 1.0f)
	       * ai_value();
}

VA(0x00730940, 0x2a)
float t_hero::ai_value_including_dead() const
{
	return sqrt(float(ai_get_total_offense() * ai_get_total_defense())) * k_ai_creature_value_modifier;
}

VA(0x00730970, 0x20)
int t_hero::ai_get_total_defense() const
{
	return (t_creature_stack::ai_get_total_defense(true) + t_creature_stack::ai_get_total_defense(false)) / 2;
}

// Retail bug: nothing works out the number for the spells, see m_ai_spell_offense. So a hero counts
// for the computer players by weapons alone.
VA(0x00730990, 0x33)
int t_hero::ai_get_total_offense(t_offense_type type) const
{
	switch (type)
	{
	case k_offense_spell:
		return m_ai_spell_offense * 2;
	case k_offense_melee:
		return t_creature_stack::ai_get_total_offense(false);
	case k_offense_ranged:
		return t_creature_stack::ai_get_total_offense(true);
	default:
		assert(false);
	}
	return 0;
}

VA(0x007309d0, 0x5f)
int t_hero::ai_get_total_offense() const
{
	int   ranged = t_creature_stack::ai_get_total_offense(true);
	int   melee = t_creature_stack::ai_get_total_offense(false);
	float result;

	if (ranged > melee)
		result = ranged;
	else
		result = melee;

	int spell = ai_get_total_offense(k_offense_spell);

	if (result < spell)
		result = spell;
	return result;
}

// Dead in retail (never called): a new turn of the computer player. The offense of the spells has
// to be computed again.
//
// Evidence: size and both calls are those of the debug build. Of its functions only
// get_player_number(t_creature_array const&) takes an army alone and returns a number.
// Chosen for the match, not proven: which of the two members gets the -1.
void t_hero::ai_start_turn(t_creature_array const* army)
{
	m_ai_spell_offense = -1;
	m_ai_player_number = get_player_number(*army);
}

VA(0x00730a30, 0x348)
void t_hero::learn_skill(t_skill const& skill, t_player* player, bool update)
{
	if (m_skills[skill.type] >= skill.mastery)
		return;
	if (m_skills[get_primary_skill(skill.type)] == k_mastery_none && get_primary_skill_count() >= k_primary_skill_limit)
		return;

	std::vector<t_automatic_spell_set> const& sets = get_automatic_spells();
	std::vector<t_spell>                      spells;

	for (int i = 0; i < sets.size(); i++)
	{
		t_automatic_spell_set const& set = sets[i];
		int                          j;

		// The skill must be the one that the set still lacks.
		for (j = 0; j < set.skills.size(); j++)
		{
			t_skill const& required = set.skills[j];

			if (skill.type == required.type && skill.mastery >= required.mastery
			    && get_skill(required.type) < required.mastery)
				break;
		}
		if (j == set.skills.size())
			continue;
		for (j = 0; j < set.skills.size(); j++)
		{
			t_skill const& required = set.skills[j];

			if (skill.type != required.type && get_skill(required.type) < required.mastery)
				break;
		}
		if (j != set.skills.size())
			continue;
		for (j = 0; j < set.spells.size(); j++)
		{
			if (in_spellbook(set.spells[j]))
				break;
		}
		if (j < set.spells.size())
			continue;
		spells.push_back(set.spells[random(set.spells.size())]);
	}
	m_skills[skill.type] = skill.mastery;
	for (i = 0; i < spells.size(); i++)
		learn_spell(spells[i]);
	if (update)
		update_class(player);
	if (update && player != NULL && !spells.empty() && !player->is_computer())
	{
		if (player->is_local())
			show_learned_spells(NULL, this, skill, spells);
		else
			send_learned_spells(player, this, skill, spells);
	}
}

VA(0x00730d80, 0x11)
void t_hero::learn_skill(t_skill const& skill)
{
	learn_skill(skill, NULL, false);
}

VA(0x00730da0, 0x14)
void t_hero::learn_skill(t_skill const& skill, t_player* player)
{
	learn_skill(skill, player, true);
}

VA(0x00730dc0, 0x140)
bool t_hero::has_ability(t_creature_ability ability) const
{
	if (artifact_gives_ability(*this, ability))
		return true;
	switch (ability)
	{
	case k_ability_first_strike:
		return m_skills[k_skill_combat] >= k_mastery_expert;
	case k_ability_strikes_twice:
		return m_skills[k_skill_combat] >= k_mastery_grandmaster;
	case k_ability_ranged:
		return m_skills[k_skill_archery] >= k_mastery_basic || artifact_gives_ability(*this, k_ability_ranged);
	case k_ability_siege_machine:
		return m_skills[k_skill_archery] >= k_mastery_advanced;
	case k_ability_long_range:
		return m_skills[k_skill_archery] >= k_mastery_expert;
	case k_ability_ranged_first_strike:
		return m_skills[k_skill_archery] >= k_mastery_master;
	case k_ability_shoots_twice:
		return m_skills[k_skill_archery] >= k_mastery_grandmaster;
	case k_ability_normal_melee:
		return true;
	}
	return false;
}

VA(0x00730f00, 0x329)
bool t_hero::preplacement(t_adventure_map& map, int pass, t_player* player)
{
	if (m_named_by_map && pass == k_first_preplacement_pass)
		map.add_mapped_name(get_name(false), this);
	if (m_portrait_id >= 0)
	{
		// Evidence: the debug build has an assertion here, with two calls in it. What it asks is
		// not known.
		if (pass == k_first_preplacement_pass)
		{
			t_default_hero hero;

			if (map.is_hero_portrait_used(m_portrait_id))
				hero = map.get_generic_hero(m_portrait_id);
			else
				hero = get_default_hero(get_default_biography_id_from_portrait_id(m_portrait_id));
			initialize(map, hero);
		}
		return false;
	}
	if (pass < k_second_preplacement_pass)
		return true;
	if (pass == k_second_preplacement_pass)
		derandomize(map, player);
	return false;
}

// Retail bug: if the map forbids all heroes of the class and sex, random(0) divides by 0.
//
// Evidence: the debug build destroys the list of the heroes before it calls initialize().
VA(0x00731260, 0x36b)
void t_hero::derandomize(t_adventure_map& map, t_player* player)
{
	if (m_portrait_id < 0)
	{
		if (get_class() == k_hero_class_none)
		{
			if (player != NULL)
			{
				t_town_type alignment = player->get_alignment();

				assert(alignment >= 0 && alignment < k_town_type_count);

				std::vector<t_hero_class> classes;

				for (t_hero_class i = t_hero_class(0); i < k_hero_class_basic_count; enum_incr(i))
				{
					if (::get_alignment(i) == alignment)
						classes.push_back(i);
				}
				assert(!classes.empty());
				set_class(classes[random(classes.size())]);
			}
			else
				set_class(random(k_hero_class_basic_count));
		}
		if (m_gender == k_gender_unknown)
			m_gender = t_gender(random(2));

		t_default_hero hero;
		{
			std::vector<t_default_hero> heroes;

			map.get_unused_heroes(get_class(), is_male()).swap(heroes);
			hero = heroes[random(heroes.size())];
		}
		initialize(map, hero);
	}
}

VA(0x007315d0, 0x2f7)
void t_hero::initialize(t_adventure_map& map, t_default_hero const& hero)
{
	set_class(hero.hero_class);
	m_uses_spellcaster_model = is_spellcaster(hero.hero_class);
	m_last_toughness_offer = 0;
	if (hero.is_male)
		m_gender = k_gender_male;
	else
		m_gender = k_gender_female;
	if (m_portrait_id < 0)
		m_portrait_id = hero.portrait_id;
	if (m_biography.empty())
		m_biography = hero.biography;
	if (m_name.empty())
		m_name = hero.name;
	map.record_hero_usage(hero.biography_id, hero.portrait_id);
	m_biography_id = hero.biography_id;
	m_custom_ranged_model_name = hero.ranged_model_name;
	m_custom_model_name = hero.model_name;
	m_alignment = ::get_alignment(get_class());

	bool has_skills = std::find_if(m_skills, m_skills + k_skill_type_count,
	                               std::bind2nd(std::not_equal_to<t_skill_mastery>(), k_mastery_none))
	                  != m_skills + k_skill_type_count;

	if (!has_skills)
	{
		std::vector<t_skill> const& skills = get_starting_skills(get_class());

		for (int i = 0; i < skills.size(); i++)
			learn_skill(skills[i]);
	}

	int level = compute_default_experience_level(get_class(), get_skills());

	if (m_level == k_hero_level_from_skills)
	{
		m_level = level;
		m_experience = get_experience(m_level);
	}
	else
	{
		m_experience = get_experience(m_level);
		if (level < m_level)
			m_level = level;
		check_level(map, NULL, NULL, NULL);
	}
	update_class();
	m_spell_points = get_maximum_spell_points();
	set_raw_adventure_movement(get_raw_adventure_movement());
}

VA(0x007318d0, 0x7)
int t_hero::get_wounds() const
{
	return m_wounds;
}

VA(0x007318e0, 0x29)
bool t_hero::is_active() const
{
	return !m_dead && m_wounds < get_hit_points();
}

VA(0x00731910, 0x7)
bool t_hero::is_dead() const
{
	return m_dead;
}

VA(0x00731920, 0xe)
t_skill_mastery t_hero::get_skill(t_skill_type skill) const
{
	return m_skills[skill];
}

// At sea a hero can lead with the knowledge of ships instead.
static t_skill_mastery get_tactics_skill(t_hero const& hero, t_skill_type skill, bool at_sea)
{
	t_skill_mastery result = hero.get_skill(skill);

	if (at_sea)
	{
		t_skill_mastery seamanship = hero.get_skill(k_skill_seamanship);

		if (result < seamanship)
			result = seamanship;
	}
	return result;
}

VA(0x00731930, 0x3e)
int t_hero::get_tactics_defense_bonus(bool at_sea) const
{
	return k_tactics_defense_bonus[get_tactics_skill(*this, k_skill_defense, at_sea) + 1];
}

VA(0x00731970, 0x3e)
int t_hero::get_tactics_offense_bonus(bool at_sea) const
{
	return k_tactics_offense_bonus[get_tactics_skill(*this, k_skill_offense, at_sea) + 1];
}

VA(0x007319b0, 0x3e)
int t_hero::get_tactics_speed_bonus(bool at_sea) const
{
	return k_tactics_speed[get_tactics_skill(*this, k_skill_tactics, at_sea) + 1];
}

VA(0x007319f0, 0x3e)
int t_hero::get_tactics_move_bonus(bool at_sea) const
{
	return k_tactics_move_bonus[get_tactics_skill(*this, k_skill_tactics, at_sea) + 1];
}

VA(0x00731a30, 0x13)
int t_hero::get_leadership_luck_bonus() const
{
	return k_leadership_luck_bonus[get_skill(k_skill_leadership) + 1];
}

VA(0x00731a50, 0xe)
int t_hero::get_leadership_morale_bonus() const
{
	return k_leadership_morale_bonus[m_skills[k_skill_leadership] + 1];
}

VA(0x00731a60, 0x6d)
int t_hero::get_army_move_bonus(bool at_sea) const
{
	if (!at_sea)
		return 0;
	if (is_dead())
		return 1500;

	int bonus = k_seamanship_move_bonus[m_skills[k_skill_seamanship] + 1];

	bonus += get_artifact_adventure_move_bonus(*this, at_sea);
	return bonus * 1500 / 100;
}

VA(0x00731ad0, 0x5b)
float t_hero::get_army_move_multiplier(bool at_sea) const
{
	if (at_sea)
		return 0;
	if (is_dead())
		return 1;

	int bonus = k_pathfinding_move_bonus[m_skills[k_skill_pathfinding] + 1];

	bonus += get_artifact_adventure_move_bonus(*this, at_sea);
	return bonus * 0.01;
}

VA(0x00731b30, 0x63)
int t_hero::get_army_move_cost(t_terrain_type terrain) const
{
	int result = t_stack_with_backpack::get_army_move_cost(terrain);

	if (result > k_basic_terrain_cost && !is_dead())
	{
		result -= k_pathfinding_cost_reduction[m_skills[k_skill_pathfinding] + 1];
		if (result < k_basic_terrain_cost || has_terrain_mastery(terrain) || has_terrain_artifact(*this, terrain))
			result = k_basic_terrain_cost;
	}
	return result;
}

VA(0x00731ba0, 0x34)
bool t_hero::is_native_terrain(t_terrain_type terrain) const
{
	return has_terrain_mastery(terrain) || has_terrain_artifact(*this, terrain);
}

VA(0x00731be0, 0x14)
int t_hero::get_resurrection_cost() const
{
	return 500 + m_level * 500;
}

VA(0x00731c00, 0x12)
int t_hero::get_stoning_chance() const
{
	return 500 / (m_level + 10);
}

typedef std::map<int, std::vector<t_artifact_type> > t_artifact_set_map;

// Adds the artifact to those that the hero wears of its sets. The visitor gets the effects of a set
// as soon as it is complete.
static bool accept_combined_effects(t_artifact_set_map& sets, t_artifact const& artifact, t_artifact_effect_visitor& visitor)
{
	int count = artifact.get_effects().size();

	for (int i = 0; i < count; i++)
	{
		t_counted_ptr<t_artifact_effect> effect = artifact.get_effects()[i];

		if (effect->get_effect() != k_artifact_effect_combined)
			continue;

		t_artifact_prop::t_combined_effect*           combined = static_cast<t_artifact_prop::t_combined_effect*>(effect.get());
		std::pair<t_artifact_set_map::iterator, bool> result
			= sets.insert(t_artifact_set_map::value_type(combined->get_set(), std::vector<t_artifact_type>()));
		std::vector<t_artifact_type>&                 artifacts = result.first->second;

		// Dead in retail (never reached): nothing empties the list of a complete set.
		if (!result.second && artifacts.empty())
			continue;

		std::vector<t_artifact_type>::iterator position
			= std::find(artifacts.begin(), artifacts.end(), artifact.get_icon());

		if (position == artifacts.end())
			artifacts.push_back(artifact.get_icon());
		if (artifacts.size() == combined->get_artifacts().size() && combined->accept_effects(visitor))
			return true;
	}
	return false;
}

VA(0x00731c20, 0x2c5)
bool t_hero::accept(t_artifact_effect_visitor& visitor) const
{
	t_artifact_set_map sets;

	for (int i = 0; i < k_artifact_slot_hero_count; i++)
	{
		t_artifact const& artifact = m_artifacts[i];

		if (artifact.is_combined() && accept_combined_effects(sets, artifact, visitor))
			return true;
		if (artifact.accept(visitor))
			return true;
	}
	return m_hero_class_ability.accept(visitor);
}

float t_hero::get_defense_basic(bool ranged) const
{
	return 1.0f;
}

VA(0x00731ff0, 0x6c)
float t_hero::get_defense_bonus(bool ranged) const
{
	float result = k_toughness_defense[get_skill(k_skill_toughness) + 1];

	result += m_bonuses[k_stat_defense] * 0.1;
	result += get_artifact_armor_value(*this, ranged) / 100.0f;
	if (result < 0.5)
		result = 0.5;
	return result;
}

VA(0x00732060, 0x2a)
float t_hero::get_defense_reduction(bool ranged) const
{
	if (ranged)
		return k_archery_defense_reduction[get_skill(k_skill_archery) + 1];
	return k_combat_defense_reduction[get_skill(k_skill_combat) + 1];
}

VA(0x00732090, 0x84)
float t_hero::get_offense(bool ranged) const
{
	float result;

	if (ranged)
		result = k_archery_offense[get_skill(k_skill_archery) + 1];
	else
		result = k_combat_offense[get_skill(k_skill_combat) + 1];
	result += get_artifact_damage_modifier(*this, ranged) * 0.01f;
	if (ranged)
		result += m_bonuses[k_stat_attack] * 0.07;
	else
		result += m_bonuses[k_stat_attack] * 0.1;
	if (result < 0.5)
		result = 0.5;
	return result;
}

VA(0x00732120, 0x5)
int t_hero::get_luck() const
{
	return t_creature_stack::get_luck();
}

VA(0x00732130, 0xd)
int t_hero::get_morale(t_creature_array const& army) const
{
	return t_creature_stack::get_morale(army);
}

VA(0x00732140, 0x105)
int t_hero::get_skill_power(t_skill const& skill) const
{
	int result = 0;
	int mastery = skill.mastery + 1;

	switch (skill.type)
	{
	case k_skill_charm:
		result = k_charm_power[mastery];
		break;
	case k_skill_diplomacy:
		result = k_charm_power[mastery] * 2;
		break;
	case k_skill_necromancy:
		result = k_necromancy_power[mastery];
		break;
	case k_skill_resurrection:
		result = k_resurrection_power[mastery];
		break;
	case k_skill_summoning:
		result = k_summoning_power[mastery];
		return result + get_artifact_skill_modifier(*this, skill.type) * 10;
	case k_skill_nobility:
		result = k_nobility_power[mastery];
		break;
	default:
		// Evidence: place and length of the assertion are those of the debug build, the words
		// are ours.
		assert(mastery >= 0 && mastery < 6);
	}
	result += get_artifact_skill_modifier(*this, skill.type);
	return result;
}

VA(0x00732250, 0x26)
int t_hero::get_skill_power(t_skill_type skill) const
{
	return get_skill_power(t_skill(skill, m_skills[skill]));
}

// Retail bug: an event that removes itself is replaced only in the copy of the pointer. The hero
// keeps it, and it runs again at the next combat. The other three kinds of events had the same
// error in the debug build; there Complete has a reference.
VA(0x00732280, 0x18e)
void t_hero::execute_script(t_hero_scriptable_event event_type, t_script_context_hero const& context)
{
	assert(event_type >= 0 && event_type < k_hero_scriptable_event_count);

	t_counted_ptr<t_ownable_built_in_event> event = m_built_in_events[event_type];

	if (!event->ownership_test(context.player))
		return;
	event->execute_effects(context.adventure_map->get_current_player(), context.army->get_adventure_frame());

	t_abstract_script_action const& script = event->get_script();

	script.execute(context);
	if (context.adventure_map->is_game_over())
		return;
	if (context.other_army != NULL)
		post_execute_validate(context.other_army);
	if (context.army != NULL)
		post_execute_validate(context.army);
	if (t_abstract_script_action::pending_removal())
	{
		t_abstract_script_action::clear_removal();
		event = new t_ownable_built_in_event;
	}
}

VA(0x00732410, 0x270)
bool t_hero::process_timed_events(t_adventure_map& map, t_creature_array* army, t_player* player,
                                  t_adv_map_point const* location, bool new_day)
{
	bool result = false;
	int  count = m_timed_events.size();

	for (int i = 0; i < count; i++)
	{
		t_counted_ptr<t_ownable_timed_event>& event = m_timed_events[i];

		if (event->is_active_on_day(map.get_day()) && &map.get_current_player() == player && event->ownership_test(player))
		{
			if (new_day || !event->has_executed())
			{
				result = true;
				event->set_execution_flag();
				event->execute_effects(map.get_current_player(), army->get_adventure_frame());
				if (map.is_game_over())
					return false;

				t_abstract_script_action const& script = event->get_script();

				script.execute(t_script_context_hero(&map, this, army, player, NULL, NULL, location));
				if (map.is_game_over())
					return false;
				map.get_map_window()->get_frame()->update();
				post_execute_validate(army);
				if (t_abstract_script_action::pending_removal())
				{
					t_abstract_script_action::clear_removal();
					event = new t_ownable_timed_event;
				}
				if (map.is_game_over())
					return false;
			}
		}
		else if (new_day)
			event->clear_execution_flag();
	}
	return result;
}

VA(0x00732680, 0x1f3)
bool t_hero::process_continuous_events(t_adventure_map& map, t_creature_array* army, t_player* player,
                                       t_adv_map_point const* location)
{
	bool result = false;
	int  count = m_continuous_events.size();

	for (int i = 0; i < count; i++)
	{
		t_counted_ptr<t_ownable_continuous_event>& event = m_continuous_events[i];

		if ((!event->get_run_only_during_owners_turn() || &map.get_current_player() == player)
		    && event->ownership_test(player))
		{
			result = true;

			t_abstract_script_action const& script = event->get_script();

			script.execute(t_script_context_hero(&map, this, army, player, NULL, NULL, location));
			if (map.is_game_over())
				return false;
			map.get_map_window()->get_frame()->update();
			post_execute_validate(army);
			if (t_abstract_script_action::pending_removal())
			{
				t_abstract_script_action::clear_removal();
				event = new t_ownable_continuous_event;
			}
		}
	}
	return result;
}

VA(0x00732880, 0x218)
bool t_hero::process_triggerable_events(t_adventure_map& map, std::string const& name, t_creature_array* army,
                                        t_player* player, t_adv_map_point const* location)
{
	bool result = false;
	int  count = m_triggerable_events.size();

	for (int i = 0; i < count; i++)
	{
		t_counted_ptr<t_ownable_triggerable_event>& event = m_triggerable_events[i];

		if (string_insensitive_compare(event->get_name(), name) == 0 && event->ownership_test(player))
		{
			result = true;
			event->execute_effects(map.get_current_player(), army->get_adventure_frame());

			t_abstract_script_action const& script = event->get_script();

			script.execute(t_script_context_hero(&map, this, army, player, NULL, NULL, location));
			if (map.is_game_over())
				return false;
			map.get_map_window()->get_frame()->update();
			post_execute_validate(army);
			if (t_abstract_script_action::pending_removal())
			{
				t_abstract_script_action::clear_removal();
				event = new t_ownable_triggerable_event;
			}
		}
	}
	return result;
}

VA(0x00732aa0, 0x271)
void t_hero::read_postplacement(t_adventure_map& map)
{
	if (m_named_by_map)
		map.add_mapped_name(get_name(false), this);
	assert(m_nobility_town_location != k_nobility_town_position_not_in_use);
	if (m_nobility_town_id != k_no_global_id)
	{
		t_adventure_object* object = map.get_object_by_global_id(m_nobility_town_id);
		t_abstract_town*    town = dynamic_cast<t_abstract_town*>(object);

		assert(town != NULL);
		if (m_nobility_town != NULL)
			m_nobility_town->remove_hero_from_nobility_list(this);
		m_nobility_town = town;
		if (town != NULL)
			town->add_hero_to_nobility_list(this);
	}
	else if (m_nobility_town_location != k_nobility_town_position_none)
	{
		// Older games have the place of the town.
		t_level_map_point_2d location = m_nobility_town_location;
		t_adventure_tile&    tile = map.get_adv_tile(location);

		for (int const* trigger = tile.triggers_begin(false); trigger != tile.triggers_end(false); ++trigger)
		{
			t_abstract_adv_object* object = &map.get_object(*trigger);
			t_abstract_town*       town = dynamic_cast<t_abstract_town*>(object);

			if (town != NULL)
			{
				if (m_nobility_town != NULL)
					m_nobility_town->remove_hero_from_nobility_list(this);
				m_nobility_town = town;
				town->add_hero_to_nobility_list(this);
				break;
			}
		}
		assert(m_nobility_town != NULL);
	}
	else
		clear_nobility_town();
	m_nobility_town_location = k_nobility_town_position_not_in_use;
	m_nobility_town_id = k_no_global_id;
	t_stack_with_backpack::read_postplacement(map);
}

VA(0x00732d20, 0x42)
void t_hero::clear_nobility_town()
{
	if (m_nobility_town != NULL)
	{
		m_nobility_town->remove_hero_from_nobility_list(this);
		m_nobility_town = NULL;
		m_nobility_priority = 0;
	}
}

VA(0x00732d70, 0x16b)
void t_hero::visit_town(t_abstract_town* town, t_creature_array const& army)
{
	bool should_move;

	if (m_nobility_town_location != k_nobility_town_position_not_in_use || m_nobility_town_id != k_no_global_id)
		should_move = false;
	else if (town->get_owner_number() != army.get_owner_number())
		should_move = false;
	else if (m_nobility_town.get() == NULL)
		should_move = true;
	else if (m_nobility_town.get() == town)
		should_move = false;
	else if (m_nobility_town->get_best_nobility_hero() == this)
		should_move = false;
	else if (town->get_best_nobility_hero() == NULL)
		should_move = true;
	else if (town->get_best_nobility_hero()->get_skill_power(k_skill_nobility) >= get_skill_power(k_skill_nobility))
		should_move = false;
	else
		should_move = true;
	if (should_move)
	{
		set_nobility_town(town);
		lower_nobility_priority();
	}
}

VA(0x00732ee0, 0x59)
void t_hero::set_nobility_town(t_abstract_town* town)
{
	if (m_nobility_town.get() != town)
	{
		m_nobility_priority = 0;
		if (m_nobility_town != NULL)
			m_nobility_town->remove_hero_from_nobility_list(this);
		m_nobility_town = town;
		town->add_hero_to_nobility_list(this);
	}
}

VA(0x00732f40, 0x25)
void t_hero::raise_nobility_priority()
{
	assert(m_nobility_town.get() != NULL);
	if (m_nobility_town.get() != NULL)
	{
		m_nobility_priority = 0;
		m_nobility_priority = m_nobility_town->get_highest_nobility_priority() + 1;
	}
}

void t_hero::lower_nobility_priority()
{
	assert(m_nobility_town.get() != NULL);
	if (m_nobility_town.get() != NULL)
	{
		m_nobility_priority = 0;
		m_nobility_priority = m_nobility_town->get_lowest_nobility_priority() - 1;
	}
}

VA(0x00732f70, 0xd)
void t_hero::set_dead(bool is_dead)
{
	m_dead = is_dead;
}

VA(0x00732f80, 0x3bf)
t_counted_ptr<t_creature_stack> t_hero::clone() const
{
	t_hero* result = new t_hero(*this);

	return result;
}

VA(0x00733850, 0x64)
int t_hero::get_magic_resistance(int percentage, t_spell spell) const
{
	t_skill_mastery mastery = get_skill(k_skill_resistance);
	int             result = k_magic_resistance[mastery + 1];
	int             artifact_resistance = get_artifact_magic_resistance(*this);

	result += (100 - result) * artifact_resistance / 100;
	return result + (100 - result) * percentage / 100;
}

namespace
{
template <class t_bonus>
void subtract_temporary_bonuses(int (&bonuses)[k_stat_type_count], std::vector<t_bonus> const& temporary_bonuses)
{
	std::vector<t_bonus>::const_iterator end = temporary_bonuses.end();
	std::vector<t_bonus>::const_iterator bonus = temporary_bonuses.begin();

	for (; bonus != end; ++bonus)
	{
		t_stat_type stat_type = bonus->stat;

		assert(stat_type >= 0 && stat_type < k_stat_type_count);
		bonuses[stat_type] -= bonus->amount;
	}
}
} // namespace

// The bonuses that end do not come along.
VA(0x007338c0, 0x2b3)
void t_hero::store(t_hero_carryover_data& data) const
{
	int i;

	data.set_alignment(m_alignment);
	data.set_name(m_name);
	data.set_is_named_by_map(m_named_by_map);
	data.set_biography(m_biography);
	data.set_biography_id(m_biography_id);
	data.set_portrait_id(m_portrait_id);
	data.set_experience(m_experience);
	data.set_class(get_class());
	data.set_is_male(m_gender == k_gender_male);
	data.set_spellbook(m_spellbook);
	data.set_use_spellcaster_model(m_uses_spellcaster_model);
	for (t_artifact_slot slot = t_artifact_slot(0); slot < k_artifact_slot_hero_count; enum_incr(slot))
		data.set_artifact(slot, m_artifacts[slot]);

	int                     count = get_backpack_count();
	std::vector<t_artifact> backpack;

	backpack.reserve(count);
	for (i = 0; i < count; i++)
		backpack.push_back(get_backpack_slot(i));
	data.set_backpack(backpack);
	for (t_skill_type skill = t_skill_type(0); skill < k_skill_type_count; enum_incr(skill))
		data.set_mastery(skill, m_skills[skill]);

	int bonuses[k_stat_type_count];

	std::copy(m_bonuses, m_bonuses + k_stat_type_count, bonuses);
	subtract_temporary_bonuses(bonuses, m_temporary_bonuses);
	subtract_temporary_bonuses(bonuses, m_timed_bonuses);
	data.set_bonuses(bonuses);
}

VA(0x00733b80, 0x51)
void t_hero::set_built_in_events(t_counted_ptr<t_ownable_built_in_event> const (&events)[k_hero_scriptable_event_count])
{
	std::copy(events, events + k_hero_scriptable_event_count, m_built_in_events);
}

VA(0x00733be0, 0x13)
void t_hero::take_continuous_events(std::vector<t_counted_ptr<t_ownable_continuous_event> >& events)
{
	m_continuous_events.swap(events);
}

VA(0x00733c00, 0x13)
void t_hero::take_timed_events(std::vector<t_counted_ptr<t_ownable_timed_event> >& events)
{
	m_timed_events.swap(events);
}

VA(0x00733c20, 0x13)
void t_hero::take_triggerable_events(std::vector<t_counted_ptr<t_ownable_triggerable_event> >& events)
{
	m_triggerable_events.swap(events);
}

// What the hero wears goes to the front of the backpack, so whoever gets the things tries these on
// first.
VA(0x00733c40, 0x189)
void t_hero::redistribute_artifacts(t_creature_array& army, t_artifact_list& artifacts)
{
	for (t_artifact_slot slot = t_artifact_slot(0); slot < k_artifact_slot_hero_count; enum_incr(slot))
	{
		t_artifact artifact = remove(slot);

		if (artifact.get_icon() != k_artifact_none)
			add(artifact, false);
		assert(get_artifact(slot).get_icon() == k_artifact_none);
	}
	t_stack_with_backpack::redistribute_artifacts(army, artifacts);
}

VA(0x00733dd0, 0x33)
t_skill_mastery t_hero::get_anti_stealth_level() const
{
	t_skill_mastery result = get_skill(k_skill_scouting);

	if (is_spell_active(k_spell_visions) && result < k_mastery_master)
		return k_mastery_master;
	return result;
}

VA(0x00733e10, 0xc)
t_skill_mastery t_hero::get_stealth_level() const
{
	return get_skill(k_skill_stealth);
}

VA(0x00733e20, 0xf8)
bool t_hero::mark_eluded(t_army const& army)
{
	if (army.get_owner() != NULL)
		return false;
	return m_eluded_armies.insert(army.get_global_id()).second;
}

// Dead in retail (never called): mark_eluded() tells the same.
bool t_hero::was_eluded(t_army const& army) const
{
	return m_eluded_armies.count(army.get_global_id()) > 0;
}

VA(0x00733f20, 0x1b)
std::string t_hero::get_right_click_text() const
{
	return get_class_description();
}

VA(0x00733f40, 0x36)
void t_hero::update_artifact_spells()
{
	m_book_spells.reset();
	m_scroll_spells.reset();
	set_artifact_spells(*this);
}
