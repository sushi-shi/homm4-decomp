#include "precompiled.h"

#include "default_artifacts.h"

#include <string>

#include "alignment_relationship.h"
#include "artifact.h"
#include "artifact_combination.h"
#include "artifact_prop_ability.h"
#include "artifact_properties.h"
#include "artifact_props.h"
#include "artifact_type.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "elements_of.h"
#include "enum_operators.h"
#include "hero_class.h"
#include "keyword_replacer.h"
#include "spell_properties.h"
#include "streambuf_operators.h"
#include "terrain_type.h"

using namespace t_artifact_prop;

namespace
{
	struct t_artifact_definition : public t_counted_object
	{
		t_artifact_definition()
		{
		}
		t_artifact_definition(t_artifact_effect* effect)
		{
			effects.push_back(effect);
		}

		t_artifact_effect_list effects;
	}; // SIZE(t_artifact_definition, 0x18)

	// The effects of an artifact. Copies share the list.
	class t_trait_base
	{
	public:
		t_trait_base()
		{
			m_definition = new t_artifact_definition;
		}
		t_trait_base(t_artifact_effect* effect)
		{
			m_definition = new t_artifact_definition(effect);
		}

		t_trait_base operator<<(t_trait_base const& other);
		t_trait_base operator<<(t_artifact_effect* effect)
		{
			m_definition->effects.push_back(effect);
			return *this;
		}

		t_artifact_effect_list const& get_effects() const
		{
			return m_definition->effects;
		}

	protected:
		int                                  m_unknown; // Dead in retail (never used): neither the debug build nor Complete names it
		t_counted_ptr<t_artifact_definition> m_definition;
	};

	// The effects that belong to an artifact or to a class of heroes.
	//
	// Evidence: the executable has these members in the round of templates that are defined outside
	// of their class, and the operator for a base in front of the one for an effect.
	template <class t_type>
	class t_artifact_trait : public t_trait_base
	{
	public:
		t_artifact_trait();
		t_artifact_trait(t_type type);
		t_artifact_trait(t_type type, t_artifact_effect* effect);
		t_artifact_trait(t_type type, t_trait_base base);

		t_type get_type() const;

		t_artifact_trait operator<<(t_artifact_effect* effect);
		t_artifact_trait operator<<(t_trait_base const& other);

	protected:
		t_type m_type;
	};

	template <class t_type>
	t_artifact_trait<t_type>::t_artifact_trait()
	{
		m_type = t_type(-1);
	}

	template <class t_type>
	t_artifact_trait<t_type>::t_artifact_trait(t_type type)
	{
		m_type = type;
	}

	template <class t_type>
	t_artifact_trait<t_type>::t_artifact_trait(t_type type, t_artifact_effect* effect)
		: t_trait_base(effect)
	{
		m_type = type;
		m_definition = new t_artifact_definition(effect);
	}

	template <class t_type>
	t_artifact_trait<t_type>::t_artifact_trait(t_type type, t_trait_base base)
		: t_trait_base(base)
	{
		m_type = type;
	}

	template <class t_type>
	t_type t_artifact_trait<t_type>::get_type() const
	{
		return m_type;
	}

	template <class t_type>
	t_artifact_trait<t_type> t_artifact_trait<t_type>::operator<<(t_artifact_effect* effect)
	{
		t_trait_base::operator<<(effect);
		return *this;
	}

	template <class t_type>
	t_artifact_trait<t_type> t_artifact_trait<t_type>::operator<<(t_trait_base const& other)
	{
		t_trait_base::operator<<(other);
		return *this;
	}
}

VA(0x00659230, 0x54)
t_trait_base t_trait_base::operator<<(t_trait_base const& other)
{
	t_artifact_effect_list::const_iterator effect = other.get_effects().begin();
	t_artifact_effect_list::const_iterator end = other.get_effects().end();

	for (; effect != end; ++effect)
		m_definition->effects.push_back(*effect);
	return *this;
}

// Adds the spells that have one of the properties.
void add_spells(t_spell_list_effect* effect, int properties)
{
	for (t_spell spell = t_spell(0); spell != k_spell_count; enum_incr(spell))
		if (spell_is(spell, properties))
			effect->add(spell);
}

