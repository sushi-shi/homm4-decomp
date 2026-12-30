#include "precompiled.h"

#include "artifact_effect.h"

#include <assert.h>
#include <string.h>

#include "artifact_combination.h"
#include "artifact_effect_visitor.h"
#include "artifact_prop_ability.h"
#include "artifact_props.h"
#include "elements_of.h"
#include "spell_properties.h"
#include "streambuf_operators.h"

using namespace t_artifact_prop;

namespace
{
	typedef t_artifact_effect* (*t_creator)();

	// One maker for each kind of effect that an artifact can have. Their order here does not
	// matter: at the first use the game makes an effect with each of them, asks it for its kind
	// and files the maker under that.
	t_creator k_create_funcs[] = {
		t_effect<t_movement, k_artifact_effect_movement>::create,
		t_effect<t_aligned_bonus_base, k_artifact_effect_aligned_bonus>::create,
		t_effect<t_combat, k_artifact_effect_unknown_2>::create,
		t_effect<t_artifact_effect, k_artifact_effect_block_chance>::create,
		t_effect<t_single_spell, k_artifact_effect_scroll>::create,
		t_effect<t_artifact_effect, k_artifact_effect_combat_movement>::create,
		t_effect<t_artifact_effect, k_artifact_effect_recruitment_discount>::create,
		t_creature_growth::create,
		t_effect<t_artifact_effect, k_artifact_effect_creature_attack>::create,
		t_effect<t_damage_bonus_base, k_artifact_effect_magic_weapon>::create,
		t_effect<t_combat, k_artifact_effect_defense>::create,
		t_effect<t_combat, k_artifact_effect_demon_slayer>::create,
		t_effect<t_combat, k_artifact_effect_unknown_12>::create,
		t_effect<t_combat, k_artifact_effect_unknown_14>::create,
		t_fragment::create,
		t_effect<t_artifact_effect, k_artifact_effect_guardian_robe>::create,
		t_effect<t_artifact_effect, k_artifact_effect_health>::create,
		t_effect<t_spell_list_effect, k_artifact_effect_immunity>::create,
		t_income::create,
		t_effect<t_artifact_effect, k_artifact_effect_unknown_19>::create,
		t_effect<t_single_spell, k_artifact_effect_parchment>::create,
		t_effect<t_artifact_effect, k_artifact_effect_unknown_21>::create,
		t_effect<t_artifact_effect, k_artifact_effect_luck>::create,
		t_effect<t_artifact_effect, k_artifact_effect_magic_resistance>::create,
		t_effect<t_artifact_effect, k_artifact_effect_unknown_24>::create,
		t_effect<t_artifact_effect, k_artifact_effect_spell_points>::create,
		t_effect<t_artifact_effect, k_artifact_effect_spell_point_recovery>::create,
		t_effect<t_artifact_effect, k_artifact_effect_morale>::create,
		t_effect<t_artifact_effect, k_artifact_effect_unknown_28>::create,
		t_effect<t_artifact_effect, k_artifact_effect_unknown_29>::create,
		t_effect<t_artifact_effect, k_artifact_effect_unknown_30>::create,
		t_effect<t_artifact_effect, k_artifact_effect_unknown_31>::create,
		t_effect<t_artifact_effect, k_artifact_effect_unknown_32>::create,
		t_effect<t_artifact_effect, k_artifact_effect_unknown_33>::create,
		t_effect<t_artifact_effect, k_artifact_effect_unknown_34>::create,
		t_effect<t_artifact_effect, k_artifact_effect_unknown_35>::create,
		t_effect<t_artifact_effect, k_artifact_effect_shackles_of_war>::create,
		t_effect<t_artifact_effect, k_artifact_effect_unknown_37>::create,
		t_effect<t_artifact_effect, k_artifact_effect_scouting>::create,
		t_effect<t_artifact_effect, k_artifact_effect_logbook>::create,
		t_effect<t_artifact_effect, k_artifact_effect_seamans_hat>::create,
		t_effect<t_combat, k_artifact_effect_unknown_41>::create,
		t_effect<t_artifact_effect, k_artifact_effect_speed>::create,
		t_effect<t_single_spell, k_artifact_effect_spell>::create,
		t_effect<t_spell_list_effect, k_artifact_effect_spell_book>::create,
		t_effect<t_spell_list_effect, k_artifact_effect_spell_power>::create,
		t_effect<t_spell_charges_base, k_artifact_effect_spell_charges>::create,
		t_effect<t_spell_cost_base, k_artifact_effect_spell_cost>::create,
		t_effect<t_artifact_effect, k_artifact_effect_unknown_48>::create,
		t_effect<t_spell_with_attack_base, k_artifact_effect_spell_with_attack>::create,
		t_effect<t_skill_effect, k_artifact_effect_skill>::create,
		t_effect<t_skill_effect, k_artifact_effect_skill_level>::create,
		t_effect<t_artifact_effect, k_artifact_effect_unknown_52>::create,
		t_effect<t_artifact_effect, k_artifact_effect_unknown_53>::create,
		t_effect<t_artifact_effect, k_artifact_effect_terrain>::create,
		t_effect<t_combat, k_artifact_effect_weapon>::create,
		t_give_ability::create,
		t_effect<t_artifact_effect, k_artifact_effect_grail>::create,
		t_effect<t_cast_once_in_combat_base, k_artifact_effect_cast_once_in_combat>::create,
		t_effect<t_combined_effect, k_artifact_effect_combined>::create,
	};
	int const k_creator_count = ELEMENTS_OF(k_create_funcs);

