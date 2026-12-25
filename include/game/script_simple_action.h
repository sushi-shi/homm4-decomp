// The actions without any data.
#ifndef SCRIPT_SIMPLE_ACTION_H
#define SCRIPT_SIMPLE_ACTION_H

#include "abstract_script_action.h"
#include "script_context.h"

class t_script_simple_action : public t_abstract_script_action
{
public:
	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;
}; // SIZE(t_script_simple_action, 0x8)

class t_script_no_op : public t_script_simple_action
{
protected:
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
}; // SIZE(t_script_no_op, 0x8)

template <>
class t_script_action<k_script_no_op> : public t_script_action_base<k_script_no_op, t_script_no_op>
{
};

// This removes the event with the script.
class t_script_remove : public t_script_simple_action
{
protected:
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
}; // SIZE(t_script_remove, 0x8)

template <>
class t_script_action<k_script_remove_script> : public t_script_action_base<k_script_remove_script, t_script_remove>
{
};

// This removes the object that an army visits.
class t_script_remove_this_adv_object : public t_script_simple_action
{
protected:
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
}; // SIZE(t_script_remove_this_adv_object, 0x8)

template <>
class t_script_action<k_script_remove_this_adv_object>
	: public t_script_action_base<k_script_remove_this_adv_object, t_script_remove_this_adv_object>
{
};

#endif
