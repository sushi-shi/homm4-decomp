#include "precompiled.h"

#include "get_artifact_damage_modifier.h"

#include <string.h>

#include "artifact.h"
#include "artifact_effect_visitor.h"
#include "artifact_prop_ability.h"
#include "artifact_props.h"
#include "creature_stack.h"
#include "external_string.h"
#include "hero.h"
#include "material_array.h"
#include "replace_keywords.h"
#include "skill.h"
#include "spell_properties.h"

namespace
{
	class t_artifact_weapon_visitor : public t_artifact_effect_visitor
	{
	public:
		t_artifact_weapon_visitor(bool ranged);

		virtual bool visit_combat(t_artifact_prop::t_combat& effect);

		int get_modifier() const
		{
			return m_modifier;
		}

	protected:
		int  m_modifier;
		bool m_ranged;
	}; // SIZE(t_artifact_weapon_visitor, 0x10)
}

t_artifact_weapon_visitor::t_artifact_weapon_visitor(bool ranged)
{
	m_ranged = ranged;
	m_modifier = 0;
}

VA(0x00725080, 0x39)
bool t_artifact_weapon_visitor::visit_combat(t_artifact_prop::t_combat& effect)
{
	if (effect.get_effect() != k_artifact_effect_weapon)
		return false;
	if (!effect.affects(m_ranged))
		return false;
	m_modifier += effect.get_amount();
	return false;
}

VA(0x007250c0, 0x6c)
int get_artifact_damage_modifier(t_hero const& hero, bool ranged)
{
	t_artifact_weapon_visitor visitor(ranged);

	hero.accept(visitor);
	return visitor.get_modifier();
}

namespace
{
	class t_artifact_armor_visitor : public t_artifact_weapon_visitor
	{
	public:
		t_artifact_armor_visitor(bool ranged, t_artifact_target target);

		virtual bool visit_combat(t_artifact_prop::t_combat& effect);

	protected:
		t_artifact_target m_target;
	};
}

t_artifact_armor_visitor::t_artifact_armor_visitor(bool ranged, t_artifact_target target)
	: t_artifact_weapon_visitor(ranged)
{
	m_target = target;
}

VA(0x00725130, 0x43)
bool t_artifact_armor_visitor::visit_combat(t_artifact_prop::t_combat& effect)
{
	if (effect.get_effect() != k_artifact_effect_defense)
		return false;
	if (effect.get_target() != m_target)
		return false;
	if (!effect.affects(m_ranged))
		return false;
	m_modifier += effect.get_amount();
	return false;
}

VA(0x00725180, 0x70)
int get_artifact_armor_value(t_hero const& hero, bool ranged)
{
	t_artifact_armor_visitor visitor(ranged, k_artifact_target_owner);

	hero.accept(visitor);
	return visitor.get_modifier();
}

VA(0x007251f0, 0x74)
int get_artifact_creature_defense_bonus(t_hero const& hero, bool ranged)
{
	t_artifact_armor_visitor visitor(ranged, k_artifact_target_friendly_creatures);

	hero.accept(visitor);
	return visitor.get_modifier();
}

namespace
{
	class t_spell_cost_visitor : public t_artifact_effect_visitor
	{
	public:
		t_spell_cost_visitor(t_spell spell);

		virtual bool visit_spell_cost(t_artifact_prop::t_spell_cost_base& effect);

		int get_modifier() const
		{
			return m_modifier;
		}
		int get_percentage() const
		{
			return m_percentage;
		}

	protected:
		int     m_modifier;
		int     m_percentage;
		t_spell m_spell;
	};
}

t_spell_cost_visitor::t_spell_cost_visitor(t_spell spell)
{
	m_spell = spell;
	m_modifier = 0;
	m_percentage = 100;
}

VA(0x00725270, 0x8c)
bool t_spell_cost_visitor::visit_spell_cost(t_artifact_prop::t_spell_cost_base& effect)
{
	if (effect.get_target() != k_artifact_target_owner && effect.get_target() != k_artifact_target_all)
		return false;
	if (!effect.has_spell(m_spell))
		return false;
	m_modifier += effect.get_amount();
	m_percentage = m_percentage * (effect.get_percentage() + 100) / 100;
	return false;
}

VA(0x00725300, 0xa5)
int get_artifact_spell_cost(t_hero const& hero, t_spell spell)
{
	t_spell_cost_visitor visitor(spell);
	int                  cost = get_spell_cost(spell);

	hero.accept(visitor);
	cost = cost * visitor.get_percentage() / 100;
	cost += visitor.get_modifier();
	if (cost < 1)
		cost = 1;
	return cost;
}

