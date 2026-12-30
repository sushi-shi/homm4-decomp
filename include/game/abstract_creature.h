// What a stack of creatures and a hero have in common with a creature in combat.
//
// Evidence: the order of the virtual functions is that of the table of t_hero in the executable,
// and the debug map has their names.
#ifndef ABSTRACT_CREATURE_H
#define ABSTRACT_CREATURE_H

#include <string>

#include "cached_ptr.h"
#include "creature_type.h"
#include "spell.h"
#include "town_type.h"

class t_abstract_grail_data_source;
class t_artifact;
class t_bitmap_layer;
class t_hero;

enum t_artifact_slot;
enum t_creature_ability;
enum t_skill_mastery;
enum t_skill_type;
enum t_terrain_type;

// As many creatures as the stack has, where a function asks for their number. The name is ours.
int const k_whole_stack = -1;

// The index in the backpack of an artifact that a hero wears, and of no artifact. The name is ours.
int const k_not_in_backpack = -1;

class t_has_defense
{
public:
	virtual ~t_has_defense();

	virtual float get_defense_basic(bool ranged) const = 0;
	virtual float get_defense_bonus(bool ranged) const = 0;
};

class t_abstract_creature : virtual public t_has_defense
{
public:
	virtual ~t_abstract_creature();

	virtual bool              can_cast(t_spell spell) const = 0;
	virtual t_town_type       get_alignment() const = 0;
	virtual t_artifact const& get_artifact(t_artifact_slot slot) const = 0;
	virtual int               get_backpack_count() const = 0;
	virtual t_artifact const& get_backpack_slot(int index) const = 0;
	virtual t_hero const*     get_const_hero() const = 0;
	virtual int               get_combat_movement() const = 0;
	virtual t_creature_type   get_creature_type() const = 0;
	virtual int               get_damage_high() const = 0;
	virtual int               get_damage_low() const = 0;
	virtual float             get_defense_reduction(bool ranged) const = 0;
	virtual int               get_experience_value(int count) const = 0;
	virtual int               get_hit_points() const = 0;
	virtual int               get_luck() const = 0;
	virtual std::string       get_name(bool with_article, int count = k_whole_stack) const = 0;
	virtual int               get_maximum_spell_points() const = 0;
	virtual int               get_number() const = 0;
	virtual float             get_offense(bool ranged) const = 0;
	// With as_living a dead hero does not look dead.
	virtual t_cached_ptr<t_bitmap_layer> get_portrait(int size, bool as_living) const = 0;
	virtual int                          get_shots() const = 0;
	virtual t_skill_mastery              get_skill(t_skill_type skill) const = 0;
	virtual int                          get_speed() const = 0;
	virtual int                          get_spell_cost(t_spell spell) const = 0;
	virtual int        get_spell_power(t_spell spell, t_abstract_grail_data_source const& grail_data, int number) const = 0;
	virtual int        get_spell_points() const = 0;
	virtual bool       is_native_terrain(t_terrain_type terrain) const;
	virtual bool       has_ability(t_creature_ability ability) const = 0;
	virtual bool       knows_spell(t_spell spell) const = 0;
	virtual t_artifact remove_backpack(int index) = 0;

	bool  can_cast_spells() const;
	float get_damage_modifier(t_has_defense const& target, bool ranged) const
	{
		return get_damage_modifier(target, ranged, get_offense(ranged));
	}
	float get_damage_modifier(t_has_defense const& defender, bool ranged, float attack_factor) const;
	int   get_range_effect(int range, bool is_obscured) const;

	t_hero* get_hero() // NULL for creatures
	{
		return const_cast<t_hero*>(get_const_hero());
	}
	t_hero const* get_hero() const
	{
		return get_const_hero();
	}
};

#endif
