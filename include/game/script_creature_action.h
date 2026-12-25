// The actions that give creatures to an army or take them away.
#ifndef SCRIPT_CREATURE_ACTION_H
#define SCRIPT_CREATURE_ACTION_H

#include "creature_type.h"
#include "script_army_action.h"

class t_script_creature_action : public t_script_army_action
{
public:
	t_script_creature_action()
		: m_creature_type(k_creature_none), m_quantity(0)
	{
	}

	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	t_creature_type get_creature_type() const
	{
		return m_creature_type;
	}
	int get_quantity() const
	{
		return m_quantity;
	}

private:
	t_creature_type m_creature_type;
	int             m_quantity;
}; // SIZE(t_script_creature_action, 0x14)

class t_script_give_creatures : public t_script_creature_action
{
protected:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;
	virtual void do_action(t_creature_array*                                 army,
	                       t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void finish_execute(t_counted_ptr<t_script_action_execution_context> execution) const;
}; // SIZE(t_script_give_creatures, 0x14)

template <>
class t_script_action<k_script_give_creatures> : public t_script_action_base<k_script_give_creatures, t_script_give_creatures>
{
};

class t_script_take_creatures : public t_script_creature_action
{
protected:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;
	virtual void do_action(t_creature_array*                                 army,
	                       t_counted_ptr<t_script_action_execution_context>& execution) const;
}; // SIZE(t_script_take_creatures, 0x14)

template <>
class t_script_action<k_script_take_creatures> : public t_script_action_base<k_script_take_creatures, t_script_take_creatures>
{
};

#endif