namespace
{
	class t_spell_power_visitor : public t_artifact_effect_visitor
	{
	public:
		t_spell_power_visitor(t_spell spell);

		virtual bool visit_spell_list(t_artifact_prop::t_spell_list_effect& effect);

		int get_modifier() const
		{
			return m_modifier;
		}

	protected:
		int     m_modifier;
		t_spell m_spell;
	};
}

t_spell_power_visitor::t_spell_power_visitor(t_spell spell)
{
	m_spell = spell;
	m_modifier = 0;
}

VA(0x007253b0, 0x7a)
bool t_spell_power_visitor::visit_spell_list(t_artifact_prop::t_spell_list_effect& effect)
{
	if (effect.get_effect() != k_artifact_effect_spell_power)
		return false;
	if (effect.get_target() != k_artifact_target_owner && effect.get_target() != k_artifact_target_all)
		return false;
	if (!effect.has_spell(m_spell))
		return false;
	m_modifier += effect.get_amount();
	return false;
}

VA(0x00725430, 0x6c)
int get_artifact_spell_power_modifier(t_hero const& hero, t_spell spell)
{
	t_spell_power_visitor visitor(spell);

	hero.accept(visitor);
	return visitor.get_modifier();
}

namespace
{
	class t_skill_power_visitor : public t_artifact_effect_visitor
	{
	public:
		t_skill_power_visitor(t_skill_type skill);

		virtual bool visit_skill(t_artifact_prop::t_skill_effect& effect);

		int get_modifier() const
		{
			return m_modifier;
		}

	protected:
		int          m_modifier;
		t_skill_type m_skill;
	};
}

t_skill_power_visitor::t_skill_power_visitor(t_skill_type skill)
{
	m_skill = skill;
	m_modifier = 0;
}

VA(0x007254a0, 0x30)
bool t_skill_power_visitor::visit_skill(t_artifact_prop::t_skill_effect& effect)
{
	if (effect.get_effect() != k_artifact_effect_skill)
		return false;
	if (effect.get_skill() != m_skill)
		return false;
	m_modifier += effect.get_amount();
	return false;
}

VA(0x007254d0, 0x6c)
int get_artifact_skill_modifier(t_hero const& hero, t_skill_type skill)
{
	t_skill_power_visitor visitor(skill);

	hero.accept(visitor);
	return visitor.get_modifier();
}

namespace
{
	// Adds up the effects of one kind.
	class t_sum_visitor : public t_artifact_effect_visitor
	{
	public:
		t_sum_visitor(t_artifact_effect_type type, t_artifact_target target)
		{
			m_type = type;
			m_modifier = 0;
			m_target = target;
		}

		virtual bool visit(t_artifact_effect& effect);

		int get_modifier() const;

	protected:
		int                    m_modifier;
		t_artifact_target      m_target;
		t_artifact_effect_type m_type;
	};

	inline int t_sum_visitor::get_modifier() const
	{
		return m_modifier;
	}
}

VA(0x00725540, 0x35)
bool t_sum_visitor::visit(t_artifact_effect& effect)
{
	if (effect.get_effect() != m_type)
		return false;
	if (effect.get_target() != m_target && effect.get_target() != k_artifact_target_all)
		return false;
	m_modifier += effect.get_amount();
	return false;
}

VA(0x007255a0, 0x74)
static int get_artifact_modifier(t_hero const& hero, t_artifact_effect_type type, t_artifact_target target)
{
	t_sum_visitor visitor(type, target);

	hero.accept(visitor);
	return visitor.get_modifier();
}

VA(0x00725580, 0x15)
int get_artifact_speed_modifier(t_hero const& hero, t_artifact_target target)
{
	return get_artifact_modifier(hero, k_artifact_effect_speed, target);
}

VA(0x00725620, 0x12)
int get_artifact_creature_attack_bonus(t_hero const& hero)
{
	return get_artifact_modifier(hero, k_artifact_effect_creature_attack, k_artifact_target_friendly_creatures);
}

VA(0x00725640, 0x12)
int get_artifact_scouting_bonus(t_hero const& hero)
{
	return get_artifact_modifier(hero, k_artifact_effect_scouting, k_artifact_target_owner);
}

namespace
{
	class t_income_visitor : public t_artifact_effect_visitor
	{
	public:
		t_income_visitor(t_material_array& income)
			: m_income(income)
		{
		}

