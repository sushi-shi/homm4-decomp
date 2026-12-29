#include "precompiled.h"

#include "editor_script_expression_factory.h"

#include "streambuf_operators.h"

namespace
{
	t_editor_script_numeric_expression_factory const* g_numeric_factories[k_script_numeric_expression_type_count];
	t_editor_script_boolean_expression_factory const* g_boolean_factories[k_script_boolean_expression_type_count];
}

std::unique_ptr<t_editor_script_numeric_expression> t_editor_script_numeric_expression::read(std::streambuf& stream, i32 version)
{
	std::string keyword;

	if (!read_string16(stream, keyword))
		return std::unique_ptr<t_editor_script_numeric_expression>();

	t_script_numeric_expression_type type = get_script_numeric_expression_type(keyword);

	if (type < 0 || type >= k_script_numeric_expression_type_count)
		return std::unique_ptr<t_editor_script_numeric_expression>();
	return g_numeric_factories[type]->read(stream, version);
}

bool t_editor_script_numeric_expression::write(std::streambuf& stream) const
{
	return write_string16(stream, get_keyword(get_type())) && write_data(stream);
}

t_editor_script_numeric_expression_factory::t_editor_script_numeric_expression_factory(t_script_numeric_expression_type type)
{
	g_numeric_factories[type] = this;
}

std::unique_ptr<t_editor_script_boolean_expression> t_editor_script_boolean_expression::read(std::streambuf& stream, i32 version)
{
	std::string keyword;

	if (!read_string16(stream, keyword))
		return std::unique_ptr<t_editor_script_boolean_expression>();

	t_script_boolean_expression_type type = get_script_boolean_expression_type(keyword);

	if (type < 0 || type >= k_script_boolean_expression_type_count)
		return std::unique_ptr<t_editor_script_boolean_expression>();
	return g_boolean_factories[type]->read(stream, version);
}

bool t_editor_script_boolean_expression::write(std::streambuf& stream) const
{
	return write_string16(stream, get_keyword(get_type())) && write_data(stream);
}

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
