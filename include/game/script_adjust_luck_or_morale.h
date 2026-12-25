// The actions that change the luck or the morale of a hero or an army.
#ifndef SCRIPT_ADJUST_LUCK_OR_MORALE_H
#define SCRIPT_ADJUST_LUCK_OR_MORALE_H

#include "script_stack_adjustment_action.h"
#include "stat_type.h"

class t_script_adjust_attribute : public t_script_stack_adjustment_action<unsigned char>
{
public:
	t_script_adjust_attribute(t_stat_type attribute, int sign)
		: m_attribute(attribute), m_sign(sign)
	{
	}

	virtual bool read_from_map(std::streambuf& stream, int version);

protected:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;
	virtual void make_adjustment(t_creature_stack*                                 stack,
	                             t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void make_adjustment(t_creature_array*                                 army,
	                             t_counted_ptr<t_script_action_execution_context>& execution) const;

private:
	t_stat_type m_attribute;
	int         m_sign;
}; // SIZE(t_script_adjust_attribute, 0x18)

class t_script_decrease_luck : public t_script_adjust_attribute
{
public:
	t_script_decrease_luck()
		: t_script_adjust_attribute(k_stat_luck, -1)
	{
	}
}; // SIZE(t_script_decrease_luck, 0x18)

class t_script_increase_luck : public t_script_adjust_attribute
{
public:
	t_script_increase_luck()
		: t_script_adjust_attribute(k_stat_luck, 1)
	{
	}
}; // SIZE(t_script_increase_luck, 0x18)

class t_script_decrease_morale : public t_script_adjust_attribute
{
public:
	t_script_decrease_morale()
		: t_script_adjust_attribute(k_stat_morale, -1)
	{
	}
}; // SIZE(t_script_decrease_morale, 0x18)

class t_script_increase_morale : public t_script_adjust_attribute
{
public:
	t_script_increase_morale()
		: t_script_adjust_attribute(k_stat_morale, 1)
	{
	}
}; // SIZE(t_script_increase_morale, 0x18)

template <>
class t_script_action<k_script_decrease_luck> : public t_script_action_base<k_script_decrease_luck, t_script_decrease_luck>
{
};

template <>
class t_script_action<k_script_increase_luck> : public t_script_action_base<k_script_increase_luck, t_script_increase_luck>
{
};

template <>
class t_script_action<k_script_decrease_morale> : public t_script_action_base<k_script_decrease_morale, t_script_decrease_morale>
{
};

template <>
class t_script_action<k_script_increase_morale> : public t_script_action_base<k_script_increase_morale, t_script_increase_morale>
{
};

#endif
