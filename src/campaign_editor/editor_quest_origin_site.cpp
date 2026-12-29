#include "fixed_ints.h"
#include "editor_quest_origin_site.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "editor_script_action_io.h"
#include "editor_script_action_subtypes.h"
#include "editor_script_simple_boolean_expression.h"
#include "streambuf_operators.h"
#include "string_import_export.h"

namespace
{
	typedef t_typed_import_text_error<t_editor_adv_object, t_import_text_error> t_adv_object_import_error;
	typedef t_typed_import_text_error<t_editor_quest_origin_site, t_adv_object_import_error> t_quest_origin_site_import_error;
	typedef t_typed_import_text_error<t_editor_quest_site, t_quest_origin_site_import_error> t_quest_site_import_error;
	typedef t_typed_import_text_error<t_editor_seers_hut, t_quest_site_import_error> t_seers_hut_import_error;

	namespace quest_gate_details
	{
		i32 const k_map_version = 1;

		inline i32 to_base_map_format_version(i32 version)
		{
			if (version < 1)
				return 0;
			return 1;
		}
	}

	namespace quest_site_details
	{
		inline i32 to_base_map_format_version(i32 version)
		{
			if (version < 1)
				return 0;
			return 1;
		}
	}

	namespace quest_guard_details
	{
		i32 const k_map_version = 2;

		inline i32 to_base_map_format_version(i32 version)
		{
			if (version < 1)
				return 0;
			if (version < 2)
				return 1;
			return 2;
		}
	}

	namespace seers_hut_details
	{
		i32 const k_map_version = 2;

		inline i32 to_base_map_format_version(i32 version)
		{
			if (version < 1)
				return 0;
			if (version < 2)
				return 1;
			return 2;
		}
	}

	t_editor_adv_object_type_registration<t_editor_quest_gate> const k_quest_gate_registration(k_adv_object_quest_gate);
	t_editor_adv_object_type_registration<t_editor_quest_guard> const k_quest_guard_registration(k_adv_object_quest_guard);
	t_editor_adv_object_type_registration<t_editor_seers_hut> const k_seers_hut_registration(k_adv_object_seers_hut);
}

t_editor_quest_origin_site::t_data::t_data()
	: m_triggered_script(new t_editor_script_sequence),
	  m_completion_condition(new t_editor_script_simple_boolean_expression<k_script_boolean_false>)
{
}

t_editor_quest_origin_site::t_data::t_data(t_data const& other)
	: m_custom_name(other.m_custom_name), m_quest_log_entry(other.m_quest_log_entry),
	  m_proposal_message(other.m_proposal_message), m_progress_message(other.m_progress_message),
	  m_triggered_script(other.m_triggered_script->clone()), m_completion_condition(other.m_completion_condition->clone())
{
}

t_editor_quest_origin_site::t_state::t_state()
	: m_data(new t_data)
{
}

// Before version 1 a site had nothing of its own.
bool t_editor_quest_origin_site::t_state::read(std::streambuf& stream, i32 version)
{
	if (version < 1)
		return true;

	t_data& data = *m_data;

	if (!read_string16(stream, data.m_custom_name) || !read_string16(stream, data.m_quest_log_entry)
     || !read_string16(stream, data.m_proposal_message) || !read_string16(stream, data.m_progress_message))
		return false;

	t_owned_ptr<t_editor_script_action> script(read_script_action(stream));

	if (script.get() == NULL)
		return false;
	data.m_triggered_script.swap(script);

	t_owned_ptr<t_editor_script_boolean_expression> condition(read_script_boolean_expression(stream));

	if (condition.get() == NULL)
		return false;
	data.m_completion_condition.swap(condition);
	return true;
}

t_editor_quest_origin_site::t_editor_quest_origin_site(std::string const& model_name)
	: t_editor_stationary_adv_object(model_name), m_data(new t_data)
{
}

t_editor_quest_origin_site::t_editor_quest_origin_site(t_resource_cache<t_adv_object_model> const& model)
	: t_editor_stationary_adv_object(model), m_data(new t_data)
{
}

t_editor_quest_origin_site::t_editor_quest_origin_site(t_editor_quest_origin_site const& other)
	: t_editor_stationary_adv_object(other), t_editor_scriptable_object(other), m_data(new t_data(*other.m_data))
{
}

t_editor_quest_origin_site::~t_editor_quest_origin_site()
{
}

void t_editor_quest_origin_site::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

void t_editor_quest_origin_site::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

void t_editor_quest_origin_site::enumerate_script_actions(t_editor_script_action_enumeration_client& client) const
{
	client.receive(*m_data->m_triggered_script, get_script_context());
}

void t_editor_quest_origin_site::enumerate_script_expressions(t_editor_script_expression_enumeration_client& client) const
{
	client.receive(*m_data->m_completion_condition, get_script_context());
}

