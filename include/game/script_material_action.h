// The actions that give materials to a player or take them away.
#ifndef SCRIPT_MATERIAL_ACTION_H
#define SCRIPT_MATERIAL_ACTION_H

#include "material_array.h"
#include "script_targeted_action.h"

class t_script_material_action : public t_script_targeted_action<t_script_player_target>
{
public:
	virtual bool read(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

protected:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;
	virtual void execute(t_script_context_hero const&                      context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void execute(t_script_context_town const&                      context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void execute(t_script_context_object const&                    context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void execute(t_script_context_army const&                      context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void execute(t_script_context_global const&                    context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const;

	t_material_array m_materials; // negative amounts are taken away
}; // SIZE(t_script_material_action, 0x28)

class t_script_give_material : public t_script_material_action
{
public:
	virtual bool read_from_map(std::streambuf& stream, int version);
}; // SIZE(t_script_give_material, 0x28)

template <>
class t_script_action<k_script_give_materials> : public t_script_action_base<k_script_give_materials, t_script_give_material>
{
};

class t_script_take_material : public t_script_material_action
{
public:
	virtual bool read_from_map(std::streambuf& stream, int version);
}; // SIZE(t_script_take_material, 0x28)

template <>
class t_script_action<k_script_take_materials> : public t_script_action_base<k_script_take_materials, t_script_take_material>
{
};

#endif
