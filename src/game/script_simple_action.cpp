#include "precompiled.h"

#include "script_simple_action.h"

#include "adventure_object.h"
#include "va.h"

bool t_script_simple_action::read_from_map(std::streambuf& stream, int version)
{
	return true;
}

bool t_script_simple_action::read(std::streambuf& stream, int version)
{
	return true;
}

VA(0x00835f60, 0xd)
bool t_script_simple_action::write(std::streambuf& stream) const
{
	return t_abstract_script_action::write(stream);
}

// Evidence: the five functions are folded with the ordinary ones at 0x00536a90, so none is
// an inline function. In the debug build t_abstract_script_action had them; in the
// executable they are pure there.
void t_script_no_op::execute(t_script_context_hero const& context,
                             t_counted_ptr<t_script_action_execution_context>& execution) const
{
}

void t_script_no_op::execute(t_script_context_town const& context,
                             t_counted_ptr<t_script_action_execution_context>& execution) const
{
}

void t_script_no_op::execute(t_script_context_object const& context,
                             t_counted_ptr<t_script_action_execution_context>& execution) const
{
}

void t_script_no_op::execute(t_script_context_army const& context,
                             t_counted_ptr<t_script_action_execution_context>& execution) const
{
}

void t_script_no_op::execute(t_script_context_global const& context,
                             t_counted_ptr<t_script_action_execution_context>& execution) const
{
}

// Retail bug: the flag is one for the whole game. If the script goes on with an action that runs
// other events (a combat, a trigger, another owner), the loop over those finds it, removes the
// event that has just run there and clears it. This event stays.
VA(0x00835f70, 0x8)
void t_script_remove::execute(t_script_context_hero const& context,
                              t_counted_ptr<t_script_action_execution_context>& execution) const
{
	flag_for_removal();
}

void t_script_remove::execute(t_script_context_town const& context,
                              t_counted_ptr<t_script_action_execution_context>& execution) const
{
	flag_for_removal();
}

void t_script_remove::execute(t_script_context_object const& context,
                              t_counted_ptr<t_script_action_execution_context>& execution) const
{
	flag_for_removal();
}

void t_script_remove::execute(t_script_context_army const& context,
                              t_counted_ptr<t_script_action_execution_context>& execution) const
{
	flag_for_removal();
}

void t_script_remove::execute(t_script_context_global const& context,
                              t_counted_ptr<t_script_action_execution_context>& execution) const
{
	flag_for_removal();
}

void t_script_remove_this_adv_object::execute(t_script_context_hero const& context,
                                              t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(false);
}

void t_script_remove_this_adv_object::execute(t_script_context_town const& context,
                                              t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(false);
}

void t_script_remove_this_adv_object::execute(t_script_context_object const& context,
                                              t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(false);
}

VA(0x00835f80, 0x13)
void t_script_remove_this_adv_object::execute(t_script_context_army const& context,
                                              t_counted_ptr<t_script_action_execution_context>& execution) const
{
	if (context.object != 0)
		context.object->destroy();
}

void t_script_remove_this_adv_object::execute(t_script_context_global const& context,
                                              t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(false);
}
