#include "precompiled.h"

#include "abstract_script_action.h"

#include "streambuf_operators.h"

#include <algorithm>
#include <assert.h>

DATA_AT(0x00a8d9a0)
bool t_abstract_script_action::m_removal_flag;

namespace
{

DATA_AT(0x00a8d8c8)
t_abstract_script_action::t_factory const* g_factory_ptr_table[k_script_action_type_count];

}

VA(0x00410930, 0x62)
t_counted_ptr<t_abstract_script_action> t_abstract_script_action::reconstruct_from_map(std::streambuf& stream)
{
	int version = get<unsigned short>(stream);

	return reconstruct_from_map(stream, version);
}

// Retail bug: an unknown keyword gives a null pointer, and the call of read_from_map crashes.
VA(0x004109a0, 0xe2)
t_counted_ptr<t_abstract_script_action> t_abstract_script_action::reconstruct_from_map(std::streambuf& stream,
                                                                                       int             version)
{
	t_counted_ptr<t_abstract_script_action> result = construct(stream);

	if (!result->read_from_map(stream, version))
		return NULL;
	return result;
}

VA(0x00410a90, 0xe5)
t_counted_ptr<t_abstract_script_action> t_abstract_script_action::reconstruct(std::streambuf& stream, int version)
{
	t_counted_ptr<t_abstract_script_action> result = construct(stream);

	if (!result || !result->read(stream, version))
		return NULL;
	return result;
}

VA(0x00410b80, 0xc4)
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

VA(0x00410c50, 0x5)
bool t_abstract_script_action::read(std::streambuf& stream, int version)
{
	return true;
}

VA(0x00410c60, 0x70)
bool t_abstract_script_action::write(std::streambuf& stream) const
{
	return write_string16(stream, get_keyword(get_type()));
}

VA(0x00410cd0, 0x8)
void t_abstract_script_action::flag_for_removal()
{
	m_removal_flag = true;
}

VA(0x00410ce0, 0x8)
void t_abstract_script_action::clear_removal()
{
	m_removal_flag = false;
}

VA(0x00410cf0, 0x6)
bool t_abstract_script_action::pending_removal()
{
	return m_removal_flag;
}

VA(0x00410d00, 0x6)
int t_abstract_script_action::get_version()
{
	return k_current_script_version;
}

VA(0x00410d10, 0x92)
void t_abstract_script_action::execute(t_script_context_hero const& context) const
{
	t_counted_ptr<t_script_action_execution_context> execution;

	execute(context, execution);
	finish_execute(execution);
}

VA(0x00410db0, 0x92)
void t_abstract_script_action::execute(t_script_context_town const& context) const
{
	t_counted_ptr<t_script_action_execution_context> execution;

	execute(context, execution);
	finish_execute(execution);
}

VA(0x00410e50, 0x92)
void t_abstract_script_action::execute(t_script_context_object const& context) const
{
	t_counted_ptr<t_script_action_execution_context> execution;

	execute(context, execution);
	finish_execute(execution);
}

VA(0x00410ef0, 0x92)
void t_abstract_script_action::execute(t_script_context_army const& context) const
{
	t_counted_ptr<t_script_action_execution_context> execution;

	execute(context, execution);
	finish_execute(execution);
}

VA(0x00410f90, 0x92)
void t_abstract_script_action::execute(t_script_context_global const& context) const
{
	t_counted_ptr<t_script_action_execution_context> execution;

	execute(context, execution);
	finish_execute(execution);
}

VA(0x00411030, 0x1a)
void t_abstract_script_action::add_icons(t_basic_dialog*                                  dialog,
                                         t_counted_ptr<t_script_action_execution_context> execution) const
{
}

VA(0x00411050, 0x1a)
void t_abstract_script_action::finish_execute(t_counted_ptr<t_script_action_execution_context> execution) const
{
}

VA(0x00411070, 0x6e)
void t_abstract_script_action::add_icons(t_abstract_script_action const& action, t_basic_dialog* dialog,
                                         t_counted_ptr<t_script_action_execution_context> execution)
{
	action.add_icons(dialog, execution);
}

VA(0x004110e0, 0x14)
void t_abstract_script_action::execute(t_abstract_script_action const& action, t_script_context_hero const& context,
                                       t_counted_ptr<t_script_action_execution_context>& execution)
{
	action.execute(context, execution);
}

VA(0x00411100, 0x14)
void t_abstract_script_action::execute(t_abstract_script_action const& action, t_script_context_town const& context,
                                       t_counted_ptr<t_script_action_execution_context>& execution)
{
	action.execute(context, execution);
}

VA(0x00411120, 0x14)
void t_abstract_script_action::execute(t_abstract_script_action const& action, t_script_context_object const& context,
                                       t_counted_ptr<t_script_action_execution_context>& execution)
{
	action.execute(context, execution);
}

VA(0x00411140, 0x14)
void t_abstract_script_action::execute(t_abstract_script_action const& action, t_script_context_army const& context,
                                       t_counted_ptr<t_script_action_execution_context>& execution)
{
	action.execute(context, execution);
}

VA(0x00411160, 0x14)
void t_abstract_script_action::execute(t_abstract_script_action const& action, t_script_context_global const& context,
                                       t_counted_ptr<t_script_action_execution_context>& execution)
{
	action.execute(context, execution);
}

VA(0x00411180, 0x69)
void t_abstract_script_action::finish_execute(t_abstract_script_action const&                  action,
                                              t_counted_ptr<t_script_action_execution_context> execution)
{
	action.finish_execute(execution);
}

VA(0x004111f0, 0x16)
t_abstract_script_action::t_factory::t_factory(t_script_action_type type)
{
	assert(type >= 0 && type < k_script_action_type_count);
	assert(g_factory_ptr_table[type] == NULL);
	g_factory_ptr_table[type] = this;
}