// The spells of a level.
VA(0x0065ec80, 0x1a2)
static t_artifact_effect* get_spell_book(int level)
{
	t_spell_list_effect* effect =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_book>(k_artifact_target_owner, 0);
	t_spell              spell;

	for (spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
		if (get_spell_level(spell) == level && is_teachable(spell))
			effect->add(spell);
	return effect;
}

VA(0x0065ee30, 0x1a2)
static t_artifact_effect* get_spell_book(t_town_type alignment)
{
	t_spell_list_effect* effect =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_book>(k_artifact_target_owner, 0);
	t_spell              spell;

	for (spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
		if (get_spell_alignment(spell) == alignment && is_teachable(spell))
			effect->add(spell);
	return effect;
}

VA(0x0065efe0, 0x27)
static t_artifact_effect* get_health(int amount)
{
	return new t_effect<t_artifact_effect, k_artifact_effect_health>(k_artifact_target_owner, amount);
}

VA(0x0065f010, 0x2f)
static t_artifact_effect* get_armor(int amount)
{
	return new t_effect<t_combat, k_artifact_effect_defense>(true, true, k_artifact_target_owner, amount);
}

// For the creatures of the hero.
VA(0x0065f040, 0x35)
static t_artifact_effect* get_defense(int amount)
{
	return new t_effect<t_combat, k_artifact_effect_defense>(
		true, true, k_artifact_target_friendly_creatures, amount);
}

VA(0x0065f080, 0x176)
static t_artifact_trait<t_artifact_type> get_shield(int amount)
{
	t_artifact_trait<t_artifact_type> result;

	result << get_defense(amount);
	result << get_armor(30);
	return result;
}

// The spell works on the target in each combat.
VA(0x0065f220, 0x34)
static t_artifact_effect* get_spell_effect(t_spell spell, t_artifact_target target, int amount = 0)
{
	return new t_effect<t_single_spell, k_artifact_effect_spell>(spell, target, amount);
}

VA(0x0065f260, 0x39)
static t_artifact_effect* get_cast_once_in_combat(t_spell spell, t_artifact_target target, int amount)
{
	t_effect<t_cast_once_in_combat_base, k_artifact_effect_cast_once_in_combat>* effect =
		new t_effect<t_cast_once_in_combat_base, k_artifact_effect_cast_once_in_combat>;

	effect->init(spell, target, amount);
	return effect;
}

VA(0x0065f2a0, 0x162)
static t_trait_base get_magic_armor(t_spell spell)
{
	return t_trait_base() << get_armor(200) << get_spell_effect(spell, k_artifact_target_owner);
}

VA(0x0065f4d0, 0x154)
static t_trait_base get_magic_shield(t_spell spell)
{
	return t_trait_base() << get_shield(30) << get_spell_effect(spell, k_artifact_target_friendly_creatures);
}

// More creatures of all levels.
VA(0x0065f630, 0x43)
static t_artifact_effect* get_statue(int amount)
{
	t_creature_growth* effect = new t_creature_growth;

	for (int level = 0; level < t_creature_growth::k_level_count; level++)
		effect->set_bonus(level, amount);
	return effect;
}

// Retail bug: the text says that the four pieces can be joined to the Statue of Legion. Nothing in
// the game asks for t_fragment, so they stay four pieces.
VA(0x0065f680, 0x13d)
static t_artifact_trait<t_artifact_type> get_statue_piece(int level, int amount)
{
	t_artifact_trait<t_artifact_type> result;

	result << new t_fragment(k_artifact_statue_of_legion, 4);

	t_creature_growth* effect = new t_creature_growth;

	effect->set_bonus(level, amount);
	result << effect;
	return result;
}

// Retail bug: the text says that all friendly targets are immune to Fear. The heroes are not, not
// even the one who wears it: this target means creatures only. The Mind Shield, the Helm of Vision
// and the Crystal of Memory name the heroes, too.
VA(0x0065f850, 0x165)
static t_artifact_trait<t_artifact_type> get_badge_of_courage()
{
	t_artifact_trait<t_artifact_type> result(k_artifact_badge_of_courage);
	t_spell_list_effect*              effect =
		new t_effect<t_spell_list_effect, k_artifact_effect_immunity>(k_artifact_target_friendly_creatures, 0);

	add_spells(effect, k_spell_property_fear);
	result << effect;
	return result;
}

VA(0x0065f9c0, 0x3c)
static t_artifact_effect* get_income(t_material material, int amount)
{
	return new t_income(material, amount);
}

// All spells cost less.
VA(0x00659290, 0x16c)
t_artifact_effect* get_spell_cost_effect(t_artifact_target target, int amount, int percentage)
{
	t_spell_list_effect* effect =
		new t_effect<t_spell_cost_base, k_artifact_effect_spell_cost>(target, amount, percentage);
	t_spell              spell;

	for (spell = t_spell(0); spell != k_spell_count; enum_incr(spell))
		effect->add(spell);
	return effect;
}

VA(0x0065fa00, 0x30f)
static t_trait_base get_supreme_artifact(t_town_type alignment, t_spell spell_1, t_spell spell_2)
{
	t_trait_base result;

	result << new t_effect<t_aligned_bonus_base, k_artifact_effect_aligned_bonus>(
		alignment, 50, 50, 2, k_artifact_target_all);

	t_town_type other;

	for (other = t_town_type(0); other != k_town_type_count; enum_incr(other))
	{
		if (get_alignment_relationship(alignment, other) != k_alignment_opposed)
			continue;
		result << new t_effect<t_aligned_bonus_base, k_artifact_effect_aligned_bonus>(
			other, -33, -33, -2, k_artifact_target_all);
	}
	result << new t_effect<t_single_spell, k_artifact_effect_spell>(spell_1, k_artifact_target_all, 0);
	result << new t_effect<t_single_spell, k_artifact_effect_spell>(spell_2, k_artifact_target_all, 0);

	t_spell_list_effect* cost =
		new t_effect<t_spell_cost_base, k_artifact_effect_spell_cost>(k_artifact_target_all, 0, -50);
	t_spell_list_effect* power =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_power>(k_artifact_target_all, 100);

	for (t_spell spell = t_spell(0); spell != k_spell_count; enum_incr(spell))
	{
		if (get_spell_alignment(spell) != alignment)
			continue;
		if (has_strength(spell))
			power->add(spell);
		else
			cost->add(spell);
	}
	return result << power << cost;
}

VA(0x0065fd60, 0x193)
static t_artifact_trait<t_artifact_type> get_caduceus()
{
	t_artifact_trait<t_artifact_type> result(k_artifact_caduceus);

	result << new t_effect<t_skill_effect, k_artifact_effect_skill>(k_skill_resurrection, 20);

	t_spell_list_effect* effect =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_power>(k_artifact_target_owner, 100);

	for (t_spell spell = t_spell(0); spell != k_spell_count; enum_incr(spell))
		if (has_strength(spell) && is_healing(spell))
			effect->add(spell);
	result << effect;
	return result;
}

VA(0x0065ff00, 0x14e)
static t_artifact_trait<t_artifact_type> get_mana(int amount, int recovery)
{
	t_artifact_trait<t_artifact_type> result;

	result << new t_effect<t_artifact_effect, k_artifact_effect_spell_points>(k_artifact_target_owner, amount);
	result << new t_effect<t_artifact_effect, k_artifact_effect_spell_point_recovery>(
		k_artifact_target_owner, recovery);
	return result;
}

VA(0x00660050, 0x35)
static t_artifact_effect* get_movement(int amount, bool land, bool sea)
{
	return new t_effect<t_movement, k_artifact_effect_movement>(amount, land, sea);
}

VA(0x00660090, 0x35)
static t_artifact_effect* get_weapon(bool melee, bool ranged, int amount)
{
	return new t_effect<t_combat, k_artifact_effect_weapon>(melee, ranged, k_artifact_target_owner, amount);
}

VA(0x006600d0, 0x3b)
static t_artifact_effect* get_defense(bool melee, bool ranged, t_artifact_target target, int amount)
{
	return new t_effect<t_combat, k_artifact_effect_defense>(melee, ranged, target, amount);
}

VA(0x00660110, 0x16b)
static t_artifact_trait<t_artifact_type> get_sword(int damage, int defense)
{
	t_artifact_trait<t_artifact_type> result;

	result << get_weapon(true, false, damage);
	result << get_defense(true, false, k_artifact_target_owner, defense);
	return result;
}

VA(0x00660280, 0x4a)
static t_artifact_effect* get_magic_weapon(int amount, int additional_bonus, int levels_per_bonus, bool melee,
                                           bool ranged, t_damage_type type)
{
	return new t_effect<t_damage_bonus_base, k_artifact_effect_magic_weapon>(
		amount, additional_bonus, levels_per_bonus, melee, ranged, type);
}

VA(0x006602d0, 0x73)
static t_artifact_effect* get_spell_charges(t_spell spell, int charges, int points_per_round)
{
	return new t_effect<t_spell_charges_base, k_artifact_effect_spell_charges>(spell, charges, points_per_round);
}

VA(0x00660350, 0x6f)
static t_artifact_effect* get_potion(t_spell spell)
{
	return new t_effect<t_spell_charges_base, k_artifact_effect_spell_charges>(spell, 1, 0);
}

VA(0x006603c0, 0x3c)
static t_artifact_effect* get_spell_attack(t_spell spell, bool melee, bool ranged, int chance)
{
	return new t_effect<t_spell_with_attack_base, k_artifact_effect_spell_with_attack>(spell, melee, ranged, chance);
}

VA(0x00660400, 0x2e)
static t_artifact_effect* get_skill(t_skill_type skill, int amount)
{
	return new t_effect<t_skill_effect, k_artifact_effect_skill>(skill, amount);
}

VA(0x00660430, 0x2d)
static t_artifact_effect* get_speed(t_artifact_target target, int amount)
{
	return new t_effect<t_artifact_effect, k_artifact_effect_speed>(target, amount);
}

// For the creatures of the hero.
VA(0x00660460, 0x2d)
static t_artifact_effect* get_damage(int amount)
{
	return new t_effect<t_artifact_effect, k_artifact_effect_creature_attack>(
		k_artifact_target_friendly_creatures, amount);
}

VA(0x00660490, 0x2d)
static t_artifact_effect* get_resistance(t_artifact_target target, int amount)
{
	return new t_effect<t_artifact_effect, k_artifact_effect_magic_resistance>(target, amount);
}

VA(0x006604c0, 0x2d)
static t_artifact_effect* get_combat_movement(t_artifact_target target, int amount)
{
	return new t_effect<t_artifact_effect, k_artifact_effect_combat_movement>(target, amount);
}

VA(0x006604f0, 0x16f)
static t_artifact_trait<t_artifact_type> get_morale(int amount)
{
	t_artifact_trait<t_artifact_type> result;

	result << new t_effect<t_artifact_effect, k_artifact_effect_morale>(k_artifact_target_owner, amount);
	result << new t_effect<t_artifact_effect, k_artifact_effect_morale>(k_artifact_target_friendly_heroes, amount);
	result << new t_effect<t_artifact_effect, k_artifact_effect_morale>(k_artifact_target_friendly_creatures, amount);
	return result;
}

VA(0x00660660, 0x16f)
static t_artifact_trait<t_artifact_type> get_luck(int amount)
{
	t_artifact_trait<t_artifact_type> result;

	result << new t_effect<t_artifact_effect, k_artifact_effect_luck>(k_artifact_target_owner, amount);
	result << new t_effect<t_artifact_effect, k_artifact_effect_luck>(k_artifact_target_friendly_heroes, amount);
	result << new t_effect<t_artifact_effect, k_artifact_effect_luck>(k_artifact_target_friendly_creatures, amount);
	return result;
}

VA(0x006607d0, 0x27)
static t_artifact_effect* get_scouting(int amount)
{
	return new t_effect<t_artifact_effect, k_artifact_effect_scouting>(k_artifact_target_owner, amount);
}

// The hero walks on this terrain as fast as on grass.
VA(0x00659420, 0x27)
t_effect<t_artifact_effect, k_artifact_effect_terrain>* get_terrain(t_terrain_type terrain)
{
	return new t_effect<t_artifact_effect, k_artifact_effect_terrain>(k_artifact_target_owner, terrain);
}

static t_artifact_effect* get_parchment_effect(t_spell spell)
{
	return new t_effect<t_single_spell, k_artifact_effect_parchment>(
		spell, k_artifact_target_owner, 0);
}

static t_artifact_effect* get_immunity(t_spell spell, t_artifact_target target)
{
	t_spell_list_effect* effect = new t_effect<t_spell_list_effect, k_artifact_effect_immunity>(target, 0);

	effect->add(spell);
	return effect;
}

VA(0x00660800, 0x1f0)
static t_artifact_trait<t_artifact_type> get_immunity(t_spell spell)
{
	t_artifact_trait<t_artifact_type> result;

	result << get_immunity(spell, k_artifact_target_friendly_creatures);
	result << get_immunity(spell, k_artifact_target_friendly_heroes);
	result << get_immunity(spell, k_artifact_target_owner);
	return result;
}

VA(0x006609f0, 0x235)
static t_artifact_trait<t_artifact_type> get_mind_shield()
{
	t_artifact_trait<t_artifact_type>                          result;
	t_effect<t_spell_list_effect, k_artifact_effect_immunity>* effect;

	effect = new t_effect<t_spell_list_effect, k_artifact_effect_immunity>(k_artifact_target_owner, 0);
	add_spells(effect, k_spell_property_mind);
	result << effect;
	effect = new t_effect<t_spell_list_effect, k_artifact_effect_immunity>(k_artifact_target_friendly_creatures, 0);
	add_spells(effect, k_spell_property_mind);
	result << effect;
	effect = new t_effect<t_spell_list_effect, k_artifact_effect_immunity>(k_artifact_target_friendly_heroes, 0);
	add_spells(effect, k_spell_property_mind);
	result << effect;
	return result;
}

// Immune to the spells that end other spells.
static void add_ring_of_permanency(
	t_effect<t_spell_list_effect, k_artifact_effect_immunity>* effect)
{
	effect->add(k_spell_dispel);
	effect->add(k_spell_mass_dispel);
	effect->add(k_spell_cancellation);
	effect->add(k_spell_mass_cancellation);
	effect->add(k_spell_steal_enchantment);
	effect->add(k_spell_steal_all_enchantments);
}

VA(0x00660c30, 0x359)
static t_artifact_trait<t_artifact_type> get_ring_of_permanency()
{
	t_artifact_trait<t_artifact_type>                          result;
	t_effect<t_spell_list_effect, k_artifact_effect_immunity>* effect;

	effect = new t_effect<t_spell_list_effect, k_artifact_effect_immunity>(k_artifact_target_owner, 0);
	add_ring_of_permanency(effect);
	result << effect;
	effect = new t_effect<t_spell_list_effect, k_artifact_effect_immunity>(k_artifact_target_friendly_creatures, 0);
	add_ring_of_permanency(effect);
	result << effect;
	effect = new t_effect<t_spell_list_effect, k_artifact_effect_immunity>(k_artifact_target_friendly_heroes, 0);
	add_ring_of_permanency(effect);
	result << effect;
	return result;
}

VA(0x00660f90, 0x1b0)
static t_artifact_effect* get_elemental_ring()
{
	t_spell_list_effect* effect =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_power>(k_artifact_target_owner, 100);

	effect->add(k_spell_summon_air_elemental);
	effect->add(k_spell_summon_earth_elemental);
	effect->add(k_spell_summon_fire_elemental);
	effect->add(k_spell_summon_water_elemental);
	return effect;
}

VA(0x00661140, 0x15f)
static t_artifact_trait<t_artifact_type> get_scroll(t_spell spell)
{
	t_artifact_trait<t_artifact_type> result(k_artifact_scroll);

	result << new t_effect<t_single_spell, k_artifact_effect_scroll>(spell, k_artifact_target_owner, 0);

	t_spell_list_effect* effect =
		new t_effect<t_spell_cost_base, k_artifact_effect_spell_cost>(k_artifact_target_owner, 0, -50);

	effect->add(spell);
	result << effect;
	return result;
}

VA(0x006612a0, 0x1ab)
static t_artifact_effect* get_summoning_scarab()
{
	t_spell_list_effect* effect =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_power>(k_artifact_target_owner, 100);

	add_spells(effect, k_spell_property_summoning);
	return effect;
}

VA(0x00661450, 0x178)
static t_artifact_effect* get_staff_of_death()
{
	t_spell_list_effect* effect =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_power>(k_artifact_target_owner, 50);

	effect->add(k_spell_poison);
	effect->add(k_spell_raise_ghost);
	effect->add(k_spell_raise_skeletons);
	effect->add(k_spell_raise_vampires);
	effect->add(k_spell_animate_dead);
	effect->add(k_spell_life_drain);
	effect->add(k_spell_plague);
	effect->add(k_spell_death_call);
	effect->add(k_spell_hand_of_death);
	return effect;
}

VA(0x006615d0, 0x19d)
static t_artifact_effect* get_staff_of_enchantment()
{
	t_spell_list_effect* effect =
		new t_effect<t_spell_cost_base, k_artifact_effect_spell_cost>(k_artifact_target_owner, 0, -50);
	t_spell              spell;

	for (spell = t_spell(0); spell != k_spell_count; enum_incr(spell))
		if (get_spell_alignment(spell) == k_town_order && is_teachable(spell))
			effect->add(spell);
	return effect;
}

VA(0x00661770, 0x1a5)
static t_artifact_effect* get_staff_of_summoning()
{
	t_spell_list_effect* effect =
		new t_effect<t_spell_cost_base, k_artifact_effect_spell_cost>(k_artifact_target_owner, 0, -50);

	add_spells(effect, k_spell_property_summoning);
	return effect;
}

// Retail bug: the text says all Chaos spells that do direct damage. Fireball is missing.
VA(0x00661920, 0x1ca)
static t_artifact_effect* get_staff_of_the_witch_king()
{
	t_spell_list_effect* effect =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_power>(k_artifact_target_owner, 50);

	effect->add(k_spell_magic_arrow);
	effect->add(k_spell_burning_hands);
	effect->add(k_spell_firebreathing);
	effect->add(k_spell_fire_bolt);
	effect->add(k_spell_fire_ring);
	effect->add(k_spell_lightning);
	effect->add(k_spell_implosion);
	effect->add(k_spell_inferno);
	effect->add(k_spell_armageddon);
	effect->add(k_spell_chain_lightning);
	effect->add(k_spell_disintegrate);
	return effect;
}

VA(0x00661af0, 0x2a)
static t_artifact_effect* get_ability(t_creature_ability ability)
{
	return new t_give_ability(ability, k_artifact_target_owner);
}

VA(0x00661b20, 0x2e)
static t_artifact_effect* get_ability(t_creature_ability ability, t_artifact_target target)
{
	return new t_give_ability(ability, target);
}

// Retail bug: the text says 25 percent more movement at sea, and the skills of a hero with
// Seamanship 20 percent higher. This gives 50 percent and all friendly creatures the 20, and
// nobody asks for the skill.
VA(0x00661b50, 0x173)
static t_artifact_trait<t_artifact_type> get_logbook()
{
	t_artifact_trait<t_artifact_type> result;

	result << get_movement(50, false, true);
	result << new t_effect<t_artifact_effect, k_artifact_effect_logbook>(k_artifact_target_friendly_creatures, 20);
	return result;
}

// What a hero gets who wears all the artifacts of a set.
VA(0x00661d10, 0x598)
static t_artifact_effect* get_combined_effect(int set)
{
	t_effect<t_combined_effect, k_artifact_effect_combined>* result =
		new t_effect<t_combined_effect, k_artifact_effect_combined>;
	t_artifact_effect_list                                   effects; // Dead in retail (never used)
	std::vector<t_artifact_type>                             artifacts;
	t_artifact_trait<t_artifact_type>                        trait;

	switch (set)
	{
	case k_combination_light_and_darkness:
		artifacts.push_back(k_artifact_cloak_of_darkness);
		artifacts.push_back(k_artifact_ring_of_light);
		trait << get_cast_once_in_combat(k_spell_guardian_angel, k_artifact_target_owner, 1);
		break;
	case k_combination_balance:
		artifacts.push_back(k_artifact_necklace_of_balance);
		artifacts.push_back(k_artifact_flame_of_chaos);
		artifacts.push_back(k_artifact_ice_scales);
		trait << get_spell_effect(k_spell_magic_mirror, k_artifact_target_owner);
		break;
	case k_combination_tiger:
		artifacts.push_back(k_artifact_tiger_armor);
		artifacts.push_back(k_artifact_tiger_helm);
		artifacts.push_back(k_artifact_frost_hammer);
		trait << get_ability(k_ability_regeneration);
		trait << get_spell_effect(k_spell_dragon_strength, k_artifact_target_owner);
		break;
	case k_combination_music:
		artifacts.push_back(k_artifact_harmonic_chainmail);
		artifacts.push_back(k_artifact_necklace_of_muses);
		artifacts.push_back(k_artifact_aiffes_mandolin);
		trait << get_spell_attack(k_spell_song_of_peace, true, false, 100);
		break;
	case k_combination_archmage:
		artifacts.push_back(k_artifact_archmages_hat);
		artifacts.push_back(k_artifact_staff_of_disruption);
		artifacts.push_back(k_artifact_wayfaring_boots);
		artifacts.push_back(k_artifact_ring_of_flares);
		artifacts.push_back(k_artifact_angelfeather_cloak);
		trait << get_ability(k_ability_ignore_magic_resistance);
		break;
	default:
		delete result;
		return NULL;
	}
	result->init(set, artifacts, trait.get_effects());
	return result;
}

// Adds the spells of an alignment.
//
// Evidence: the compiler left no function of its own. The Mac's five callers show where the loop
// starts (the value before the first one, plus 1, kept on the stack as enum_add leaves it) and that
// both arguments are passed by value. The braces are those of
// t_adventure_ai::build_damage_spell_list, the other loop of this shape. Without them the callers
// copy too much with the compiler of the Chinese edition.
static void add_spells(t_spell_list_effect* effect, t_town_type alignment)
{
	for (t_spell spell = enum_add(k_spell_none, 1); spell < k_spell_count; enum_incr(spell))
	{
		if (get_spell_alignment(spell) == alignment)
			effect->add(spell);
	}
}

VA(0x006622b0, 0x1ea)
static t_artifact_trait<t_artifact_type> get_cloak_of_darkness()
{
	t_artifact_trait<t_artifact_type> result;

	result << get_defense(true, true, k_artifact_target_owner, 100);

	t_spell_list_effect* effect =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_power>(k_artifact_target_owner, 25);

	add_spells(effect, k_town_death);
	result << effect;
	result << get_spell_effect(k_spell_protection_from_life, k_artifact_target_owner);
	result << get_combined_effect(k_combination_light_and_darkness);
	return result;
}

VA(0x006624a0, 0x1ed)
static t_artifact_trait<t_artifact_type> get_ring_of_light()
{
	t_artifact_trait<t_artifact_type> result;

	result << get_magic_weapon(10, 0, 1, true, true, k_damage_normal);

	t_spell_list_effect* effect =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_power>(k_artifact_target_owner, 25);

	add_spells(effect, k_town_life);
	result << effect;
	result << get_spell_effect(k_spell_protection_from_death, k_artifact_target_owner);
	result << get_combined_effect(k_combination_light_and_darkness);
	return result;
}

VA(0x00662690, 0x1b4)
static t_artifact_trait<t_artifact_type> get_tiger_armor()
{
	t_artifact_trait<t_artifact_type> result;

	result << get_defense(true, true, k_artifact_target_owner, 250);
	result << get_speed(k_artifact_target_owner, 2);
	result << get_combat_movement(k_artifact_target_owner, 600);
	result << get_combined_effect(k_combination_tiger);
	return result;
}

VA(0x00662850, 0x1a8)
static t_artifact_trait<t_artifact_type> get_tiger_helm()
{
	t_artifact_trait<t_artifact_type> result;

	result << get_defense(true, true, k_artifact_target_owner, 50);
	result << get_magic_weapon(5, 0, 1, true, true, k_damage_normal);
	result << get_ability(k_ability_first_strike_immunity);
	result << get_combined_effect(k_combination_tiger);
	return result;
}

VA(0x00662a00, 0x179)
static t_artifact_trait<t_artifact_type> get_frost_hammer()
{
	t_artifact_trait<t_artifact_type> result;

	result << get_weapon(true, false, 250);
	result << get_spell_effect(k_spell_freeze, k_artifact_target_owner);
	result << get_combined_effect(k_combination_tiger);
	return result;
}

VA(0x00662b80, 0x1b9)
static t_artifact_trait<t_artifact_type> get_necklace_of_balance()
{
	t_artifact_trait<t_artifact_type> result;
	t_spell_list_effect*              effect =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_power>(k_artifact_target_owner, 25);

	add_spells(effect, k_town_order);
	add_spells(effect, k_town_chaos);
	result << effect;
	result << get_combined_effect(k_combination_balance);
	return result;
}

VA(0x00662d40, 0x1b7)
static t_artifact_trait<t_artifact_type> get_aiffes_mandolin()
{
	t_artifact_trait<t_artifact_type> result;

	result << get_scroll(k_spell_song_of_peace);
	result << get_scroll(k_spell_mass_spiritual_fervor);
	result << get_scroll(k_spell_evil_hour);
	result << get_combined_effect(k_combination_music);
	return result;
}

VA(0x00662f00, 0x1d6)
static t_artifact_trait<t_artifact_type> get_flame_of_chaos()
{
	t_artifact_trait<t_artifact_type> result;
	t_spell_list_effect*              effect =
		new t_effect<t_spell_cost_base, k_artifact_effect_spell_cost>(k_artifact_target_owner, -2, 0);

	add_spells(effect, k_town_chaos);
	result << effect;
	result << get_spell_effect(k_spell_protection_from_order, k_artifact_target_owner);
	result << get_spell_effect(k_spell_cold_resistance, k_artifact_target_owner);
	result << get_combined_effect(k_combination_balance);
	return result;
}

VA(0x006630e0, 0x1d6)
static t_artifact_trait<t_artifact_type> get_ice_scales()
{
	t_artifact_trait<t_artifact_type> result;
	t_spell_list_effect*              effect =
		new t_effect<t_spell_cost_base, k_artifact_effect_spell_cost>(k_artifact_target_owner, -2, 0);

	add_spells(effect, k_town_order);
	result << effect;
	result << get_spell_effect(k_spell_protection_from_chaos, k_artifact_target_owner);
	result << get_spell_effect(k_spell_fire_resistance, k_artifact_target_owner);
	result << get_combined_effect(k_combination_balance);
	return result;
}

VA(0x006632c0, 0x176)
static t_artifact_trait<t_artifact_type> get_staff_of_disruption()
{
	t_artifact_trait<t_artifact_type> result;

	result << get_mana(10, 0);
	result << get_ability(k_ability_ignore_wards);
	result << get_combined_effect(k_combination_archmage);
	return result;
}

VA(0x00663460, 0x199)
static t_artifact_trait<t_artifact_type> get_ring_of_flares()
{
	t_artifact_trait<t_artifact_type> result;

	result << get_mana(10, 0);
	result << get_spell_cost_effect(k_artifact_target_owner, -2, 0);
	result << get_combined_effect(k_combination_archmage);
	return result;
}

VA(0x00665460, 0x1eb)
static t_artifact_effect* get_demonary(int amount)
{
	t_spell_list_effect* effect =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_power>(k_artifact_target_owner, amount);

	effect->add(k_spell_summon_imps);
	effect->add(k_spell_summon_cerberus);
	effect->add(k_spell_summon_venom_spawn);
	effect->add(k_spell_summon_devils);
	effect->add(k_spell_summon_ice_demon);
	return effect;
}

VA(0x00659450, 0x5526)
static t_artifact_trait<t_artifact_type> const* get_definitions(int& count)
{
	DATA_AT(0x00ab7518)
	static t_artifact_trait<t_artifact_type> const k_definitions[] = {
		t_artifact_trait<t_artifact_type>(k_artifact_adamantine_armor, get_armor(500)),
		t_artifact_trait<t_artifact_type>(k_artifact_adamantine_shield, get_shield(50)),
		t_artifact_trait<t_artifact_type>(k_artifact_amulet_of_fear,
			get_spell_effect(k_spell_fear, k_artifact_target_owner)),
		t_artifact_trait<t_artifact_type>(k_artifact_amulet_of_the_undertaker, get_skill(k_skill_necromancy, 10)),
		// Retail bug: the text says 5 percent, and 20 for a hero without the skill. Here and with
		// the Necklace of Charm (15) and the Statesman's Medal (30) such a hero should have what
		// the Basic skill gives, but gets only the bonus: 10, 5 and 10.
		t_artifact_trait<t_artifact_type>(k_artifact_ankh_of_life, get_skill(k_skill_resurrection, 10)),
		t_artifact_trait<t_artifact_type>(k_artifact_apprentices_handbook, get_spell_book(1)),
		t_artifact_trait<t_artifact_type>(k_artifact_archmages_spellbook, get_spell_book(5)),
		t_artifact_trait<t_artifact_type>(k_artifact_armor_of_chaos, get_magic_armor(k_spell_protection_from_order)),
		t_artifact_trait<t_artifact_type>(k_artifact_armor_of_darkness,
			get_magic_armor(k_spell_protection_from_life)),
		t_artifact_trait<t_artifact_type>(k_artifact_armor_of_light, get_magic_armor(k_spell_protection_from_death)),
		t_artifact_trait<t_artifact_type>(k_artifact_armor_of_order, get_magic_armor(k_spell_protection_from_chaos)),
		t_artifact_trait<t_artifact_type>(k_artifact_arrow_of_slaying, get_ability(k_ability_ranged_giantslayer)),
		t_artifact_trait<t_artifact_type>(k_artifact_arrow_of_stunning, get_ability(k_ability_ranged_stun)),
		t_artifact_trait<t_artifact_type>(k_artifact_axe, get_weapon(true, false, 80))
			<< get_speed(k_artifact_target_owner, -1),
		t_artifact_trait<t_artifact_type>(k_artifact_axe_of_legends, get_weapon(true, false, 80)) << get_damage(40),
		t_artifact_trait<t_artifact_type>(k_artifact_badge_of_courage, get_badge_of_courage()),
		t_artifact_trait<t_artifact_type>(k_artifact_bag_of_gold, get_income(k_gold, 500)),
		t_artifact_trait<t_artifact_type>(k_artifact_barbarian_throwing_club, get_ability(k_ability_stunning))
			<< get_ability(k_ability_ranged)
			<< get_ability(k_ability_ranged_stun)
			<< get_weapon(true, true, 50),
		t_artifact_trait<t_artifact_type>(k_artifact_binding_liquid, get_potion(k_spell_bind_flyer)),
		t_artifact_trait<t_artifact_type>(k_artifact_boots_of_levitation,
			get_spell_effect(k_spell_water_walk, k_artifact_target_owner)),
		t_artifact_trait<t_artifact_type>(k_artifact_boots_of_speed, get_movement(50, true, false)),
		t_artifact_trait<t_artifact_type>(k_artifact_bow_of_the_white_stag, get_weapon(false, true, 500))
			<< get_ability(k_ability_ranged),
		t_artifact_trait<t_artifact_type>(k_artifact_brazier_of_sulfur, get_income(k_sulfur, 1)),
		t_artifact_trait<t_artifact_type>(k_artifact_breastplate_of_regeneration, get_armor(200))
			<< get_ability(k_ability_regeneration),
		t_artifact_trait<t_artifact_type>(k_artifact_brimstone_breastplate, get_armor(200))
			<< get_ability(k_ability_fire_shield),
		t_artifact_trait<t_artifact_type>(k_artifact_caduceus, get_caduceus()),
		t_artifact_trait<t_artifact_type>(k_artifact_cap_of_knowledge, get_mana(5, 1)),
		t_artifact_trait<t_artifact_type>(k_artifact_cape_of_protection,
			get_resistance(k_artifact_target_friendly_creatures, 30)),
		t_artifact_trait<t_artifact_type>(k_artifact_cart_of_lumber, get_income(k_wood, 2)),
		t_artifact_trait<t_artifact_type>(k_artifact_cart_of_ore, get_income(k_ore, 2)),
		t_artifact_trait<t_artifact_type>(k_artifact_centaurs_spear, get_weapon(true, true, 80))
			<< get_ability(k_ability_ranged)
			<< get_ability(k_ability_normal_melee, k_artifact_target_friendly_creatures),
		t_artifact_trait<t_artifact_type>(k_artifact_chainmail, get_armor(80))
			<< get_combat_movement(k_artifact_target_owner, -300)
			<< get_spell_cost_effect(k_artifact_target_owner, 1, 0),
		t_artifact_trait<t_artifact_type>(k_artifact_circlet_of_wisdom, get_mana(10, 2)),
		t_artifact_trait<t_artifact_type>(k_artifact_cloak_of_confusion,
			get_ability(k_ability_ignore_zones_of_control)),
		t_artifact_trait<t_artifact_type>(k_artifact_cloud_of_despair, get_potion(k_spell_despair)),
		t_artifact_trait<t_artifact_type>(k_artifact_compass, get_movement(50, false, true)),
		t_artifact_trait<t_artifact_type>(k_artifact_cowl_of_resistance, get_resistance(k_artifact_target_owner, 50)),
		t_artifact_trait<t_artifact_type>(k_artifact_crest_of_valor, get_morale(1)),
		t_artifact_trait<t_artifact_type>(k_artifact_crossbow, get_weapon(false, true, 30))
			<< get_ability(k_ability_long_range)
			<< get_ability(k_ability_ranged),
		t_artifact_trait<t_artifact_type>(k_artifact_crown_of_the_mind, get_ability(k_ability_negate_mind_immunity)),
		t_artifact_trait<t_artifact_type>(k_artifact_crystal_of_light, get_scouting(2)),
		t_artifact_trait<t_artifact_type>(k_artifact_crystal_of_memory, get_immunity(k_spell_forgetfulness)),
		t_artifact_trait<t_artifact_type>(k_artifact_cube_of_crystals, get_income(k_crystal, 1)),
		t_artifact_trait<t_artifact_type>(k_artifact_davids_sling,
			get_ability(k_ability_ranged_giantslayer, k_artifact_target_friendly_creatures))
			<< get_ability(k_ability_ranged),
		// Retail bug: the 50 percent more damage against the creatures of Death never come. No
		// combat asks for this effect, only the computer player when it values the artifact.
		t_artifact_trait<t_artifact_type>(k_artifact_demon_slayer,
			new t_effect<t_combat, k_artifact_effect_demon_slayer>(
			true, true, k_artifact_target_friendly_creatures, 50))
			<< get_sword(30, 30),
		t_artifact_trait<t_artifact_type>(k_artifact_demonary, get_demonary(100)),
		t_artifact_trait<t_artifact_type>(k_artifact_dragon_scale_armor, get_armor(250))
			<< get_spell_effect(k_spell_fire_resistance, k_artifact_target_owner),
		// Retail bug: the text says 30 percent.
		t_artifact_trait<t_artifact_type>(k_artifact_dragon_scale_shield, get_shield(25))
			<< get_spell_effect(k_spell_fire_resistance, k_artifact_target_friendly_creatures),
		t_artifact_trait<t_artifact_type>(k_artifact_druids_chain, get_skill(k_skill_summoning, 1)),
		t_artifact_trait<t_artifact_type>(k_artifact_dwarven_hammer, get_weapon(true, false, 100)),
		t_artifact_trait<t_artifact_type>(k_artifact_dwarven_shield, get_shield(20)),
		t_artifact_trait<t_artifact_type>(k_artifact_elven_chainmail, get_armor(100)),
		t_artifact_trait<t_artifact_type>(k_artifact_emerald_longbow, get_weapon(false, true, 300))
			<< get_ability(k_ability_ranged),
		t_artifact_trait<t_artifact_type>(k_artifact_equestrians_gloves, get_movement(25, true, false)),
		t_artifact_trait<t_artifact_type>(k_artifact_fireproof_boots, get_terrain(k_terrain_volcanic)),
		t_artifact_trait<t_artifact_type>(k_artifact_fizbin_of_misfortune,
			get_spell_effect(k_spell_misfortune, k_artifact_target_enemy_creatures))
			<< get_spell_effect(k_spell_misfortune, k_artifact_target_enemy_heroes),
		t_artifact_trait<t_artifact_type>(k_artifact_flaming_arrow, get_ability(k_ability_area_effect)),
		// Retail bug: the text says 30 points of damage and 3 more for each level of the hero.
		t_artifact_trait<t_artifact_type>(k_artifact_flaming_sword, get_sword(30, 30))
			<< get_magic_weapon(40, 4, 1, true, false, k_damage_fire),
		t_artifact_trait<t_artifact_type>(k_artifact_flask_of_mercury, get_income(k_mercury, 1)),
		t_artifact_trait<t_artifact_type>(k_artifact_four_leaf_clover, get_luck(1)),
		t_artifact_trait<t_artifact_type>(k_artifact_gamblers_deck, get_luck(1)),
		t_artifact_trait<t_artifact_type>(k_artifact_giant_slayer, get_sword(30, 30))
			<< get_ability(k_ability_melee_giantslayer),
		t_artifact_trait<t_artifact_type>(k_artifact_gias_gems, get_income(k_gems, 1)),
		t_artifact_trait<t_artifact_type>(k_artifact_golden_plate_mail, get_armor(250))
			<< get_spell_cost_effect(k_artifact_target_owner, 1, 0),
		t_artifact_trait<t_artifact_type>(k_artifact_greater_ring_of_vulnerability,
			get_ability(k_ability_spell_vulnerability, k_artifact_target_all)),
		t_artifact_trait<t_artifact_type>(k_artifact_greatsword, get_weapon(true, false, 125)),
		t_artifact_trait<t_artifact_type>(k_artifact_gryphonhearts_plate_mail, get_armor(300)),
		t_artifact_trait<t_artifact_type>(k_artifact_guildmasters_compendium, get_spell_book(4)),
		t_artifact_trait<t_artifact_type>(k_artifact_halberd_of_speed, get_speed(k_artifact_target_owner, 2))
			<< get_ability(k_ability_first_strike_immunity)
			<< get_ability(k_ability_long_weapon)
			<< get_weapon(true, false, 250),
		t_artifact_trait<t_artifact_type>(k_artifact_hawkins_bow_of_speed, get_weapon(false, true, 50))
			<< get_ability(k_ability_ranged)
			<< get_ability(k_ability_extra_ranged_attack, k_artifact_target_friendly_creatures),
		t_artifact_trait<t_artifact_type>(k_artifact_helm_of_command, get_damage(20))
			<< get_defense(20)
			<< get_speed(k_artifact_target_friendly_creatures, 1),
		t_artifact_trait<t_artifact_type>(k_artifact_helm_of_power, get_mana(20, 4)),
		t_artifact_trait<t_artifact_type>(k_artifact_helm_of_vision, get_immunity(k_spell_blind)),
		t_artifact_trait<t_artifact_type>(k_artifact_hideous_mask, get_ability(k_ability_panic)),
		t_artifact_trait<t_artifact_type>(k_artifact_holy_water, get_potion(k_spell_holy_water)),
		t_artifact_trait<t_artifact_type>(k_artifact_horseshoe, get_luck(1)),
		t_artifact_trait<t_artifact_type>(k_artifact_journeymans_notebook, get_spell_book(2)),
		t_artifact_trait<t_artifact_type>(k_artifact_kreegan_fire, get_potion(k_spell_fireball)),
		t_artifact_trait<t_artifact_type>(k_artifact_leather_armor, get_armor(50)),
		t_artifact_trait<t_artifact_type>(k_artifact_leprechauns_ring, get_luck(2)),
		t_artifact_trait<t_artifact_type>(k_artifact_lesser_ring_of_vulnerability,
			get_ability(k_ability_ignore_wards)),
		t_artifact_trait<t_artifact_type>(k_artifact_lions_shield_of_courage, get_shield(40)),
		t_artifact_trait<t_artifact_type>(k_artifact_logbook_of_the_master_sailor, get_logbook()),
		t_artifact_trait<t_artifact_type>(k_artifact_longbow, get_weapon(false, true, 50))
			<< get_ability(k_ability_ranged),
		t_artifact_trait<t_artifact_type>(k_artifact_longsword, get_sword(30, 30)),
		t_artifact_trait<t_artifact_type>(k_artifact_mages_robe,
			get_spell_cost_effect(k_artifact_target_owner, -1, 0)),
		t_artifact_trait<t_artifact_type>(k_artifact_mages_staff,
			get_spell_cost_effect(k_artifact_target_owner, -1, 0)),
		t_artifact_trait<t_artifact_type>(k_artifact_magic_amplifier,
			get_spell_cost_effect(k_artifact_target_friendly_creatures, 0, -33)),
		t_artifact_trait<t_artifact_type>(k_artifact_mantle_of_spell_turning,
			get_resistance(k_artifact_target_owner, 70)),
		t_artifact_trait<t_artifact_type>(k_artifact_marantheas_mug, get_morale(3)),
		t_artifact_trait<t_artifact_type>(k_artifact_masters_journal, get_spell_book(3)),
		t_artifact_trait<t_artifact_type>(k_artifact_medal_of_honor, get_morale(2)),
		t_artifact_trait<t_artifact_type>(k_artifact_mind_shield, get_mind_shield()),
		t_artifact_trait<t_artifact_type>(k_artifact_minotaurs_battleax, get_weapon(true, false, 500)),
		t_artifact_trait<t_artifact_type>(k_artifact_mirror_of_spell_turning,
			get_spell_effect(k_spell_magic_mirror, k_artifact_target_owner)),
		t_artifact_trait<t_artifact_type>(k_artifact_monks_mace, get_damage(30)),
		t_artifact_trait<t_artifact_type>(k_artifact_mullichs_helm_of_leadership, get_morale(2))
			<< get_speed(k_artifact_target_friendly_creatures, 1),
		// Retail bug: a hero without Charm gets 5 percent instead of 15, see the Ankh of Life.
		t_artifact_trait<t_artifact_type>(k_artifact_necklace_of_charm, get_skill(k_skill_charm, 5)),
		t_artifact_trait<t_artifact_type>(k_artifact_neeners_invulnerable_cloak,
			get_resistance(k_artifact_target_owner, 100)),
		t_artifact_trait<t_artifact_type>(k_artifact_nomad_blackbow, get_weapon(false, true, 200))
			<< get_ability(k_ability_ranged),
		t_artifact_trait<t_artifact_type>(k_artifact_ogs_sandals, get_terrain(k_terrain_rough)),
		// Retail bug: the text says Nature, against Order and Death. The game never places it by
		// itself.
		t_artifact_trait<t_artifact_type>(k_artifact_orb_of_summoning,
			get_supreme_artifact(k_town_order, k_spell_protection_from_chaos, k_spell_protection_from_nature)),
		t_artifact_trait<t_artifact_type>(k_artifact_parchment,
			new t_effect<t_single_spell, k_artifact_effect_parchment>(
			k_spell_magic_arrow, k_artifact_target_owner, 0)),
		t_artifact_trait<t_artifact_type>(k_artifact_plate_mail, get_armor(100))
			<< get_combat_movement(k_artifact_target_owner, -600)
			<< get_spell_cost_effect(k_artifact_target_owner, 2, 0),
		t_artifact_trait<t_artifact_type>(k_artifact_poison_arrow,
			get_spell_attack(k_spell_poison, false, true, 100)),
		t_artifact_trait<t_artifact_type>(k_artifact_poison_ring, get_spell_attack(k_spell_poison, true, false, 100)),
		t_artifact_trait<t_artifact_type>(k_artifact_potion_of_cold, get_potion(k_spell_freeze)),
		t_artifact_trait<t_artifact_type>(k_artifact_potion_of_endurance, get_potion(k_spell_endurance)),
		t_artifact_trait<t_artifact_type>(k_artifact_potion_of_fire_resistance, get_potion(k_spell_fire_resistance)),
		t_artifact_trait<t_artifact_type>(k_artifact_potion_of_healing, get_potion(k_spell_simple_healing)),
		t_artifact_trait<t_artifact_type>(k_artifact_potion_of_health, get_potion(k_spell_health_boost)),
		t_artifact_trait<t_artifact_type>(k_artifact_potion_of_luck, get_potion(k_spell_fortune)),
		t_artifact_trait<t_artifact_type>(k_artifact_potion_of_mana, get_potion(k_spell_mana)),
		t_artifact_trait<t_artifact_type>(k_artifact_potion_of_mirth, get_potion(k_spell_spiritual_fervor)),
		t_artifact_trait<t_artifact_type>(k_artifact_potion_of_precognition, get_potion(k_spell_immortality)),
		t_artifact_trait<t_artifact_type>(k_artifact_potion_of_quickness, get_potion(k_spell_quickness)),
		t_artifact_trait<t_artifact_type>(k_artifact_potion_of_resistance, get_potion(k_spell_magic_resistance)),
		t_artifact_trait<t_artifact_type>(k_artifact_potion_of_restoration, get_potion(k_spell_exorcism)),
		t_artifact_trait<t_artifact_type>(k_artifact_potion_of_speed, get_potion(k_spell_speed)),
		t_artifact_trait<t_artifact_type>(k_artifact_potion_of_strength, get_potion(k_spell_strength)),
		t_artifact_trait<t_artifact_type>(k_artifact_purse_of_gold, get_income(k_gold, 250)),
		t_artifact_trait<t_artifact_type>(k_artifact_purse_of_pennypinching,
			new t_effect<t_artifact_effect, k_artifact_effect_recruitment_discount>(
			k_artifact_target_owner, 10)),
		t_artifact_trait<t_artifact_type>(k_artifact_ring_of_elementals, get_elemental_ring()),
		t_artifact_trait<t_artifact_type>(k_artifact_ring_of_health, get_health(50)),
		t_artifact_trait<t_artifact_type>(k_artifact_ring_of_permanency, get_ring_of_permanency()),
		t_artifact_trait<t_artifact_type>(k_artifact_ring_of_protection, get_defense(20)),
		t_artifact_trait<t_artifact_type>(k_artifact_ring_of_regeneration, get_ability(k_ability_regeneration)),
		t_artifact_trait<t_artifact_type>(k_artifact_ring_of_speed,
			get_speed(k_artifact_target_friendly_creatures, 2))
			<< get_speed(k_artifact_target_owner, 2),
		t_artifact_trait<t_artifact_type>(k_artifact_ring_of_strength, get_weapon(true, true, 50)),
		t_artifact_trait<t_artifact_type>(k_artifact_robe_of_the_guardian,
			new t_effect<t_artifact_effect, k_artifact_effect_guardian_robe>(
			k_artifact_target_owner, 3)),
		t_artifact_trait<t_artifact_type>(k_artifact_sack_of_gold, get_income(k_gold, 750)),
		t_artifact_trait<t_artifact_type>(k_artifact_sandwalker_sandals, get_terrain(k_terrain_sand)),
		t_artifact_trait<t_artifact_type>(k_artifact_scale_mail_of_strength, get_armor(100))
			<< get_weapon(true, true, 100),
		t_artifact_trait<t_artifact_type>(k_artifact_scroll, get_scroll(k_spell_magic_arrow)),
		t_artifact_trait<t_artifact_type>(k_artifact_seamans_hat,
			new t_effect<t_artifact_effect, k_artifact_effect_seamans_hat>(
			k_artifact_target_owner, 0)),
		t_artifact_trait<t_artifact_type>(k_artifact_shackles_of_war,
			new t_effect<t_artifact_effect, k_artifact_effect_shackles_of_war>(
			k_artifact_target_all, 0)),
		t_artifact_trait<t_artifact_type>(k_artifact_shield, get_armor(30)),
		t_artifact_trait<t_artifact_type>(k_artifact_shield_of_chaos,
			get_magic_shield(k_spell_protection_from_order)),
		t_artifact_trait<t_artifact_type>(k_artifact_shield_of_darkness,
			get_magic_shield(k_spell_protection_from_life)),
		t_artifact_trait<t_artifact_type>(k_artifact_shield_of_light,
			get_magic_shield(k_spell_protection_from_death)),
		t_artifact_trait<t_artifact_type>(k_artifact_shield_of_order,
			get_magic_shield(k_spell_protection_from_chaos)),
		t_artifact_trait<t_artifact_type>(k_artifact_snipers_crossbow,
			get_ability(k_ability_long_range, k_artifact_target_friendly_creatures))
			<< get_ability(k_ability_ranged)
			<< get_ability(k_ability_long_range)
			<< get_weapon(false, true, 30),
		t_artifact_trait<t_artifact_type>(k_artifact_snowshoes, get_terrain(k_terrain_snow)),
		t_artifact_trait<t_artifact_type>(k_artifact_soul_stealer, get_sword(40, 40))
			<< get_ability(k_ability_vampire),
		t_artifact_trait<t_artifact_type>(k_artifact_spiders_silk_arrow,
			get_spell_attack(k_spell_bind_flyer, false, true, 100)),
		t_artifact_trait<t_artifact_type>(k_artifact_staads_scarab_of_summoning, get_summoning_scarab()),
		t_artifact_trait<t_artifact_type>(k_artifact_staff_of_death, get_staff_of_death()),
		t_artifact_trait<t_artifact_type>(k_artifact_staff_of_enchantment, get_staff_of_enchantment()),
		t_artifact_trait<t_artifact_type>(k_artifact_staff_of_power,
			get_spell_cost_effect(k_artifact_target_owner, 0, -33)),
		t_artifact_trait<t_artifact_type>(k_artifact_staff_of_summoning, get_staff_of_summoning()),
		t_artifact_trait<t_artifact_type>(k_artifact_staff_of_the_witch_king, get_staff_of_the_witch_king()),
		// Retail bug: a hero without Diplomacy gets 10 percent instead of 30, see the Ankh of Life.
		t_artifact_trait<t_artifact_type>(k_artifact_statesmans_medal, get_skill(k_skill_diplomacy, 10)),
		t_artifact_trait<t_artifact_type>(k_artifact_statue_of_legion, get_statue(100)),
		t_artifact_trait<t_artifact_type>(k_artifact_steadfast_shield, get_shield(30)),
		t_artifact_trait<t_artifact_type>(k_artifact_supreme_crown_of_the_magi, get_mana(50, 10)),
		t_artifact_trait<t_artifact_type>(k_artifact_surefooted_boots, get_terrain(k_terrain_rough))
			<< get_terrain(k_terrain_swamp)
			<< get_terrain(k_terrain_volcanic)
			<< get_terrain(k_terrain_snow)
			<< get_terrain(k_terrain_sand)
			<< get_terrain(k_terrain_river)
			<< get_terrain(k_terrain_ice),
		t_artifact_trait<t_artifact_type>(k_artifact_swamp_boots, get_terrain(k_terrain_swamp)),
		t_artifact_trait<t_artifact_type>(k_artifact_sword_of_swiftness, get_sword(60, 60))
			<< get_ability(k_ability_extra_melee_attack),
		t_artifact_trait<t_artifact_type>(k_artifact_sword_of_the_gods, get_sword(30, 30)) << get_damage(50),
		t_artifact_trait<t_artifact_type>(k_artifact_tavins_sling, get_weapon(false, true, 100))
			<< get_ability(k_ability_ranged),
		t_artifact_trait<t_artifact_type>(k_artifact_telescope, get_scouting(1)),
		t_artifact_trait<t_artifact_type>(k_artifact_throwing_spear, get_weapon(true, true, 80))
			<< get_ability(k_ability_ranged),
		t_artifact_trait<t_artifact_type>(k_artifact_thunder_hammer, get_weapon(true, false, 80))
			<< get_magic_weapon(70, 7, 1, true, false, k_damage_lightning),
		t_artifact_trait<t_artifact_type>(k_artifact_tome_of_chaos, get_spell_book(k_town_chaos)),
		t_artifact_trait<t_artifact_type>(k_artifact_tome_of_death, get_spell_book(k_town_death)),
		t_artifact_trait<t_artifact_type>(k_artifact_tome_of_life, get_spell_book(k_town_life)),
		t_artifact_trait<t_artifact_type>(k_artifact_tome_of_nature, get_spell_book(k_town_nature)),
		t_artifact_trait<t_artifact_type>(k_artifact_tome_of_order, get_spell_book(k_town_order)),
		t_artifact_trait<t_artifact_type>(k_artifact_tynans_dagger_of_despair,
			get_spell_attack(k_spell_sorrow, true, false, 100)),
		t_artifact_trait<t_artifact_type>(k_artifact_unnatural_armor,
			get_magic_armor(k_spell_protection_from_nature)),
		t_artifact_trait<t_artifact_type>(k_artifact_unnatural_shield,
			get_magic_shield(k_spell_protection_from_nature)),
		t_artifact_trait<t_artifact_type>(k_artifact_valders_bow_of_sloth, get_weapon(false, true, 50))
			<< get_ability(k_ability_ranged)
			<< get_spell_attack(k_spell_slow, false, true, 100),
		t_artifact_trait<t_artifact_type>(k_artifact_vampiric_amulet,
			get_supreme_artifact(k_town_death, k_spell_protection_from_life, k_spell_protection_from_nature)),
		t_artifact_trait<t_artifact_type>(k_artifact_vial_of_acid, get_potion(k_spell_acid)),
		t_artifact_trait<t_artifact_type>(k_artifact_vial_of_blinding_smoke, get_potion(k_spell_smoke)),
		t_artifact_trait<t_artifact_type>(k_artifact_vial_of_choking_gas, get_potion(k_spell_choking_gas)),
		t_artifact_trait<t_artifact_type>(k_artifact_vial_of_poison, get_potion(k_spell_poison_attack)),
		t_artifact_trait<t_artifact_type>(k_artifact_victory_banner, get_morale(1)),
		t_artifact_trait<t_artifact_type>(k_artifact_wand_of_animate_dead,
			get_spell_charges(k_spell_animate_dead, 1, 2)),
		t_artifact_trait<t_artifact_type>(k_artifact_wand_of_bless, get_spell_charges(k_spell_bless, 1, 2)),
		t_artifact_trait<t_artifact_type>(k_artifact_wand_of_curse, get_spell_charges(k_spell_curse, 1, 2)),
		t_artifact_trait<t_artifact_type>(k_artifact_wand_of_fire, get_spell_charges(k_spell_fire_bolt, 1, 2)),
		// Retail bug: the text says 8 spell points at the beginning of a combat. They are 6:
		// Fireball costs 5, rounded up to what whole rounds give back.
		t_artifact_trait<t_artifact_type>(k_artifact_wand_of_fireball, get_spell_charges(k_spell_fireball, 1, 2)),
		t_artifact_trait<t_artifact_type>(k_artifact_wand_of_haste, get_spell_charges(k_spell_haste, 1, 2)),
		// Retail bug: the text says 2 spell points at the beginning of a combat. They are 4.
		t_artifact_trait<t_artifact_type>(k_artifact_wand_of_healing, get_spell_charges(k_spell_heal, 1, 2)),
		t_artifact_trait<t_artifact_type>(k_artifact_wand_of_ice, get_spell_charges(k_spell_ice_bolt, 1, 2)),
		t_artifact_trait<t_artifact_type>(k_artifact_wand_of_illusion,
			get_spell_charges(k_spell_illusionary_ally, 1, 2)),
		t_artifact_trait<t_artifact_type>(k_artifact_wand_of_weakness, get_spell_charges(k_spell_weakness, 1, 2)),
		t_artifact_trait<t_artifact_type>(k_artifact_warding_robe, get_resistance(k_artifact_target_owner, 30)),
		t_artifact_trait<t_artifact_type>(k_artifact_warlords_ring, get_damage(20)),
		t_artifact_trait<t_artifact_type>(k_artifact_winged_sandals,
			get_combat_movement(k_artifact_target_friendly_creatures, 600)),
		t_artifact_trait<t_artifact_type>(k_artifact_wizards_ring, get_mana(5, 1)),
		t_artifact_trait<t_artifact_type>(k_artifact_arms_of_legion, get_statue_piece(2, 50)),
		t_artifact_trait<t_artifact_type>(k_artifact_head_of_legion, get_statue_piece(3, 50)),
		t_artifact_trait<t_artifact_type>(k_artifact_legs_of_legion, get_statue_piece(0, 50)),
		t_artifact_trait<t_artifact_type>(k_artifact_torso_of_legion, get_statue_piece(1, 50)),
		// Retail bug: the text says 2.
		t_artifact_trait<t_artifact_type>(k_artifact_breeze_the_falcon, get_scouting(1)),
		t_artifact_trait<t_artifact_type>(k_artifact_deadwood_staff, get_spell_charges(k_spell_hand_of_death, 1, 4)),
		t_artifact_trait<t_artifact_type>(k_artifact_true_gryphonheart_blade, get_sword(80, 80)) << get_damage(40),
		t_artifact_trait<t_artifact_type>(k_artifact_false_gryphonheart_blade, get_sword(80, 80)),
		t_artifact_trait<t_artifact_type>(k_artifact_grail, new t_effect<t_artifact_effect, k_artifact_effect_grail>(
			)),
		t_artifact_trait<t_artifact_type>(k_artifact_cloak_of_darkness, get_cloak_of_darkness()),
		t_artifact_trait<t_artifact_type>(k_artifact_ring_of_light, get_ring_of_light()),
		t_artifact_trait<t_artifact_type>(k_artifact_tiger_armor, get_tiger_armor()),
		t_artifact_trait<t_artifact_type>(k_artifact_tiger_helm, get_tiger_helm()),
		t_artifact_trait<t_artifact_type>(k_artifact_frost_hammer, get_frost_hammer()),
		t_artifact_trait<t_artifact_type>(k_artifact_harmonic_chainmail,
			get_defense(true, true, k_artifact_target_owner, 150))
			<< get_spell_effect(k_spell_spiritual_fervor, k_artifact_target_owner)
			<< get_combined_effect(k_combination_music),
		t_artifact_trait<t_artifact_type>(k_artifact_necklace_of_muses,
			get_mana(15, 5) << get_combined_effect(k_combination_music)),
		t_artifact_trait<t_artifact_type>(k_artifact_aiffes_mandolin, get_aiffes_mandolin()),
		t_artifact_trait<t_artifact_type>(k_artifact_necklace_of_balance, get_necklace_of_balance()),
		t_artifact_trait<t_artifact_type>(k_artifact_flame_of_chaos, get_flame_of_chaos()),
		t_artifact_trait<t_artifact_type>(k_artifact_ice_scales, get_ice_scales()),
		t_artifact_trait<t_artifact_type>(k_artifact_archmages_hat, get_mana(10, 2))
			<< get_spell_effect(k_spell_blur, k_artifact_target_owner)
			<< get_combined_effect(k_combination_archmage),
		t_artifact_trait<t_artifact_type>(k_artifact_staff_of_disruption, get_staff_of_disruption()),
		t_artifact_trait<t_artifact_type>(k_artifact_wayfaring_boots, get_mana(10, 0))
			<< get_movement(25, true, false)
			<< get_terrain(k_terrain_rough)
			<< get_terrain(k_terrain_swamp)
			<< get_terrain(k_terrain_volcanic)
			<< get_terrain(k_terrain_snow)
			<< get_terrain(k_terrain_sand)
			<< get_terrain(k_terrain_river)
			<< get_terrain(k_terrain_ice)
			<< get_combined_effect(k_combination_archmage),
		t_artifact_trait<t_artifact_type>(k_artifact_ring_of_flares, get_ring_of_flares()),
		t_artifact_trait<t_artifact_type>(k_artifact_angelfeather_cloak, get_mana(10, 0))
			<< get_spell_effect(k_spell_flight, k_artifact_target_owner)
			<< get_cast_once_in_combat(k_spell_celestial_armor, k_artifact_target_owner, 300)
			<< get_combined_effect(k_combination_archmage)};

	count = ELEMENTS_OF(k_definitions);
	return k_definitions;
}

t_artifact_effect_list const& get_effects(t_artifact_type artifact)
{
	DATA_AT(0x00ab6590)
	static t_artifact_effect_list effects[k_artifact_type_count];
	DATA_AT(0x00ab7f45)
	static bool initialized = false;

	if (!initialized)
	{
		int                                      count;
		t_artifact_trait<t_artifact_type> const* definitions = get_definitions(count);

		initialized = true;
		for (int i = 0; i < count; i++)
			effects[definitions[i].get_type()] = definitions[i].get_effects();
	}
	return effects[artifact];
}

// The level of the artifact for each level of its spell.
DATA_AT(0x00985814)
static t_artifact_level const k_scroll_levels[] = {
	k_artifact_treasure, k_artifact_treasure, k_artifact_minor, k_artifact_major, k_artifact_major};
DATA_AT(0x00985828)
static t_artifact_level const k_parchment_levels[] = {
	k_artifact_treasure, k_artifact_treasure, k_artifact_treasure, k_artifact_minor, k_artifact_minor};

VA(0x00663640, 0x2dc)
t_artifact get_default_artifact(t_artifact_type type)
{
	t_artifact result;

	result.set_name(get_name(type, false));
	result.set_name_with_article(get_name(type, true));
	result.set_help_text(get_help_text(type));
	result.set_pickup_text(get_pickup_text(type));
	result.set_icon(type);
	result.set_effects(get_effects(type));
	result.set_level(get_level(type));
	return result;
}

// spell_name comes from a copy of the name that dies in the same line, here and in get_parchment().
// It stays good because the copy shares its letters with the string in the table of the spells.
VA(0x00663d10, 0x472)
t_artifact get_scroll_artifact(t_spell spell)
{
	t_artifact                        result;
	t_artifact_trait<t_artifact_type> trait = get_scroll(spell);
	char const*                       spell_name = get_spell_name(spell).c_str();
	int                               level = get_spell_level(spell);
	t_keyword_replacer                replacer;

	replacer.add_keyword("%spell_name", spell_name);
	result.set_name(replacer(get_name(k_artifact_scroll, false)));
	result.set_name_with_article(replacer(get_name(k_artifact_scroll, true)));
	result.set_help_text(replacer(get_help_text(k_artifact_scroll)));
	result.set_pickup_text(replacer(get_pickup_text(k_artifact_scroll)));
	result.set_icon(k_artifact_scroll);
	result.set_effects(trait.get_effects());
	result.set_level(k_scroll_levels[level - 1]);
	return result;
}

VA(0x00664190, 0x4b0)
t_artifact get_parchment(t_spell spell)
{
	t_artifact                        result;
	t_artifact_trait<t_artifact_type> trait;
	char const*                       spell_name = get_spell_name(spell).c_str();
	int                               level = get_spell_level(spell);
	t_keyword_replacer                replacer;

	replacer.add_keyword("%spell_name", spell_name);
	trait << get_parchment_effect(spell);
	result.set_name(replacer(get_name(k_artifact_parchment, false)));
	result.set_name_with_article(replacer(get_name(k_artifact_parchment, true)));
	result.set_help_text(replacer(get_help_text(k_artifact_parchment)));
	result.set_pickup_text(replacer(get_pickup_text(k_artifact_parchment)));
	result.set_icon(k_artifact_parchment);
	result.set_effects(trait.get_effects());
	result.set_level(k_parchment_levels[level - 1]);
	return result;
}

// Retail bug: the number of the artifacts and that of the spells pass the test too.
VA(0x00664640, 0x3db)
bool read_from_map(std::streambuf& stream, t_artifact& artifact)
{
	t_artifact_type type = static_cast<t_artifact_type>(get<unsigned short>(stream));

	if (type < 0 || type > k_artifact_type_count)
		return false;
	if (type == k_artifact_scroll || type == k_artifact_parchment)
	{
		t_spell spell = static_cast<t_spell>(get<unsigned short>(stream));

		if (spell < 0 || spell > k_spell_count)
			return false;
		if (type == k_artifact_scroll)
			artifact = get_scroll_artifact(spell);
		else
			artifact = get_parchment(spell);
		return true;
	}
	artifact = get_default_artifact(type);
	return true;
}

static t_artifact_effect* get_illusionist_ability()
{
	t_spell_list_effect* effect =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_power>(k_artifact_target_owner, 20);

	effect->add(k_spell_illusionary_ally);
	effect->add(k_spell_clone);
	return effect;
}

static t_artifact_effect* get_archmage_ability()
{
	t_spell_list_effect* effect =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_power>(k_artifact_target_owner, 20);
	t_spell              spell;

	for (spell = t_spell(0); spell != k_spell_count; enum_incr(spell))
		if (has_strength(spell))
			effect->add(spell);
	return effect;
}

VA(0x00665650, 0x1ea)
static t_trait_base get_battle_mage_ability()
{
	t_trait_base result;

	t_spell_list_effect* power =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_power>(k_artifact_target_owner, 20);

	power->add(k_spell_magic_fist);
	power->add(k_spell_ice_bolt);

	t_spell_list_effect* book =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_book>(k_artifact_target_owner, 0);

	book->add(k_spell_magic_fist);
	result << power;
	result << book;
	return result;
}

VA(0x00665840, 0x1c1)
static t_trait_base get_beastmaster_ability()
{
	t_trait_base result;

	t_spell_list_effect* power =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_power>(k_artifact_target_owner, 20);

	power->add(k_spell_summon_wolf);

	t_spell_list_effect* book =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_book>(k_artifact_target_owner, 0);

	book->add(k_spell_summon_wolf);
	result << power;
	result << book;
	return result;
}

VA(0x00665a10, 0x1ea)
static t_trait_base get_beast_lord_ability()
{
	t_trait_base result;

	t_spell_list_effect* power =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_power>(k_artifact_target_owner, 20);

	power->add(k_spell_summon_wolf);
	power->add(k_spell_summon_tiger);

	t_spell_list_effect* book =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_book>(k_artifact_target_owner, 0);

	book->add(k_spell_summon_wolf);
	result << power;
	result << book;
	return result;
}

VA(0x00665c00, 0x189)
static t_trait_base get_fire_diviner_ability()
{
	t_spell_list_effect* effect =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_power>(k_artifact_target_owner, 20);
	t_spell              spell;

	for (spell = t_spell(0); spell != k_spell_count; enum_incr(spell))
		if (has_strength(spell) && is_fire(spell))
			effect->add(spell);
	return effect;
}

VA(0x00665d90, 0x189)
static t_trait_base get_enchanter_ability()
{
	t_spell_list_effect* effect =
		new t_effect<t_spell_list_effect, k_artifact_effect_spell_power>(k_artifact_target_owner, 20);
	t_spell              spell;

	for (spell = t_spell(0); spell != k_spell_count; enum_incr(spell))
		if (has_strength(spell) && is_summoning(spell))
			effect->add(spell);
	return effect;
}

VA(0x00664a20, 0xa3a)
static t_artifact_trait<t_hero_class> const* get_class_definitions(int& count)
{
	DATA_AT(0x00ab63d0)
	static t_artifact_trait<t_hero_class> const k_class_definitions[] = {
		t_artifact_trait<t_hero_class>(k_hero_class_general, get_morale(1)),
		t_artifact_trait<t_hero_class>(k_hero_class_field_marshal, get_damage(10)),
		t_artifact_trait<t_hero_class>(k_hero_class_lord_commander, get_morale(2)),
		t_artifact_trait<t_hero_class>(k_hero_class_crusader,
			get_spell_effect(k_spell_spiritual_fervor, k_artifact_target_owner)),
		t_artifact_trait<t_hero_class>(k_hero_class_illusionist, get_illusionist_ability()),
		t_artifact_trait<t_hero_class>(k_hero_class_reaver,
			get_spell_effect(k_spell_bloodlust, k_artifact_target_owner)),
		t_artifact_trait<t_hero_class>(k_hero_class_pyromancer, get_ability(k_ability_fire_shield)),
		t_artifact_trait<t_hero_class>(k_hero_class_warden, get_defense(10)),
		t_artifact_trait<t_hero_class>(k_hero_class_archmage, get_archmage_ability()),
		t_artifact_trait<t_hero_class>(k_hero_class_ranger,
			get_weapon(false, true, 50)) << get_ability(k_ability_ranged),
		t_artifact_trait<t_hero_class>(k_hero_class_warlord, get_weapon(true, false, 50)),
		t_artifact_trait<t_hero_class>(k_hero_class_paladin, get_ability(k_ability_death_protection)),
		t_artifact_trait<t_hero_class>(k_hero_class_battle_mage, get_battle_mage_ability()),
		t_artifact_trait<t_hero_class>(k_hero_class_assassin,
			get_spell_effect(k_spell_haste, k_artifact_target_owner)),
		t_artifact_trait<t_hero_class>(k_hero_class_fireguard, get_ability(k_ability_fire_resistance)),
		t_artifact_trait<t_hero_class>(k_hero_class_green_knight, get_beastmaster_ability()),
		t_artifact_trait<t_hero_class>(k_hero_class_guildmaster, get_ability(k_ability_stunning)),
		t_artifact_trait<t_hero_class>(k_hero_class_prophet,
			get_spell_effect(k_spell_holy_armor, k_artifact_target_owner)),
		t_artifact_trait<t_hero_class>(k_hero_class_seer, get_scouting(2)),
		t_artifact_trait<t_hero_class>(k_hero_class_ninja, get_ability(k_ability_poison)),
		t_artifact_trait<t_hero_class>(k_hero_class_fire_diviner, get_fire_diviner_ability()),
		t_artifact_trait<t_hero_class>(k_hero_class_bard,
			get_spell_effect(k_spell_fortune, k_artifact_target_owner)),
		t_artifact_trait<t_hero_class>(k_hero_class_cardinal, get_skill(k_skill_resurrection, 5)),
		t_artifact_trait<t_hero_class>(k_hero_class_wizard_king,
			get_spell_attack(k_spell_misfortune, true, true, 100)),
		t_artifact_trait<t_hero_class>(k_hero_class_dark_lord, get_spell_attack(k_spell_sorrow, true, true, 100)),
		t_artifact_trait<t_hero_class>(k_hero_class_witch_king, get_ability(k_ability_panic)),
		t_artifact_trait<t_hero_class>(k_hero_class_beast_lord, get_beast_lord_ability()),
		t_artifact_trait<t_hero_class>(k_hero_class_monk, get_ability(k_ability_chaos_protection)),
		t_artifact_trait<t_hero_class>(k_hero_class_dark_priest, get_ability(k_ability_vampire)),
		t_artifact_trait<t_hero_class>(k_hero_class_heretic, get_ability(k_ability_ignore_wards)),
		// Retail bug: the text says 20 experience points more each day. One level gives 10.
		t_artifact_trait<t_hero_class>(k_hero_class_summoner, get_skill(k_skill_summoning, 1)),
		t_artifact_trait<t_hero_class>(k_hero_class_shadow_mage,
			get_spell_effect(k_spell_blur, k_artifact_target_owner)),
		t_artifact_trait<t_hero_class>(k_hero_class_wizard, get_spell_cost_effect(k_artifact_target_owner, -2, 0)),
		t_artifact_trait<t_hero_class>(k_hero_class_enchanter, get_enchanter_ability()),
		t_artifact_trait<t_hero_class>(k_hero_class_lich, get_ability(k_ability_aging)),
		t_artifact_trait<t_hero_class>(k_hero_class_demonologist, get_demonary(50)),
		t_artifact_trait<t_hero_class>(k_hero_class_warlock, get_mana(10, 1))};

	count = ELEMENTS_OF(k_class_definitions);
	return k_class_definitions;
}

t_artifact_effect_list const& get_class_effects(t_hero_class hero_class)
{
	DATA_AT(0x00ab60c8)
	static t_artifact_effect_list class_effects[k_hero_class_count];
	DATA_AT(0x00ab7f46)
	static bool class_initialized = false;

	if (!class_initialized)
	{
		int                                   count;
		t_artifact_trait<t_hero_class> const* definitions = get_class_definitions(count);

		class_initialized = true;
		for (int i = 0; i < count; i++)
			class_effects[definitions[i].get_type()] = definitions[i].get_effects();
	}
	return class_effects[hero_class];
}

// The ability of a class is an artifact that nobody sees.
VA(0x00665f90, 0x2ad)
t_artifact get_class_ability(t_hero_class hero_class)
{
	t_artifact                    result;
	t_artifact_effect_list const& effects = get_class_effects(hero_class);

	if (effects.empty())
		return result;
	result.set_icon(k_artifact_shield);
	result.set_effects(effects);
	return result;
}
