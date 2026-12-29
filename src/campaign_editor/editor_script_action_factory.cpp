#include "stdafx.h"

#include "editor_script_action_factory.h"

#include "streambuf_operators.h"

namespace
{
	t_editor_script_action_factory const* g_factories[k_script_action_type_count];
}

VA(0x00598700, 0xb1)
std::auto_ptr<t_editor_script_action> t_editor_script_action::read(std::streambuf& stream, int version)
{
	std::string keyword;

	if (!read_string16(stream, keyword))
		return std::auto_ptr<t_editor_script_action>(NULL);

	t_script_action_type type = get_script_action_type(keyword);

	if (type < 0 || type >= k_script_action_type_count)
		return std::auto_ptr<t_editor_script_action>(NULL);
	return g_factories[type]->read(stream, version);
}

VA(0x005987c0, 0x7f)
bool t_editor_script_action::write(std::streambuf& stream) const
{
	return write_string16(stream, get_keyword(get_type())) && write_data(stream);
}

VA(0x00598840, 0x16)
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