		virtual bool visit_income(t_artifact_prop::t_income& effect);

	protected:
		t_material_array& m_income;
	};
}

VA(0x00725660, 0x29)
bool t_income_visitor::visit_income(t_artifact_prop::t_income& effect)
{
	m_income += effect.get_bonus();
	return false;
}

VA(0x00725690, 0x69)
void get_artifact_income(t_hero const& hero, t_material_array& income)
{
	t_income_visitor visitor(income);

	income.set(0);
	hero.accept(visitor);
}

namespace
{
	class t_magic_weapon_visitor : public t_artifact_effect_visitor
	{
	public:
		t_magic_weapon_visitor(int level, bool ranged);

		int          get_damage(std::vector<int>& damage);
		virtual bool visit_damage(t_artifact_prop::t_damage_bonus_base& effect);

	protected:
		int  m_damage[k_damage_type_count];
		int  m_level; // of the hero
		bool m_ranged;
	};
}

t_magic_weapon_visitor::t_magic_weapon_visitor(int level, bool ranged)
{
	m_level = level;
	m_ranged = ranged;
	memset(m_damage, 0, sizeof(m_damage));
}

int t_magic_weapon_visitor::get_damage(std::vector<int>& damage)
{
	int total = 0;

	damage.resize(k_damage_type_count);
	for (int i = 0; i < k_damage_type_count; i++)
	{
		damage[i] = m_damage[i];
		total += m_damage[i];
	}
	return total;
}

VA(0x00725700, 0x52)
bool t_magic_weapon_visitor::visit_damage(t_artifact_prop::t_damage_bonus_base& effect)
{
	if (effect.get_effect() != k_artifact_effect_magic_weapon)
		return false;
	if (effect.get_target() != k_artifact_target_owner)
		return false;
	if (!effect.affects(m_ranged))
		return false;

	int bonus = effect.get_amount() + effect.get_additional_bonus() * m_level / effect.get_levels_per_bonus();

	m_damage[effect.get_damage_type()] += bonus;
	return false;
}

VA(0x00725760, 0xfc)
int get_artifact_damage(t_hero const& hero, bool ranged, std::vector<int>& damage)
{
	t_magic_weapon_visitor visitor(hero.get_level(), ranged);
	// Chosen for the match, not proven: the debug build has 7 bytes here that nothing
	// reads; the name is ours.
	int                    total = 0;

	hero.accept(visitor);
	return visitor.get_damage(damage);
}

VA(0x00725860, 0x109)
int get_artifact_damage(t_creature_stack const& stack, bool ranged)
{
	t_hero const*    hero = stack.get_hero();
	std::vector<int> damage;

	if (hero == NULL)
		return 0;
	return get_artifact_damage(*hero, ranged, damage);
}

namespace
{
	class t_terrain_visitor : public t_artifact_effect_visitor
	{
	public:
		t_terrain_visitor(t_terrain_type terrain);

		virtual bool visit(t_artifact_effect& effect);

	protected:
		t_terrain_type m_terrain;
	};
}

t_terrain_visitor::t_terrain_visitor(t_terrain_type terrain)
{
	m_terrain = terrain;
}

// The amount of such an effect is the terrain.
VA(0x00725970, 0x2d)
bool t_terrain_visitor::visit(t_artifact_effect& effect)
{
	if (effect.get_effect() != k_artifact_effect_terrain)
		return false;
	return effect.get_amount() == m_terrain;
}

VA(0x007259a0, 0x66)
bool has_terrain_artifact(t_hero const& hero, t_terrain_type terrain)
{
	t_terrain_visitor visitor(terrain);

	return hero.accept(visitor);
}

namespace
{
	class t_movement_visitor : public t_artifact_effect_visitor
	{
	public:
		t_movement_visitor(bool at_sea);

		virtual bool visit_movement(t_artifact_prop::t_movement& effect);

		int get_modifier() const
		{
			return m_modifier;
		}

	protected:
		int  m_modifier;
		bool m_at_sea;
	};
}

t_movement_visitor::t_movement_visitor(bool at_sea)
{
	m_modifier = 0;
	m_at_sea = at_sea;
}

VA(0x00725a10, 0x2e)
bool t_movement_visitor::visit_movement(t_artifact_prop::t_movement& effect)
{
	if (m_at_sea)
	{
		if (!effect.affects_sea())
			return false;
	}
	else if (!effect.affects_land())
		return false;
	m_modifier += effect.get_amount();
	return false;
}

