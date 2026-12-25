// A number that stands in the script itself.
#ifndef SCRIPT_NUMERIC_LITERAL_H
#define SCRIPT_NUMERIC_LITERAL_H

#include "abstract_script_expression.h"

class t_script_numeric_literal : public t_abstract_script_numeric_expression
{
public:
	t_script_numeric_literal()
		: m_value(0)
	{
	}

	virtual int  evaluate(t_expression_context_global const& context) const;
	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	int get_value() const
	{
		return m_value;
	}

private:
	int m_value;
}; // SIZE(t_script_numeric_literal, 0xc)

inline int t_script_numeric_literal::evaluate(t_expression_context_global const& context) const
{
	return get_value();
}

template <>
class t_script_numeric_expression<k_expression_numeric_literal>
	: public t_script_numeric_expression_base<k_expression_numeric_literal, t_script_numeric_literal>
{
};

#endif