void t_editor_quest_origin_site::export_text(std::ostream& stream) const
{
	t_editor_stationary_adv_object::export_text(stream);

	t_data const& data = *m_data;

	if (!data.m_custom_name.empty())
		::export_text(stream, data.m_custom_name);
	if (!data.m_quest_log_entry.empty())
		::export_text(stream, data.m_quest_log_entry);
	if (!data.m_proposal_message.empty())
		::export_text(stream, data.m_proposal_message);
	if (!data.m_progress_message.empty())
		::export_text(stream, data.m_progress_message);
	data.m_triggered_script->export_text(stream);
	data.m_completion_condition->export_text(stream);
}

t_editor_script_boolean_expression const& t_editor_quest_origin_site::get_completion_condition() const
{
	return *m_data->m_completion_condition;
}

std::string const& t_editor_quest_origin_site::get_custom_name() const
{
	return m_data->m_custom_name;
}

std::string const& t_editor_quest_origin_site::get_progress_message() const
{
	return m_data->m_progress_message;
}

std::string const& t_editor_quest_origin_site::get_proposal_message() const
{
	return m_data->m_proposal_message;
}

std::string const& t_editor_quest_origin_site::get_quest_log_entry() const
{
	return m_data->m_quest_log_entry;
}

t_editor_script_action const& t_editor_quest_origin_site::get_triggered_script() const
{
	return *m_data->m_triggered_script;
}

bool t_editor_quest_origin_site::has_text() const
{
	t_data const& data = *m_data;

	return t_editor_stationary_adv_object::has_text() || !data.m_custom_name.empty() || !data.m_quest_log_entry.empty()
	    || !data.m_proposal_message.empty() || !data.m_progress_message.empty() || data.m_triggered_script->has_text()
	    || data.m_completion_condition->has_text();
}

void t_editor_quest_origin_site::import_text(std::istream& stream)
{
	try
	{
		t_editor_stationary_adv_object::import_text(stream);

		t_data& data = *m_data;

		if (!data.m_custom_name.empty())
			::import_text(stream).swap(data.m_custom_name);
		if (!data.m_quest_log_entry.empty())
			::import_text(stream).swap(data.m_quest_log_entry);
		if (!data.m_proposal_message.empty())
			::import_text(stream).swap(data.m_proposal_message);
		if (!data.m_progress_message.empty())
			::import_text(stream).swap(data.m_progress_message);
		data.m_triggered_script->import_text(stream);
		data.m_completion_condition->import_text(stream);
	}
	catch (t_import_text_error const&)
	{
		throw t_quest_origin_site_import_error();
	}
}

void t_editor_quest_origin_site::set_completion_condition(std::unique_ptr<t_editor_script_boolean_expression> condition)
{
	m_data->m_completion_condition = std::move(condition);
}

void t_editor_quest_origin_site::set_custom_name(std::string const& name)
{
	m_data->m_custom_name = name;
}

void t_editor_quest_origin_site::set_progress_message(std::string const& message)
{
	m_data->m_progress_message = message;
}

void t_editor_quest_origin_site::set_proposal_message(std::string const& message)
{
	m_data->m_proposal_message = message;
}

void t_editor_quest_origin_site::set_quest_log_entry(std::string const& entry)
{
	m_data->m_quest_log_entry = entry;
}

void t_editor_quest_origin_site::set_triggered_script(std::unique_ptr<t_editor_script_action> script)
{
	m_data->m_triggered_script = std::move(script);
}

bool t_editor_quest_origin_site::write_data(std::streambuf& stream) const
{
	t_data const& data = *m_data;

	return write_string16(stream, data.m_custom_name) && write_string16(stream, data.m_quest_log_entry)
	    && write_string16(stream, data.m_proposal_message) && write_string16(stream, data.m_progress_message)
	    && write_script_action(stream, *data.m_triggered_script)
	    && write_script_boolean_expression(stream, *data.m_completion_condition);
}

void t_editor_quest_gate::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_quest_origin_site::accept(visitor);
}

void t_editor_quest_gate::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_quest_origin_site::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_quest_gate::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_quest_gate(*this));
}

