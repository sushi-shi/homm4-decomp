// The conditions without data of their own: always false and always true.
#ifndef EDITOR_SCRIPT_SIMPLE_BOOLEAN_EXPRESSION_H
#define EDITOR_SCRIPT_SIMPLE_BOOLEAN_EXPRESSION_H

#include "editor_script_boolean_expression_subtype_base.h"

template <t_script_boolean_expression_type t_type>
class t_editor_script_simple_boolean_expression : public t_editor_script_boolean_expression_subtype_base<t_type>
{
public:
	t_editor_script_simple_boolean_expression();
	t_editor_script_simple_boolean_expression(std::streambuf& stream, int version);

protected:
	virtual bool write_data(std::streambuf& stream) const;
}; // SIZE(t_editor_script_simple_boolean_expression, 0x4)

template <t_script_boolean_expression_type t_type>
t_editor_script_simple_boolean_expression<t_type>::t_editor_script_simple_boolean_expression()
{
}

template <t_script_boolean_expression_type t_type>
t_editor_script_simple_boolean_expression<t_type>::t_editor_script_simple_boolean_expression(std::streambuf& stream,
                                                                                             int version)
{
}

// Of either: it stands in editor_script_expression_subtypes.cpp.
std::string get_description(t_editor_script_boolean_expression const& expression);

template <t_script_boolean_expression_type t_type>
inline bool operator==(t_editor_script_simple_boolean_expression<t_type> const& left,
                       t_editor_script_simple_boolean_expression<t_type> const& right)
{
	return true;
}

template <t_script_boolean_expression_type t_type>
bool t_editor_script_simple_boolean_expression<t_type>::write_data(std::streambuf& stream) const
{
	return true;
}

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_false>
{
	typedef t_editor_script_simple_boolean_expression<k_script_boolean_false> t_class;
};

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_true>
{
	typedef t_editor_script_simple_boolean_expression<k_script_boolean_true> t_class;
};

#endif