	t_creator k_create_table[k_artifact_effect_type_count];
}

t_counted_ptr<t_artifact_effect> create_effect(t_artifact_effect_type type)
{
	static bool is_ready = false;

	if (!is_ready)
	{
		is_ready = true;
		memset(k_create_table, 0, sizeof(k_create_table));
		for (unsigned int i = 0; i < k_creator_count; i++)
		{
			t_counted_ptr<t_artifact_effect> effect = k_create_funcs[i]();

			k_create_table[effect->get_effect()] = k_create_funcs[i];
		}
#ifndef NDEBUG
		for (i = 0; i < k_artifact_effect_type_count; i++)
			assert(k_create_table[i] != NULL);
#endif
	}
	return k_create_table[type]();
}

t_artifact_effect::~t_artifact_effect()
{
}

bool t_artifact_effect::read(std::streambuf& stream)
{
	m_target = t_artifact_target(get<unsigned char>(stream));
	get<unsigned char>(stream); // nothing asks for this byte
	m_amount = get<long>(stream);
	return true;
}

bool t_artifact_effect::accept(t_artifact_effect_visitor& visitor)
{
	return visitor.visit(*this);
}

// How an effect stands in a file, behind the byte with its kind that the artifact writes:
//
//      +--------+---+--------------+-------- - -
//      | target | 0 |    amount    | the part of the class
//      +--------+---+--------------+-------- - -
//          1      1         4        bytes
//
//      t_aligned_bonus_base        alignment 1, hit points 2, speed 1
//      t_movement                  land 1, sea 1
//      t_combat                    melee 1, ranged 1
//      t_creature_growth           4 for each of 4 levels
//      t_fragment                  artifact 2, count 1
//      t_damage_bonus_base         melee 1, ranged 1, additional bonus 2, levels 1, type 1
//      t_income                    4 for each of 7 materials
//      t_single_spell              spell 2, the same for t_cast_once_in_combat_base
//      t_spell_with_attack_base    spell 2, melee 1, ranged 1
//      t_spell_charges_base        spell 2, spell points 2, points per round 1
//      t_skill_effect              skill 2
//      t_give_ability              ability 1
//      t_spell_list_effect         count 2, then 2 for each spell
//      t_spell_cost_base           the same, then percentage 1
//
// t_combined_effect has no target and no amount, but count 2, each effect with its kind, then
// count 2 and 1 for each artifact.
bool t_artifact_effect::write(std::streambuf& stream) const
{
	put<unsigned char>(stream, m_target);
	put<unsigned char>(stream, 0);
	put<long>(stream, m_amount);
	return true;
}

int t_artifact_effect::get_level() const
{
	return 0;
}

