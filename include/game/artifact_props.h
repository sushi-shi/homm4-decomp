// The kinds of effects of artifacts that know more than whom they serve and how strong
// they are: a class for each.
//
// Evidence: the numbers of the initializers in the debug build. Units that have artifact.h have no
// std::set<t_spell>, which t_spell_list_effect brings, while units that ask for these classes have
// it. So they stand in a header of their own, and t_base, which artifact_prop_ability.h uses
// without them, does not. The name is ours, after the namespace. In alphabetical order it stands
// behind artifact_prop_ability.h, as in the game: there default_artifacts has the constructor of
// t_give_ability in front of t_combat::init.
#ifndef ARTIFACT_PROPS_H
#define ARTIFACT_PROPS_H

#include <set>
#include <streambuf>
#include <vector>

#include "artifact_effect.h"
#include "artifact_effect_type.h"
#include "artifact_type.h"
#include "damage_type.h"
#include "material_array.h"
#include "skill_type.h"
#include "spell.h"
#include "town_type.h"

class t_artifact_effect_visitor;

namespace t_artifact_prop
{
	// One of several kinds of effects with the same class.
	template <class t_base_effect, t_artifact_effect_type t_type>
	class t_effect : public t_base_effect
	{
	public:
		t_effect()
		{
		}
		t_effect(t_artifact_target target, int amount)
		{
			init(target, amount);
		}
		t_effect(t_artifact_target target, int amount, int percentage)
		{
			init(target, amount, percentage);
		}
		t_effect(int amount, bool land, bool sea)
		{
			init(amount, land, sea);
		}
		t_effect(int amount, int additional_bonus, int levels_per_bonus, bool melee, bool ranged, t_damage_type type)
		{
			init(amount, additional_bonus, levels_per_bonus, melee, ranged, type);
		}
		t_effect(bool melee, bool ranged, t_artifact_target target, int amount)
		{
			init(melee, ranged, target, amount);
		}
		t_effect(t_skill_type skill, int amount)
		{
			init(skill, amount);
		}
		t_effect(t_spell spell, bool melee, bool ranged, int amount)
		{
			init(spell, melee, ranged, amount);
		}
		t_effect(t_spell spell, int charges, int points_per_round)
		{
			init(spell, charges, points_per_round);
		}
		t_effect(t_spell spell, t_artifact_target target, int amount)
		{
			init(spell, target, amount);
		}
		t_effect(t_town_type alignment, int damage, int hit_points, int speed, t_artifact_target target)
		{
			init(alignment, damage, hit_points, speed, target);
		}

		static t_artifact_effect* create();

		virtual t_artifact_effect*     clone() const;
		virtual t_artifact_effect_type get_effect() const;
	};

	template <class t_base_effect, t_artifact_effect_type t_type>
	t_artifact_effect* t_effect<t_base_effect, t_type>::create()
	{
		return new t_effect;
	}

	template <class t_base_effect, t_artifact_effect_type t_type>
	t_artifact_effect* t_effect<t_base_effect, t_type>::clone() const
	{
		return new t_effect(*this);
	}

	template <class t_base_effect, t_artifact_effect_type t_type>
	t_artifact_effect_type t_effect<t_base_effect, t_type>::get_effect() const
	{
		return t_type;
	}

	// For creatures of one alignment. The amount is the damage in percent. Only the
	// supreme artifact of each alignment has it, and these five are no part of the game:
	// nothing asks for the numbers.
	//
	// Evidence: the texts of the five. The Holy Crown gives the creatures of Life "+50% Damage,
	// +50% Hit Points and +2 Speed", those of Death and Chaos -33%, -33% and -1
	// (get_supreme_artifact has -2).
	class t_aligned_bonus_base : public t_artifact_effect
	{
	public:
		virtual bool accept(t_artifact_effect_visitor& visitor);
		virtual bool read(std::streambuf& stream);
		virtual bool write(std::streambuf& stream) const;

		void init(t_town_type alignment, int damage, int hit_points, int speed, t_artifact_target target)
		{
			t_artifact_effect::init(target, damage);
			m_alignment = alignment;
			m_hit_points = hit_points;
			m_speed = speed;
		}

