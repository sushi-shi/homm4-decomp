#include "precompiled.h"

#include "editor_script_action_factory.h"

#include "streambuf_operators.h"

namespace
{
	t_editor_script_action_factory const* g_factories[k_script_action_type_count];
}

std::unique_ptr<t_editor_script_action> t_editor_script_action::read(std::streambuf& stream, i32 version)
{
	std::string keyword;

	if (!read_string16(stream, keyword))
		return std::unique_ptr<t_editor_script_action>();

	t_script_action_type type = get_script_action_type(keyword);

	if (type < 0 || type >= k_script_action_type_count)
		return std::unique_ptr<t_editor_script_action>();
	return g_factories[type]->read(stream, version);
}

bool t_editor_script_action::write(std::streambuf& stream) const
{
	return write_string16(stream, get_keyword(get_type())) && write_data(stream);
}

t_editor_script_action_factory::t_editor_script_action_factory(t_script_action_type type)
{
	g_factories[type] = this;
}

void t_editor_script_action::export_text(std::ostream& stream) const
{
}

bool t_editor_script_action::has_text() const
{
	return false;
}

void t_editor_script_action::import_text(std::istream& stream)
{
}
