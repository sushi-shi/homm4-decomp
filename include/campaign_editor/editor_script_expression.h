// The expressions of a script as the editor keeps them: the numbers and the conditions.
#ifndef EDITOR_SCRIPT_EXPRESSION_H
#define EDITOR_SCRIPT_EXPRESSION_H

#include <iosfwd>
#include <memory>
#include <string>

#include "fixed_ints.h"
#include "script_expression_type.h"

class t_editor_script_boolean_expression_visitor;
class t_editor_script_numeric_expression_visitor;

class t_editor_script_numeric_expression
{
public:
	virtual ~t_editor_script_numeric_expression()
	{
	}

	virtual void                                              accept(t_editor_script_numeric_expression_visitor& visitor) = 0;
	virtual void                                              accept(t_editor_script_numeric_expression_visitor& visitor) const = 0;
	virtual std::unique_ptr<t_editor_script_numeric_expression> clone() const = 0;
	virtual bool                                              equals(t_editor_script_numeric_expression const& other) const = 0;
	virtual void                                              export_text(std::ostream& stream) const;
	virtual std::string                                       get_description() const = 0;
	virtual t_script_numeric_expression_type                  get_type() const = 0;
	virtual bool                                              has_text() const;
	virtual bool                                              is_additive() const
	{
		return false;
	}
	virtual bool                                              is_multiplicative() const
	{
		return false;
	}
	virtual void                                              import_text(std::istream& stream);

	// The keyword of an expression in front of what belongs to it. Both stand in
	// editor_script_expression_factory.cpp.
	static std::unique_ptr<t_editor_script_numeric_expression> read(std::streambuf& stream, i32 version);
	bool                                                     write(std::streambuf& stream) const;

protected:
	virtual bool write_data(std::streambuf& stream) const = 0;
};

class t_editor_script_boolean_expression
{
public:
	virtual ~t_editor_script_boolean_expression()
	{
	}

	virtual void                                              accept(t_editor_script_boolean_expression_visitor& visitor) = 0;
	virtual void                                              accept(t_editor_script_boolean_expression_visitor& visitor) const = 0;
	virtual std::unique_ptr<t_editor_script_boolean_expression> clone() const = 0;
	virtual bool                                              equals(t_editor_script_boolean_expression const& other) const = 0;
	virtual void                                              export_text(std::ostream& stream) const;
	virtual std::string                                       get_description() const = 0;
	virtual t_script_boolean_expression_type                  get_type() const = 0;
	virtual bool                                              has_text() const;
	virtual void                                              import_text(std::istream& stream);
	virtual bool                                              is_binary_logical() const
	{
		return false;
	}

	static std::unique_ptr<t_editor_script_boolean_expression> read(std::streambuf& stream, i32 version);
	bool                                                     write(std::streambuf& stream) const;

protected:
	virtual bool write_data(std::streambuf& stream) const = 0;
};

inline bool operator==(t_editor_script_numeric_expression const& left, t_editor_script_numeric_expression const& right)
{
	return left.equals(right);
}

inline bool operator==(t_editor_script_boolean_expression const& left, t_editor_script_boolean_expression const& right)
{
	return left.equals(right);
}

// Variable names in expressions and assignments use letters, digits and underscores.
bool is_variable_name_char(char ch);
bool is_valid_variable_name(std::string const& name);

#endif