	protected:
		t_town_type m_alignment;
		int         m_hit_points; // in percent
		int         m_speed;
	}; // SIZE(t_aligned_bonus_base, 0x1c)

	// FLAGGED FOR CLEANUP (accepted for 100%): this function and the four of its kind below,
	// create_movement(), create_skill(), create_spell_with_attack() and create_spell_charges().
	// Nobody calls them. default_artifacts.cpp has functions of its own with the arguments of the
	// last four and with proven names: get_movement(), get_skill(), get_spell_attack() and
	// get_spell_charges().
	//
	// Evidence: something in the header asks for the whole class t_effect of these five kinds, each
	// behind its base class. Their instances come in front of all others, in the order of the
	// classes here, in artifact_effect and default_artifacts, in the game and in the debug build.
	// What asks is not known. A typedef of each does not do it (11 functions stand elsewhere then).
	// With the five constructors written as specializations behind the classes artifact_effect is
	// right, but default_artifacts has them in front, and three of its functions have other code.
	inline t_artifact_effect* create_aligned_bonus(
		t_town_type alignment, int damage, int hit_points, int speed, t_artifact_target target)
	{
		return new t_effect<t_aligned_bonus_base, k_artifact_effect_aligned_bonus>(
			alignment, damage, hit_points, speed, target);
	}

	// The kinds of attacks that an effect changes.
	class t_attack
	{
	public:
		bool read(std::streambuf& stream);
		bool write(std::streambuf& stream) const;

		bool affects(bool ranged) const
		{
			if (ranged)
				return m_ranged;
			return m_melee;
		}
		bool affects_melee() const
		{
			return m_melee;
		}
		bool affects_ranged() const
		{
			return m_ranged;
		}

	protected:
		bool m_melee;
		bool m_ranged;
	};

	class t_combat : public t_artifact_effect, public t_attack
	{
	public:
		t_combat()
		{
		}

		virtual bool accept(t_artifact_effect_visitor& visitor);
		virtual bool read(std::streambuf& stream);
		virtual bool write(std::streambuf& stream) const;

		void init(bool melee, bool ranged, t_artifact_target target, int amount);
	}; // SIZE(t_combat, 0x14)

	inline void t_combat::init(bool melee, bool ranged, t_artifact_target target, int amount)
	{
		t_artifact_effect::init(target, amount);
		m_melee = melee;
		m_ranged = ranged;
	}

	// The artifact is a part of a better one. Nothing in the game reads this, so all the parts
	// together do not make the whole.
	class t_fragment : public t_base<k_artifact_effect_fragment>
	{
	public:
		t_fragment()
		{
		}
		t_fragment(t_artifact_type artifact, int count)
		{
			m_artifact = artifact;
			m_count = count;
		}

		static t_artifact_effect* create();

		virtual bool               accept(t_artifact_effect_visitor& visitor);
		virtual t_artifact_effect* clone() const;
		virtual bool               read(std::streambuf& stream);
		virtual bool               write(std::streambuf& stream) const;

	protected:
		t_artifact_type m_artifact; // the whole
		int             m_count;    // how many parts it has
	}; // SIZE(t_fragment, 0x18)

	// More creatures of each level grow in the towns.
	class t_creature_growth : public t_base<k_artifact_effect_creature_growth>
	{
	public:
		enum
		{
			k_level_count = 4
		};

		static t_artifact_effect* create();

		virtual bool               accept(t_artifact_effect_visitor& visitor);
		virtual t_artifact_effect* clone() const;
		virtual bool               read(std::streambuf& stream);
		virtual bool               write(std::streambuf& stream) const;

		int get_bonus(int level) const
		{
			return m_bonus[level];
		}
		void set_bonus(int level, int bonus)
		{
			m_bonus[level] = bonus;
		}

	protected:
		int m_bonus[k_level_count];
	}; // SIZE(t_creature_growth, 0x20)

	// A weapon that does damage of its own kind, more of it for heroes of higher levels.
	class t_damage_bonus_base : public t_artifact_effect, public t_attack
	{
	public:
		virtual bool accept(t_artifact_effect_visitor& visitor);
		virtual bool read(std::streambuf& stream);
		virtual bool write(std::streambuf& stream) const;