bool t_editor_quest_gate::read(std::streambuf& stream)
{
	try
	{
		i32 version = get<u16>(stream);

		if (version < 0 || version > quest_gate_details::k_map_version)
			return false;

		t_state state;

		if (!state.read(stream, quest_gate_details::to_base_map_format_version(version)))
			return false;
		m_data.swap(state.m_data);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

bool t_editor_quest_gate::write(std::streambuf& stream) const
{
	try
	{
		put<u16>(stream, quest_gate_details::k_map_version);
		if (!write_data(stream))
			return false;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

t_script_context t_editor_quest_gate::get_script_context() const
{
	return k_script_context_quest_gate;
}

t_editor_quest_site::t_state::t_state()
	: m_completion_script(new t_editor_script_sequence)
{
}

// The question came with version 1, the script with version 2.
bool t_editor_quest_site::t_state::read(std::streambuf& stream, i32 version)
{
	if (!t_base_state::read(stream, quest_site_details::to_base_map_format_version(version)))
		return false;
	if (version < 1)
		return true;
	return read_string16(stream, m_completion_question) && (version < 2 || read_completion_script(stream));
}

bool t_editor_quest_site::t_state::read_completion_script(std::streambuf& stream)
{
	t_owned_ptr<t_editor_script_action> script(read_script_action(stream));

	if (script.get() == NULL)
		return false;
	m_completion_script.swap(script);
	return true;
}

t_editor_quest_site::t_editor_quest_site(std::string const& model_name)
	: t_editor_quest_origin_site(model_name), m_completion_script(new t_editor_script_sequence)
{
}

t_editor_quest_site::t_editor_quest_site(t_resource_cache<t_adv_object_model> const& model)
	: t_editor_quest_origin_site(model), m_completion_script(new t_editor_script_sequence)
{
}

t_editor_quest_site::t_editor_quest_site(t_editor_quest_site const& other)
	: t_editor_quest_origin_site(other), m_completion_question(other.m_completion_question),
	  m_completion_script(other.m_completion_script->clone())
{
}

t_editor_quest_site::~t_editor_quest_site()
{
}

void t_editor_quest_site::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_quest_origin_site::accept(visitor);
}

void t_editor_quest_site::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_quest_origin_site::accept(visitor);
}

void t_editor_quest_site::enumerate_script_actions(t_editor_script_action_enumeration_client& client) const
{
	t_editor_quest_origin_site::enumerate_script_actions(client);
	client.receive(*m_completion_script, get_script_context());
}

void t_editor_quest_site::export_text(std::ostream& stream) const
{
	t_editor_quest_origin_site::export_text(stream);
	if (!m_completion_question.empty())
		::export_text(stream, m_completion_question);
	m_completion_script->export_text(stream);
}

bool t_editor_quest_site::has_text() const
{
	return t_editor_quest_origin_site::has_text() || !m_completion_question.empty() || m_completion_script->has_text();
}

void t_editor_quest_site::import_text(std::istream& stream)
{
	try
	{
		t_editor_quest_origin_site::import_text(stream);
		if (!m_completion_question.empty())
			::import_text(stream).swap(m_completion_question);
		m_completion_script->import_text(stream);
	}
	catch (t_import_text_error const&)
	{
		throw t_quest_site_import_error();
	}
}

void t_editor_quest_site::set_completion_script(std::unique_ptr<t_editor_script_action> script)
{
	m_completion_script = std::move(script);
}

void t_editor_quest_site::swap(t_state& state)
{
	m_data.swap(state.m_data);
	m_completion_question.swap(state.m_completion_question);
	m_completion_script.swap(state.m_completion_script);
}

bool t_editor_quest_site::write_data(std::streambuf& stream) const
{
	return t_editor_quest_origin_site::write_data(stream) && write_string16(stream, m_completion_question)
	    && write_script_action(stream, *m_completion_script);
}

void t_editor_quest_guard::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_quest_site::accept(visitor);
}

void t_editor_quest_guard::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_quest_site::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_quest_guard::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_quest_guard(*this));
}

bool t_editor_quest_guard::read(std::streambuf& stream)
{
	try
	{
		i32 version = get<u16>(stream);

		if (version < 0 || version > quest_guard_details::k_map_version)
			return false;

		t_state state;

		if (!state.read(stream, quest_guard_details::to_base_map_format_version(version)))
			return false;
		swap(state);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

bool t_editor_quest_guard::write(std::streambuf& stream) const
{
	try
	{
		put<u16>(stream, quest_guard_details::k_map_version);
		if (!write_data(stream))
			return false;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

t_script_context t_editor_quest_guard::get_script_context() const
{
	return k_script_context_quest_guard;
}

void t_editor_seers_hut::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_quest_site::accept(visitor);
}

void t_editor_seers_hut::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_quest_site::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_seers_hut::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_seers_hut(*this));
}

void t_editor_seers_hut::export_text(std::ostream& stream) const
{
	t_editor_quest_site::export_text(stream);
	if (!m_completed_message.empty())
		::export_text(stream, m_completed_message);
}

bool t_editor_seers_hut::has_text() const
{
	return t_editor_quest_site::has_text() || !m_completed_message.empty();
}

void t_editor_seers_hut::import_text(std::istream& stream)
{
	try
	{
		t_editor_quest_site::import_text(stream);
		if (!m_completed_message.empty())
			::import_text(stream).swap(m_completed_message);
	}
	catch (t_import_text_error const&)
	{
		throw t_seers_hut_import_error();
	}
}

// The message came with version 1. In that version the script of the end stands behind it.
bool t_editor_seers_hut::read(std::streambuf& stream)
{
	try
	{
		i32 version = get<u16>(stream);

		if (version < 0 || version > seers_hut_details::k_map_version)
			return false;

		t_state state;

		if (!state.read(stream, seers_hut_details::to_base_map_format_version(version)))
			return false;

		std::string completed_message;

		if (version >= 1)
		{
			if (!read_string16(stream, completed_message)
       || (version < 2 && !state.read_completion_script(stream)))
				return false;
		}
		swap(state);
		m_completed_message.swap(completed_message);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

bool t_editor_seers_hut::write(std::streambuf& stream) const
{
	try
	{
		put<u16>(stream, seers_hut_details::k_map_version);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return write_data(stream) && write_string16(stream, m_completed_message);
}

t_script_context t_editor_seers_hut::get_script_context() const
{
	return k_script_context_seers_hut;
}
