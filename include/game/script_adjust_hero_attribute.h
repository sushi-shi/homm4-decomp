// The actions that change the attack, the defense, the speed or the most spell points of a hero.
//
// The keywords in a map call the attack "damage" (inc_damage) and the defense
// "max_hp" (inc_max_hp).
#ifndef SCRIPT_ADJUST_HERO_ATTRIBUTE_H
#define SCRIPT_ADJUST_HERO_ATTRIBUTE_H

#include "script_hero_adjustment_action.h"
#include "stat_type.h"

class t_script_adjust_hero_attribute : public t_script_hero_adjustment_action<unsigned short>
{
public:
	t_script_adjust_hero_attribute(t_stat_type attribute, int sign)
		: m_permanent(false), m_attribute(attribute), m_sign(sign)
	{
	}

	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

private:
	virtual void make_adjustment(t_adventure_map* map, t_hero* hero,
	                             t_counted_ptr<t_script_action_execution_context>& execution) const;

	bool        m_permanent;
	t_stat_type m_attribute;
	int         m_sign;
}; // SIZE(t_script_adjust_hero_attribute, 0x1c)

class t_script_adjust_hero_attack : public t_script_adjust_hero_attribute
{
public:
	t_script_adjust_hero_attack(int sign)
		: t_script_adjust_hero_attribute(k_stat_attack, sign)
	{
	}

private:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;
}; // SIZE(t_script_adjust_hero_attack, 0x1c)

class t_script_hero_decrease_attack : public t_script_adjust_hero_attack
{
public:
	t_script_hero_decrease_attack()
		: t_script_adjust_hero_attack(-1)
	{
	}
}; // SIZE(t_script_hero_decrease_attack, 0x1c)

class t_script_hero_decrease_defense : public t_script_adjust_hero_attribute
{
public:
	t_script_hero_decrease_defense()
		: t_script_adjust_hero_attribute(k_stat_defense, -1)
	{
	}

protected:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;
}; // SIZE(t_script_hero_decrease_defense, 0x1c)

class t_script_hero_decrease_max_spell_points : public t_script_adjust_hero_attribute
{
public:
	t_script_hero_decrease_max_spell_points()
		: t_script_adjust_hero_attribute(k_stat_maximum_spell_points, -1)
	{
	}

protected:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;
}; // SIZE(t_script_hero_decrease_max_spell_points, 0x1c)

class t_script_hero_decrease_speed : public t_script_adjust_hero_attribute
{
public:
	t_script_hero_decrease_speed()
		: t_script_adjust_hero_attribute(k_stat_speed, -1)
	{
	}

protected:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;
}; // SIZE(t_script_hero_decrease_speed, 0x1c)

class t_script_hero_increase_attack : public t_script_adjust_hero_attack
{
public:
	t_script_hero_increase_attack()
		: t_script_adjust_hero_attack(1)
	{
	}
}; // SIZE(t_script_hero_increase_attack, 0x1c)

class t_script_hero_increase_defense : public t_script_adjust_hero_attribute
{
public:
	t_script_hero_increase_defense()
		: t_script_adjust_hero_attribute(k_stat_defense, 1)
	{
	}

protected:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;
}; // SIZE(t_script_hero_increase_defense, 0x1c)

class t_script_hero_increase_max_spell_points : public t_script_adjust_hero_attribute
{
public:
	t_script_hero_increase_max_spell_points()
		: t_script_adjust_hero_attribute(k_stat_maximum_spell_points, 1)
	{
	}

protected:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;
}; // SIZE(t_script_hero_increase_max_spell_points, 0x1c)

class t_script_hero_increase_speed : public t_script_adjust_hero_attribute
{
public:
	t_script_hero_increase_speed()
		: t_script_adjust_hero_attribute(k_stat_speed, 1)
	{
	}

protected:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;
}; // SIZE(t_script_hero_increase_speed, 0x1c)

template <>
class t_script_action<k_script_decrease_damage> : public t_script_action_base<k_script_decrease_damage, t_script_hero_decrease_attack>
{
};

template <>
class t_script_action<k_script_decrease_max_hit_points>
	: public t_script_action_base<k_script_decrease_max_hit_points, t_script_hero_decrease_defense>
{
};

template <>
class t_script_action<k_script_decrease_max_spell_points>
	: public t_script_action_base<k_script_decrease_max_spell_points, t_script_hero_decrease_max_spell_points>
{
};

template <>
class t_script_action<k_script_decrease_speed> : public t_script_action_base<k_script_decrease_speed, t_script_hero_decrease_speed>
{
};

template <>
class t_script_action<k_script_increase_damage> : public t_script_action_base<k_script_increase_damage, t_script_hero_increase_attack>
{
};

// The debug build made t_script_hero_increase_attack here, so more defense was more attack.
//
// Evidence: the type names in the program have t_script_hero_increase_defense for action 0x1f.
template <>
class t_script_action<k_script_increase_max_hit_points>
	: public t_script_action_base<k_script_increase_max_hit_points, t_script_hero_increase_defense>
{
};

template <>
class t_script_action<k_script_increase_max_spell_points>
	: public t_script_action_base<k_script_increase_max_spell_points, t_script_hero_increase_max_spell_points>
{
};

template <>
class t_script_action<k_script_increase_speed> : public t_script_action_base<k_script_increase_speed, t_script_hero_increase_speed>
{
};

#endif