		int get_additional_bonus() const
		{
			return m_additional_bonus;
		}
		t_damage_type get_damage_type() const
		{
			return m_damage_type;
		}
		int get_levels_per_bonus() const
		{
			return m_levels_per_bonus;
		}

		void init(int amount, int additional_bonus, int levels_per_bonus, bool melee, bool ranged, t_damage_type type)
		{
			m_amount = amount;
			m_additional_bonus = additional_bonus;
			m_levels_per_bonus = levels_per_bonus;
			m_melee = melee;
			m_ranged = ranged;
			m_damage_type = type;
		}

	protected:
		int           m_additional_bonus;
		t_damage_type m_damage_type;
		int           m_levels_per_bonus;
	}; // SIZE(t_damage_bonus_base, 0x20)

	class t_income : public t_base<k_artifact_effect_income>
	{
	public:
		t_income()
		{
		}
		t_income(t_material material, int amount)
		{
			m_bonus[material] = amount;
		}

		static t_artifact_effect* create();

		virtual bool               accept(t_artifact_effect_visitor& visitor);
		virtual t_artifact_effect* clone() const;
		virtual bool               read(std::streambuf& stream);
		virtual bool               write(std::streambuf& stream) const;

		t_material_array const& get_bonus() const
		{
			return m_bonus;
		}

	protected:
		t_material_array m_bonus;
	}; // SIZE(t_income, 0x2c)

	class t_movement : public t_artifact_effect
	{
	public:
		t_movement()
		{
		}

		virtual bool accept(t_artifact_effect_visitor& visitor);
		virtual bool read(std::streambuf& stream);
		virtual bool write(std::streambuf& stream) const;

		bool affects_land() const
		{
			return m_land;
		}
		bool affects_sea() const
		{
			return m_sea;
		}

	protected:
		void init(int amount, bool land, bool sea)
		{
			m_amount = amount;
			m_land = land;
			m_sea = sea;
		}

		bool m_land;
		bool m_sea;
	}; // SIZE(t_movement, 0x14)

	// For the order of the instances alone, see create_aligned_bonus().
	inline t_artifact_effect* create_movement(int amount, bool land, bool sea)
	{
		return new t_effect<t_movement, k_artifact_effect_movement>(amount, land, sea);
	}

	class t_single_spell : public t_artifact_effect
	{
	public:
		virtual bool accept(t_artifact_effect_visitor& visitor);
		virtual int  get_level() const;
		virtual bool read(std::streambuf& stream);
		virtual bool write(std::streambuf& stream) const;

		t_spell get_spell() const
		{
			return m_spell;
		}

		void init(t_spell spell, t_artifact_target target, int amount)
		{
			t_artifact_effect::init(target, amount);
			m_spell = spell;
		}

	protected:
		t_spell m_spell;
	}; // SIZE(t_single_spell, 0x14)

	class t_cast_once_in_combat_base : public t_single_spell
	{
	public:
		virtual bool accept(t_artifact_effect_visitor& visitor);
	}; // SIZE(t_cast_once_in_combat_base, 0x14)

	class t_skill_effect : public t_artifact_effect
	{
	public:
		virtual bool accept(t_artifact_effect_visitor& visitor);
		virtual bool read(std::streambuf& stream);
		virtual bool write(std::streambuf& stream) const;

		t_skill_type get_skill() const
		{
			return m_skill;
		}

		void init(t_skill_type skill, int amount)
		{
			m_skill = skill;
			m_amount = amount;
		}

	protected:
		t_skill_type m_skill;
	}; // SIZE(t_skill_effect, 0x14)

	// For the order of the instances alone, see create_aligned_bonus().
	inline t_artifact_effect* create_skill(t_skill_type skill, int amount)
	{
		return new t_effect<t_skill_effect, k_artifact_effect_skill>(skill, amount);
	}

	// Each hit also casts the spell. The amount is the chance.
	class t_spell_with_attack_base : public t_single_spell, public t_attack
	{
	public:
		virtual bool accept(t_artifact_effect_visitor& visitor);
		virtual bool read(std::streambuf& stream);
		virtual bool write(std::streambuf& stream) const;

