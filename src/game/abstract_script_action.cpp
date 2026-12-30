#include "precompiled.h"

#include "abstract_script_action.h"

#include "streambuf_operators.h"

#include <algorithm>
#include <assert.h>

bool t_abstract_script_action::m_removal_flag;

namespace
{

t_abstract_script_action::t_factory const* g_factory_ptr_table[k_script_action_type_count];

}

t_counted_ptr<t_abstract_script_action> t_abstract_script_action::reconstruct_from_map(std::streambuf& stream)
{
	i32 version = get<u16>(stream);

	return reconstruct_from_map(stream, version);
}

// Retail bug: an unknown keyword gives a null pointer, and the call of read_from_map crashes.
t_counted_ptr<t_abstract_script_action> t_abstract_script_action::reconstruct_from_map(std::streambuf& stream,
                                                                                       i32             version)
{
	t_counted_ptr<t_abstract_script_action> result = construct(stream);

#if HOMM4_FIX_BUGS
	if (!result)
		return 0;
#endif
	if (!result->read_from_map(stream, version))
		return NULL;
	return result;
}

t_counted_ptr<t_abstract_script_action> t_abstract_script_action::reconstruct(std::streambuf& stream, i32 version)
{
	t_counted_ptr<t_abstract_script_action> result = construct(stream);

	if (!result || !result->read(stream, version))
		return NULL;
	return result;
}

t_counted_ptr<t_abstract_script_action> t_abstract_script_action::construct(std::streambuf& stream)
{
	std::string keyword;

	if (!read_string16(stream, keyword))
		return NULL;

	t_script_action_type type = get_script_action_type(keyword);

	if (type < 0 || type >= k_script_action_type_count)
		return NULL;
	// Every type must have entered its factory by now.
	assert(std::find(g_factory_ptr_table, g_factory_ptr_table + k_script_action_type_count,
                  static_cast<t_factory const*>(NULL))
        == g_factory_ptr_table + k_script_action_type_count);
	return g_factory_ptr_table[type]->create();
}

bool t_abstract_script_action::read(std::streambuf& stream, i32 version)
{
	return true;
}

bool t_abstract_script_action::write(std::streambuf& stream) const
{
	return write_string16(stream, get_keyword(get_type()));
}

void t_abstract_script_action::flag_for_removal()
{
	m_removal_flag = true;
}

void t_abstract_script_action::clear_removal()
{
	m_removal_flag = false;
}

bool t_abstract_script_action::pending_removal()
{
	return m_removal_flag;
}

i32 t_abstract_script_action::get_version()
{
	return k_current_script_version;
}

void t_abstract_script_action::execute(t_script_context_hero const& context) const
{
	t_counted_ptr<t_script_action_execution_context> execution;

	execute(context, execution);
	finish_execute(execution);
}

void t_abstract_script_action::execute(t_script_context_town const& context) const
{
	t_counted_ptr<t_script_action_execution_context> execution;

	execute(context, execution);
	finish_execute(execution);
}

void t_abstract_script_action::execute(t_script_context_object const& context) const
{
	t_counted_ptr<t_script_action_execution_context> execution;

	execute(context, execution);
	finish_execute(execution);
}

void t_abstract_script_action::execute(t_script_context_army const& context) const
{
	t_counted_ptr<t_script_action_execution_context> execution;

	execute(context, execution);
	finish_execute(execution);
}

void t_abstract_script_action::execute(t_script_context_global const& context) const
{
	t_counted_ptr<t_script_action_execution_context> execution;

	execute(context, execution);
	finish_execute(execution);
}

void t_abstract_script_action::add_icons(t_basic_dialog*                                  dialog,
                                         t_counted_ptr<t_script_action_execution_context> execution) const
{
}

void t_abstract_script_action::finish_execute(t_counted_ptr<t_script_action_execution_context> execution) const
{
}

void t_abstract_script_action::add_icons(t_abstract_script_action const& action, t_basic_dialog* dialog,
                                         t_counted_ptr<t_script_action_execution_context> execution)
{
	action.add_icons(dialog, execution);
}

void t_abstract_script_action::execute(t_abstract_script_action const& action, t_script_context_hero const& context,
                                       t_counted_ptr<t_script_action_execution_context>& execution)
{
	action.execute(context, execution);
}

void t_abstract_script_action::execute(t_abstract_script_action const& action, t_script_context_town const& context,
                                       t_counted_ptr<t_script_action_execution_context>& execution)
{
	action.execute(context, execution);
}

void t_abstract_script_action::execute(t_abstract_script_action const& action, t_script_context_object const& context,
                                       t_counted_ptr<t_script_action_execution_context>& execution)
{
	action.execute(context, execution);
}

void t_abstract_script_action::execute(t_abstract_script_action const& action, t_script_context_army const& context,
                                       t_counted_ptr<t_script_action_execution_context>& execution)
{
	action.execute(context, execution);
}

void t_abstract_script_action::execute(t_abstract_script_action const& action, t_script_context_global const& context,
                                       t_counted_ptr<t_script_action_execution_context>& execution)
{
	action.execute(context, execution);
}

void t_abstract_script_action::finish_execute(t_abstract_script_action const&                  action,
                                              t_counted_ptr<t_script_action_execution_context> execution)
{
	action.finish_execute(execution);
}

t_abstract_script_action::t_factory::t_factory(t_script_action_type type)
{
	assert(type >= 0 && type < k_script_action_type_count);
	assert(g_factory_ptr_table[type] == NULL);
	g_factory_ptr_table[type] = this;
}
