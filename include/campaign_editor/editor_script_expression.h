// The expressions of a script as the editor keeps them: the numbers and the conditions.
//
// Evidence: both classes are in the type information, with the errors of their texts. The tables
// have 13 and 12 functions, in the order of those of t_editor_script_action; the tests for a binary
// operator decide which operands need parentheses in the description. The names are ours.
#ifndef EDITOR_SCRIPT_EXPRESSION_H
#define EDITOR_SCRIPT_EXPRESSION_H

#include <iosfwd>
#include <memory>
#include <string>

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
	virtual std::auto_ptr<t_editor_script_numeric_expression> clone() const = 0;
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
	static std::auto_ptr<t_editor_script_numeric_expression> read(std::streambuf& stream, int version);
	bool                                                     write(std::streambuf& stream) const;

protected:
	virtual bool write_data(std::streambuf& stream) const = 0;
}; // SIZE(t_editor_script_numeric_expression, 0x4)

class t_editor_script_boolean_expression
{
public:
	virtual ~t_editor_script_boolean_expression()
	{
	}

	virtual void                                              accept(t_editor_script_boolean_expression_visitor& visitor) = 0;
	virtual void                                              accept(t_editor_script_boolean_expression_visitor& visitor) const = 0;
	virtual std::auto_ptr<t_editor_script_boolean_expression> clone() const = 0;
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

	static std::auto_ptr<t_editor_script_boolean_expression> read(std::streambuf& stream, int version);
	bool                                                     write(std::streambuf& stream) const;

protected:
	virtual bool write_data(std::streambuf& stream) const = 0;
}; // SIZE(t_editor_script_boolean_expression, 0x4)

// Evidence: the expression editors at 0x004c1840 and 0x004c1c80 and the quest page
// compare both operands through the virtual equality test. A direct call in the
// editors changes the test of its result. The operator spelling is inferred.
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
