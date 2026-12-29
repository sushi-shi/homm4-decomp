#include "stdafx.h"

#include "editor_script_expression_factory.h"

#include "streambuf_operators.h"

namespace
{
	t_editor_script_numeric_expression_factory const* g_numeric_factories[k_script_numeric_expression_type_count];
	t_editor_script_boolean_expression_factory const* g_boolean_factories[k_script_boolean_expression_type_count];
}

VA(0x005a7e70, 0xb1)
std::auto_ptr<t_editor_script_numeric_expression> t_editor_script_numeric_expression::read(std::streambuf& stream, int version)
{
	std::string keyword;

	if (!read_string16(stream, keyword))
		return std::auto_ptr<t_editor_script_numeric_expression>(NULL);

	t_script_numeric_expression_type type = get_script_numeric_expression_type(keyword);

	if (type < 0 || type >= k_script_numeric_expression_type_count)
		return std::auto_ptr<t_editor_script_numeric_expression>(NULL);
	return g_numeric_factories[type]->read(stream, version);
}

VA(0x005a7f30, 0x7f)
bool t_editor_script_numeric_expression::write(std::streambuf& stream) const
{
	return write_string16(stream, get_keyword(get_type())) && write_data(stream);
}

VA(0x005a7fb0, 0x16)
t_editor_script_numeric_expression_factory::t_editor_script_numeric_expression_factory(t_script_numeric_expression_type type)
{
	g_numeric_factories[type] = this;
}

VA(0x005a7fd0, 0xb1)
std::auto_ptr<t_editor_script_boolean_expression> t_editor_script_boolean_expression::read(std::streambuf& stream, int version)
{
	std::string keyword;

	if (!read_string16(stream, keyword))
		return std::auto_ptr<t_editor_script_boolean_expression>(NULL);

	t_script_boolean_expression_type type = get_script_boolean_expression_type(keyword);

	if (type < 0 || type >= k_script_boolean_expression_type_count)
		return std::auto_ptr<t_editor_script_boolean_expression>(NULL);
	return g_boolean_factories[type]->read(stream, version);
}

VA(0x005a8090, 0x7f)
bool t_editor_script_boolean_expression::write(std::streambuf& stream) const
{
	return write_string16(stream, get_keyword(get_type())) && write_data(stream);
}

VA(0x005a8110, 0x16)
t_editor_script_boolean_expression_factory::t_editor_script_boolean_expression_factory(t_script_boolean_expression_type type)
{
	g_boolean_factories[type] = this;
}

void t_editor_script_numeric_expression::export_text(std::ostream& stream) const
{
}

bool t_editor_script_numeric_expression::has_text() const
{
	return false;
}

bool t_editor_script_numeric_expression::is_additive() const
{
	return false;
}

bool t_editor_script_numeric_expression::is_multiplicative() const
{
	return false;
}

void t_editor_script_numeric_expression::import_text(std::istream& stream)
{
}

void t_editor_script_boolean_expression::export_text(std::ostream& stream) const
{
}

bool t_editor_script_boolean_expression::has_text() const
{
	return false;
}

void t_editor_script_boolean_expression::import_text(std::istream& stream)
{
}

bool t_editor_script_boolean_expression::is_binary_logical() const
{
	return false;
}