bool t_aligned_bonus_base::read(std::streambuf& stream)
{
	if (!t_artifact_effect::read(stream))
		return false;
	m_alignment = t_town_type(get<unsigned char>(stream));
	m_hit_points = get<short>(stream);
	m_speed = get<signed char>(stream);
	return true;
}

bool t_aligned_bonus_base::accept(t_artifact_effect_visitor& visitor)
{
	return visitor.visit_aligned_bonus(*this);
}

bool t_aligned_bonus_base::write(std::streambuf& stream) const
{
	if (!t_artifact_effect::write(stream))
		return false;
	put<unsigned char>(stream, m_alignment);
	put<short>(stream, m_hit_points);
	put<signed char>(stream, m_speed);
	return true;
}

bool t_movement::read(std::streambuf& stream)
{
	if (!t_artifact_effect::read(stream))
		return false;
	m_land = get<bool>(stream);
	m_sea = get<bool>(stream);
	return true;
}

bool t_movement::accept(t_artifact_effect_visitor& visitor)
{
	return visitor.visit_movement(*this);
}

bool t_movement::write(std::streambuf& stream) const
{
	if (!t_artifact_effect::write(stream))
		return false;
	put(stream, m_land);
	put(stream, m_sea);
	return true;
}

bool t_attack::read(std::streambuf& stream)
{
	m_melee = get<bool>(stream);
	m_ranged = get<bool>(stream);
	return true;
}

bool t_attack::write(std::streambuf& stream) const
{
	put(stream, m_melee);
	put(stream, m_ranged);
	return true;
}

bool t_combat::read(std::streambuf& stream)
{
	if (!t_artifact_effect::read(stream))
		return false;
	return t_attack::read(stream);
}

bool t_combat::accept(t_artifact_effect_visitor& visitor)
{
	return visitor.visit_combat(*this);
}

bool t_combat::write(std::streambuf& stream) const
{
	if (!t_artifact_effect::write(stream))
		return false;
	return t_attack::write(stream);
}

t_artifact_effect* t_creature_growth::create()
{
	return new t_creature_growth;
}

t_artifact_effect* t_creature_growth::clone() const
{
	return new t_creature_growth(*this);
}

// Retail bug: a file that ends inside of the bonus is not noticed, here and in t_income. The two
// functions that write do not notice a full disk either.
bool t_creature_growth::read(std::streambuf& stream)
{
	if (!t_artifact_effect::read(stream))
		return false;
	::read(stream, &m_bonus, sizeof(m_bonus));
	return true;
}

bool t_creature_growth::accept(t_artifact_effect_visitor& visitor)
{
	return visitor.visit_growth(*this);
}

bool t_creature_growth::write(std::streambuf& stream) const
{
	if (!t_artifact_effect::write(stream))
		return false;
	::write(stream, &m_bonus, sizeof(m_bonus));
	return true;
}

t_artifact_effect* t_fragment::clone() const
{
	return new t_fragment(*this);
}

t_artifact_effect* t_fragment::create()
{
	return new t_fragment;
}

bool t_fragment::read(std::streambuf& stream)
{
	if (!t_artifact_effect::read(stream))
		return false;
	m_artifact = t_artifact_type(get<unsigned short>(stream));
	m_count = get<unsigned char>(stream);
	return true;
}

// No visitor asks for fragments.
bool t_fragment::accept(t_artifact_effect_visitor& visitor)
{
	return false;
}

bool t_fragment::write(std::streambuf& stream) const
{
	if (!t_artifact_effect::write(stream))
		return false;
	put<unsigned short>(stream, m_artifact);
	put<unsigned char>(stream, m_count);
	return true;
}

bool t_damage_bonus_base::read(std::streambuf& stream)
{
	if (!t_artifact_effect::read(stream))
		return false;
	if (!t_attack::read(stream))
		return false;
	m_additional_bonus = get<short>(stream);
	m_levels_per_bonus = get<unsigned char>(stream);
	m_damage_type = t_damage_type(get<unsigned char>(stream));
	return true;
}