		void init(t_spell spell, bool melee, bool ranged, int amount)
		{
			t_single_spell::init(spell, k_artifact_target_owner, amount);
			m_melee = melee;
			m_ranged = ranged;
		}
	}; // SIZE(t_spell_with_attack_base, 0x18)

	// For the order of the instances alone, see create_aligned_bonus().
	inline t_artifact_effect* create_spell_with_attack(t_spell spell, bool melee, bool ranged, int amount)
	{
		return new t_effect<t_spell_with_attack_base, k_artifact_effect_spell_with_attack>(
			spell, melee, ranged, amount);
	}

	// Spell points of its own for one spell. The amount is how often it can be cast
	// when the artifact is full.
	class t_spell_charges_base : public t_single_spell
	{
	public:
		// Rounded up to what a whole number of rounds gives back.
		int get_max_spell_points() const;

		virtual bool accept(t_artifact_effect_visitor& visitor);
		virtual bool read(std::streambuf& stream);
		virtual bool write(std::streambuf& stream) const;

		int get_spell_points() const
		{
			return m_spell_points;
		}

		void init(t_spell spell, int charges, int points_per_round)
		{
			t_single_spell::init(spell, k_artifact_target_owner, charges);
			m_points_per_round = points_per_round;
			reset_spell_points();
		}
		void use_spell_points(int amount)
		{
			m_spell_points -= amount;
			if (m_spell_points < 0)
				m_spell_points = 0;
		}
		void reset_spell_points()
		{
			m_spell_points = get_max_spell_points();
		}
		void recharge()
		{
			m_spell_points += m_points_per_round;
			if (m_spell_points > get_max_spell_points())
				m_spell_points = get_max_spell_points();
		}

	protected:
		int m_spell_points;
		int m_points_per_round; // 0: nothing comes back during the combat
	}; // SIZE(t_spell_charges_base, 0x1c)

	// For the order of the instances alone, see create_aligned_bonus().
	inline t_artifact_effect* create_spell_charges(t_spell spell, int charges, int points_per_round)
	{
		return new t_effect<t_spell_charges_base, k_artifact_effect_spell_charges>(spell, charges, points_per_round);
	}

	// Effects that a hero has only while wearing all the artifacts of a set. Complete is
	// the first with such sets.
	class t_combined_effect : public t_artifact_effect
	{
	public:
		std::vector<t_artifact_type> const& get_artifacts() const
		{
			return m_artifacts;
		}
		int get_set() const
		{
			return m_set;
		}

		// What the hero gets from the effects of the set.
		bool accept_effects(t_artifact_effect_visitor& visitor);

		virtual bool accept(t_artifact_effect_visitor& visitor);
		virtual bool read(std::streambuf& stream);
		virtual bool write(std::streambuf& stream) const;

		void init(int set, std::vector<t_artifact_type> artifacts, t_artifact_effect_list effects);

	protected:
		std::vector<t_artifact_type> m_artifacts;
		t_artifact_effect_list       m_effects;
		int                          m_set; // a t_artifact_combination
	}; // SIZE(t_combined_effect, 0x34)

	class t_spell_list_effect : public t_artifact_effect
	{
	public:
		typedef std::set<t_spell> t_spell_list;

		virtual bool accept(t_artifact_effect_visitor& visitor);
		virtual bool read(std::streambuf& stream);
		virtual bool write(std::streambuf& stream) const;

		void add(t_spell spell)
		{
			m_spells.insert(spell);
		}
		t_spell_list const& get_spells() const
		{
			return m_spells;
		}
		bool has_spell(t_spell spell) const
		{
			return m_spells.count(spell) > 0;
		}

	protected:
		t_spell_list m_spells;
	}; // SIZE(t_spell_list_effect, 0x20)

	// The spells of the list cost less.
	class t_spell_cost_base : public t_spell_list_effect
	{
	public:
		virtual bool accept(t_artifact_effect_visitor& visitor);
		virtual bool read(std::streambuf& stream);
		virtual bool write(std::streambuf& stream) const;

		int get_percentage() const
		{
			return m_percentage;
		}

		void init(t_artifact_target target, int amount, int percentage)
		{
			t_artifact_effect::init(target, amount);
			m_percentage = percentage;
		}

	protected:
		int m_percentage;
	}; // SIZE(t_spell_cost_base, 0x24)

}

#endif
