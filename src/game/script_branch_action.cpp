#include "precompiled.h"

#include "script_branch_action.h"

#include "adventure_map.h"
#include "script_action_execution_context.h"
#include "script_context.h"

namespace
{
	class t_branch_execution_context : public t_script_action_execution_context
	{
	public:
		VA(0x008232f0, 0x44)
		t_branch_execution_context(bool branch, t_counted_ptr<t_script_action_execution_context> subaction_context)
			: m_branch(branch), m_subaction_context(subaction_context)
		{
		}

		bool get_branch() const
		{
			return m_branch;
		}
		VA(0x008231b0, 0x1d)
		t_counted_ptr<t_script_action_execution_context> get_subaction_context() const
		{
			return m_subaction_context;
		}

	private:
		bool                                             m_branch;
		t_counted_ptr<t_script_action_execution_context> m_subaction_context;
	}; // SIZE(t_branch_execution_context, 0x10)
}

VA(0x00822e90, 0x10d)
bool t_script_branch_action::read_from_map(std::streambuf& stream, int version)
{
	m_true_subaction_ptr = reconstruct_from_map(stream, version);
	if (m_true_subaction_ptr.get() == NULL)
		return false;
	m_false_subaction_ptr = reconstruct_from_map(stream, version);
	return m_false_subaction_ptr.get() != NULL;
}

VA(0x00822fa0, 0x10d)
bool t_script_branch_action::read(std::streambuf& stream, int version)
{
	m_true_subaction_ptr = reconstruct(stream, version);
	if (m_true_subaction_ptr.get() == NULL)
		return false;
	m_false_subaction_ptr = reconstruct(stream, version);
	return m_false_subaction_ptr.get() != NULL;
}

VA(0x008230b0, 0x37)
bool t_script_branch_action::write(std::streambuf& stream) const
{
	if (!t_abstract_script_action::write(stream))
		return false;
	if (!m_true_subaction_ptr->write(stream))
		return false;
	return m_false_subaction_ptr->write(stream);
}

VA(0x008230f0, 0xbd)
void t_script_branch_action::add_icons(t_basic_dialog*                                  dialog,
                                       t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_branch_execution_context* context = dynamic_cast<t_branch_execution_context*>(execution.get());

	if (context != NULL)
	{
		if (context->get_branch())
			t_abstract_script_action::add_icons(*m_true_subaction_ptr, dialog, context->get_subaction_context());
		else
			t_abstract_script_action::add_icons(*m_false_subaction_ptr, dialog, context->get_subaction_context());
	}
}

// Evidence: the debug build has the execute functions in the derived classes, and they call
// get_true_subaction() and get_false_subaction(). add_icons and finish_execute came later and read
// the members.
VA(0x008231d0, 0x114)
void t_script_branch_action::execute(t_script_context_hero const&                      context,
                                     t_counted_ptr<t_script_action_execution_context>& execution) const
{
	bool branch = choose_branch(context);

	if (context.adventure_map != NULL && context.adventure_map->is_game_over())
		return;

	t_counted_ptr<t_script_action_execution_context> subaction_context;

	if (branch)
		t_abstract_script_action::execute(get_true_subaction(), context, subaction_context);
	else
		t_abstract_script_action::execute(get_false_subaction(), context, subaction_context);
	execution = new t_branch_execution_context(branch, subaction_context);
}

VA(0x008233c0, 0x114)
void t_script_branch_action::execute(t_script_context_town const&                      context,
                                     t_counted_ptr<t_script_action_execution_context>& execution) const
{
	bool branch = choose_branch(context);

	if (context.adventure_map != NULL && context.adventure_map->is_game_over())
		return;

	t_counted_ptr<t_script_action_execution_context> subaction_context;

	if (branch)
		t_abstract_script_action::execute(get_true_subaction(), context, subaction_context);
	else
		t_abstract_script_action::execute(get_false_subaction(), context, subaction_context);
	execution = new t_branch_execution_context(branch, subaction_context);
}

VA(0x008234e0, 0x113)
void t_script_branch_action::execute(t_script_context_object const&                    context,
                                     t_counted_ptr<t_script_action_execution_context>& execution) const
{
	bool branch = choose_branch(context);

	if (context.adventure_map != NULL && context.adventure_map->is_game_over())
		return;

	t_counted_ptr<t_script_action_execution_context> subaction_context;

	if (branch)
		t_abstract_script_action::execute(get_true_subaction(), context, subaction_context);
	else
		t_abstract_script_action::execute(get_false_subaction(), context, subaction_context);
	execution = new t_branch_execution_context(branch, subaction_context);
}

VA(0x00823600, 0x114)
void t_script_branch_action::execute(t_script_context_army const&                      context,
                                     t_counted_ptr<t_script_action_execution_context>& execution) const
{
	bool branch = choose_branch(context);

	if (context.adventure_map != NULL && context.adventure_map->is_game_over())
		return;

	t_counted_ptr<t_script_action_execution_context> subaction_context;

	if (branch)
		t_abstract_script_action::execute(get_true_subaction(), context, subaction_context);
	else
		t_abstract_script_action::execute(get_false_subaction(), context, subaction_context);
	execution = new t_branch_execution_context(branch, subaction_context);
}

VA(0x00823720, 0x113)
void t_script_branch_action::execute(t_script_context_global const&                    context,
                                     t_counted_ptr<t_script_action_execution_context>& execution) const
{
	bool branch = choose_branch(context);

	if (context.adventure_map != NULL && context.adventure_map->is_game_over())
		return;

	t_counted_ptr<t_script_action_execution_context> subaction_context;

	if (branch)
		t_abstract_script_action::execute(get_true_subaction(), context, subaction_context);
	else
		t_abstract_script_action::execute(get_false_subaction(), context, subaction_context);
	execution = new t_branch_execution_context(branch, subaction_context);
}

VA(0x00823840, 0xb3)
void t_script_branch_action::finish_execute(t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_branch_execution_context* context = dynamic_cast<t_branch_execution_context*>(execution.get());

	if (context != NULL)
	{
		if (context->get_branch())
			t_abstract_script_action::finish_execute(*m_true_subaction_ptr, context->get_subaction_context());
		else
			t_abstract_script_action::finish_execute(*m_false_subaction_ptr, context->get_subaction_context());
	}
}