bool t_damage_bonus_base::accept(t_artifact_effect_visitor& visitor)
{
	return visitor.visit_damage(*this);
}

bool t_damage_bonus_base::write(std::streambuf& stream) const
{
	if (!t_artifact_effect::write(stream))
		return false;
	if (!t_attack::write(stream))
		return false;
	put<short>(stream, m_additional_bonus);
	put<unsigned char>(stream, m_levels_per_bonus);
	put<unsigned char>(stream, m_damage_type);
	return true;
}

t_artifact_effect* t_income::clone() const
{
	return new t_income(*this);
}

t_artifact_effect* t_income::create()
{
	return new t_income;
}

bool t_income::read(std::streambuf& stream)
{
	if (!t_artifact_effect::read(stream))
		return false;
	::read(stream, &m_bonus, sizeof(m_bonus));
	return true;
}

bool t_income::accept(t_artifact_effect_visitor& visitor)
{
	return visitor.visit_income(*this);
}

bool t_income::write(std::streambuf& stream) const
{
	if (!t_artifact_effect::write(stream))
		return false;
	::write(stream, &m_bonus, sizeof(m_bonus));
	return true;
}

bool t_single_spell::read(std::streambuf& stream)
{
	if (!t_artifact_effect::read(stream))
		return false;
	m_spell = t_spell(get<unsigned short>(stream));
	return true;
}

bool t_single_spell::accept(t_artifact_effect_visitor& visitor)
{
	return visitor.visit_spell(*this);
}

bool t_single_spell::write(std::streambuf& stream) const
{
	if (!t_artifact_effect::write(stream))
		return false;
	put<unsigned short>(stream, m_spell);
	return true;
}

int t_single_spell::get_level() const
{
	return get_spell_level(m_spell);
}

bool t_skill_effect::read(std::streambuf& stream)
{
	if (!t_artifact_effect::read(stream))
		return false;
	m_skill = t_skill_type(get<unsigned short>(stream));
	return true;
}

bool t_skill_effect::accept(t_artifact_effect_visitor& visitor)
{
	return visitor.visit_skill(*this);
}

bool t_skill_effect::write(std::streambuf& stream) const
{
	if (!t_artifact_effect::write(stream))
		return false;
	put<unsigned short>(stream, m_skill);
	return true;
}

int t_spell_charges_base::get_max_spell_points() const
{
	int points = get_spell_cost(m_spell) * m_amount;
	int points_per_round = m_points_per_round;

	if (points_per_round < 1)
		points_per_round = points;

	int rounds = (points + points_per_round - 1) / points_per_round;

	return rounds * points_per_round;
}

bool t_spell_charges_base::read(std::streambuf& stream)
{
	if (!t_single_spell::read(stream))
		return false;
	m_spell_points = get<short>(stream);
	m_points_per_round = get<unsigned char>(stream);
	return true;
}

bool t_spell_charges_base::accept(t_artifact_effect_visitor& visitor)
{
	return visitor.visit_spell_charges(*this);
}

bool t_spell_charges_base::write(std::streambuf& stream) const
{
	if (!t_single_spell::write(stream))
		return false;
	put<short>(stream, m_spell_points);
	put<unsigned char>(stream, m_points_per_round);
	return true;
}

bool t_spell_list_effect::read(std::streambuf& stream)
{
	if (!t_artifact_effect::read(stream))
		return false;

	int count = get<unsigned short>(stream);

	m_spells.clear();
	for (int i = 0; i < count; i++)
		m_spells.insert(t_spell(get<unsigned short>(stream)));
	return true;
}

bool t_spell_list_effect::accept(t_artifact_effect_visitor& visitor)
{
	return visitor.visit_spell_list(*this);
}

bool t_spell_list_effect::write(std::streambuf& stream) const
{
	if (!t_artifact_effect::write(stream))
		return false;

	t_spell_list::const_iterator i;

	put<unsigned short>(stream, m_spells.size());
	for (i = m_spells.begin(); i != m_spells.end(); i++)
		put<unsigned short>(stream, *i);
	return true;
}

bool t_spell_cost_base::read(std::streambuf& stream)
{
	if (!t_spell_list_effect::read(stream))
		return false;
	m_percentage = get<signed char>(stream);
	return true;
}