VA(0x00725a40, 0x6c)
int get_artifact_adventure_move_bonus(t_hero const& hero, bool at_sea)
{
	t_movement_visitor visitor(at_sea);

	hero.accept(visitor);
	return visitor.get_modifier();
}

VA(0x00725ab0, 0x12)
int get_artifact_spell_point_modifier(t_hero const& hero)
{
	return get_artifact_modifier(hero, k_artifact_effect_spell_points, k_artifact_target_owner);
}

VA(0x00725ad0, 0x12)
int get_artifact_spell_point_recovery(t_hero const& hero)
{
	return get_artifact_modifier(hero, k_artifact_effect_spell_point_recovery, k_artifact_target_owner);
}

VA(0x00725af0, 0x12)
int get_artifact_luck(t_hero const& hero)
{
	return get_artifact_modifier(hero, k_artifact_effect_luck, k_artifact_target_owner);
}

VA(0x00725b10, 0x12)
int get_artifact_morale(t_hero const& hero)
{
	return get_artifact_modifier(hero, k_artifact_effect_morale, k_artifact_target_owner);
}

namespace
{
	class t_resistance_visitor : public t_artifact_effect_visitor
	{
	public:
		t_resistance_visitor();

		int          get_modifier() const;
		virtual bool visit(t_artifact_effect& effect);

	protected:
		int m_modifier;
	};
}

t_resistance_visitor::t_resistance_visitor()
	: m_modifier(0)
{
}

int t_resistance_visitor::get_modifier() const
{
	return m_modifier;
}

VA(0x00725b30, 0x5b)
bool t_resistance_visitor::visit(t_artifact_effect& effect)
{
	if (effect.get_effect() != k_artifact_effect_magic_resistance)
		return false;
	if (effect.get_target() != k_artifact_target_owner && effect.get_target() != k_artifact_target_all)
		return false;
	m_modifier += (100 - m_modifier) * effect.get_amount() / 100;
	return false;
}

VA(0x00725b90, 0x64)
int get_artifact_magic_resistance(t_hero const& hero)
{
	t_resistance_visitor visitor;

	hero.accept(visitor);
	return visitor.get_modifier();
}

namespace
{
	class t_scroll_visitor : public t_artifact_effect_visitor
	{
	public:
		t_scroll_visitor(t_hero& hero)
			: m_hero(hero)
		{
		}

		virtual bool visit_spell(t_artifact_prop::t_single_spell& effect);
		virtual bool visit_spell_list(t_artifact_prop::t_spell_list_effect& effect);

	protected:
		t_hero& m_hero;
	};
}

VA(0x00725c00, 0x59)
bool t_scroll_visitor::visit_spell(t_artifact_prop::t_single_spell& effect)
{
	if (effect.get_effect() != k_artifact_effect_scroll)
		return false;
	m_hero.add_scroll_spell(effect.get_spell());
	return false;
}

VA(0x00725c60, 0xa5)
bool t_scroll_visitor::visit_spell_list(t_artifact_prop::t_spell_list_effect& effect)
{
	if (effect.get_effect() != k_artifact_effect_spell_book)
		return false;

	std::set<t_spell> const&          spells = effect.get_spells();
	std::set<t_spell>::const_iterator spell = spells.begin();
	std::set<t_spell>::const_iterator end = spells.end();

	for (; spell != end; ++spell)
		m_hero.add_book_spell(*spell);
	return false;
}

VA(0x00725d10, 0x5c)
void set_artifact_spells(t_hero& hero)
{
	t_scroll_visitor visitor(hero);

	hero.accept(visitor);
}

namespace
{
	class t_parchment_visitor : public t_artifact_effect_visitor
	{
	public:
		t_parchment_visitor(t_hero& hero)
			: m_hero(hero)
		{
			m_used = false;
		}

		virtual bool visit_spell(t_artifact_prop::t_single_spell& effect);

		std::string get_message() const;
		bool        used() const;

	protected:
		t_hero&     m_hero;
		std::string m_message; // a line for each spell
		bool        m_used;
	};

	inline std::string t_parchment_visitor::get_message() const
	{
		return m_message;
	}

	inline bool t_parchment_visitor::used() const
	{
		return m_used;
	}
}

DATA_AT(0x00abad58)
static t_external_string const k_text_already_known("damage_modifier_already_known.misc");
DATA_AT(0x00abad40)
static t_external_string const k_text_insufficient_skill("damage_modifier_insufficient_skill.misc");
DATA_AT(0x00abad28)
static t_external_string const k_text_learned("damage_modifier_learned.misc");

VA(0x007260a0, 0x2fb)
bool t_parchment_visitor::visit_spell(t_artifact_prop::t_single_spell& effect)
{
	if (effect.get_effect() != k_artifact_effect_parchment)
		return false;

	t_spell spell = effect.get_spell();

	if (!m_message.empty())
		m_message += "\n";
	if (m_hero.in_spellbook(spell))
		m_message += k_text_already_known;
	else if (!m_hero.learn_spell(spell))
	{
		t_town_type alignment = get_spell_alignment(spell);
		int         level = get_spell_level(spell);
		t_skill     skill;

		skill.type = t_skill_type(alignment + k_skill_life);
		skill.mastery = t_skill_mastery(level - 1);
		m_message += k_text_insufficient_skill;
		m_message = replace_keywords(m_message, skill);
	}
	else
	{
		m_message += k_text_learned;
		m_used = true;
	}
	m_message = replace_keywords(m_message, &m_hero);
	m_message = replace_keywords(m_message, "%spell_name", get_spell_name(spell));
	return false;
}

VA(0x007263a0, 0x15d)
bool use_parchment(t_hero& hero, t_artifact const& artifact, std::string* message)
{
	t_parchment_visitor visitor(hero);

	artifact.accept(visitor);
	if (message != NULL)
		*message = visitor.get_message();
	return visitor.used();
}

namespace
{
	class t_discount_visitor : public t_artifact_effect_visitor
	{
	public:
		t_discount_visitor()
		{
			m_result = 0;
		}

		virtual bool visit(t_artifact_effect& effect);

		int get_result() const;

	protected:
		int m_result;
	};

	inline int t_discount_visitor::get_result() const
	{
		return m_result;
	}
}

VA(0x007266a0, 0x28)
bool t_discount_visitor::visit(t_artifact_effect& effect)
{
	if (effect.get_effect() != k_artifact_effect_recruitment_discount)
		return false;
	if (m_result < effect.get_amount())
		m_result = effect.get_amount();
	return false;
}

VA(0x007266d0, 0x64)
int get_artifact_recruitment_discount(t_hero const& hero)
{
	t_discount_visitor visitor;

	hero.accept(visitor);
	return visitor.get_result();
}

VA(0x00726740, 0x12)
int get_artifact_health_bonus(t_hero const& hero)
{
	return get_artifact_modifier(hero, k_artifact_effect_health, k_artifact_target_owner);
}

namespace
{
	class t_effect_presence_visitor : public t_artifact_effect_visitor
	{
	public:
		t_effect_presence_visitor(t_artifact_effect_type type)
		{
			m_type = type;
		}

		virtual bool visit(t_artifact_effect& effect);

	protected:
		t_artifact_effect_type m_type;
	};
}

VA(0x00726760, 0x1c)
bool t_effect_presence_visitor::visit(t_artifact_effect& effect)
{
	return effect.get_effect() == m_type;
}

VA(0x007267a0, 0x7e)
static bool has_effect(t_hero const& hero, t_artifact_effect_type type, t_artifact const** artifact)
{
	t_effect_presence_visitor visitor(type);
	bool                      result = hero.accept(visitor);

	if (result && artifact != NULL)
		*artifact = visitor.get_artifact();
	return result;
}

VA(0x00726780, 0x12)
bool has_seamans_hat(t_hero const& hero)
{
	return has_effect(hero, k_artifact_effect_seamans_hat, NULL);
}

VA(0x00726820, 0x15)
bool has_shackles_of_war(t_hero const& hero, t_artifact const*& artifact)
{
	return has_effect(hero, k_artifact_effect_shackles_of_war, &artifact);
}

namespace
{
	class t_ability_presence_visitor : public t_artifact_effect_visitor
	{
	public:
		t_ability_presence_visitor(t_creature_ability ability)
		{
			m_ability = ability;
		}

		virtual bool visit_ability(t_artifact_prop::t_give_ability& effect);

	protected:
		t_creature_ability m_ability;
	};
}

VA(0x00726840, 0x24)
bool t_ability_presence_visitor::visit_ability(t_artifact_prop::t_give_ability& effect)
{
	if (effect.get_target() != k_artifact_target_owner)
		return false;
	return effect.get_ability() == m_ability;
}

VA(0x00726870, 0x66)
bool artifact_gives_ability(t_hero const& hero, t_creature_ability ability)
{
	t_ability_presence_visitor visitor(ability);

	return hero.accept(visitor);
}