bool t_spell_cost_base::accept(t_artifact_effect_visitor& visitor)
{
	return visitor.visit_spell_cost(*this);
}

bool t_spell_cost_base::write(std::streambuf& stream) const
{
	if (!t_spell_list_effect::write(stream))
		return false;
	put<signed char>(stream, m_percentage);
	return true;
}

bool t_spell_with_attack_base::read(std::streambuf& stream)
{
	if (!t_single_spell::read(stream))
		return false;
	return t_attack::read(stream);
}

bool t_spell_with_attack_base::accept(t_artifact_effect_visitor& visitor)
{
	return visitor.visit_spell_attack(*this);
}

bool t_spell_with_attack_base::write(std::streambuf& stream) const
{
	if (!t_single_spell::write(stream))
		return false;
	return t_attack::write(stream);
}

void t_combined_effect::init(int set, std::vector<t_artifact_type> artifacts, t_artifact_effect_list effects)
{
	m_artifacts = artifacts;
	m_effects = effects;
	m_set = set;
}

// The set is no effect of its own: t_hero::accept asks accept_effects when the
// hero wears all of it.
bool t_combined_effect::accept(t_artifact_effect_visitor& visitor)
{
	return false;
}

bool t_combined_effect::accept_effects(t_artifact_effect_visitor& visitor)
{
	int count = m_effects.size();

	for (int i = 0; i < count; i++)
	{
		if (m_effects[i]->accept(visitor))
			return true;
	}
	return false;
}

// The number of the set follows from its first artifact.
bool t_combined_effect::read(std::streambuf& stream)
{
	int count = get<unsigned short>(stream);
	int i;

	m_effects.clear();
	m_effects.reserve(count);
	for (i = 0; i < count; i++)
	{
		t_artifact_effect_type           type = t_artifact_effect_type(get<unsigned char>(stream));
		t_counted_ptr<t_artifact_effect> effect = create_effect(type);

		if (!effect->read(stream))
			return false;
		m_effects.push_back(effect);
	}

	count = get<unsigned short>(stream);
	m_artifacts.clear();
	m_artifacts.reserve(count);
	for (i = 0; i < count; i++)
	{
		t_artifact_type artifact = t_artifact_type(get<unsigned char>(stream));

		m_artifacts.push_back(artifact);
		if (i == 0)
		{
			switch (artifact)
			{
			case k_artifact_cloak_of_darkness:
			case k_artifact_ring_of_light:
				m_set = k_combination_light_and_darkness;
				break;
			case k_artifact_necklace_of_balance:
			case k_artifact_flame_of_chaos:
			case k_artifact_ice_scales:
				m_set = k_combination_balance;
				break;
			case k_artifact_tiger_armor:
			case k_artifact_tiger_helm:
			case k_artifact_frost_hammer:
				m_set = k_combination_tiger;
				break;
			case k_artifact_harmonic_chainmail:
			case k_artifact_necklace_of_muses:
			case k_artifact_aiffes_mandolin:
				m_set = k_combination_music;
				break;
			case k_artifact_archmages_hat:
			case k_artifact_staff_of_disruption:
			case k_artifact_wayfaring_boots:
			case k_artifact_ring_of_flares:
			case k_artifact_angelfeather_cloak:
				m_set = k_combination_archmage;
				break;
			}
		}
	}
	return true;
}

bool t_combined_effect::write(std::streambuf& stream) const
{
	int count;
	int i;

	put<unsigned short>(stream, m_effects.size());
	count = m_effects.size();
	for (i = 0; i < count; i++)
	{
		put<unsigned char>(stream, m_effects[i]->get_effect());
		if (!m_effects[i]->write(stream))
			return false;
	}

	count = m_artifacts.size();
	put<unsigned short>(stream, count);
	for (i = 0; i < count; i++)
		put<unsigned char>(stream, m_artifacts[i]);
	return true;
}

bool t_cast_once_in_combat_base::accept(t_artifact_effect_visitor& visitor)
{
	return visitor.visit_cast_once(*this);
}
