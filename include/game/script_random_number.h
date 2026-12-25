// A random number between two limits, which are possible results too.
#ifndef SCRIPT_RANDOM_NUMBER_H
#define SCRIPT_RANDOM_NUMBER_H

#include "abstract_script_expression.h"

class t_script_random_number : public t_abstract_script_numeric_expression
{
public:
	t_script_random_number()
		: m_min_value(0), m_max_value(0)
	{
	}

	virtual int  evaluate(t_expression_context_global const& context) const;
	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	int get_min_value() const
	{
		return m_min_value;
	}
	int get_max_value() const
	{
		return m_max_value;
	}

private:
	bool read_values(std::streambuf& stream);

	int m_min_value;
	int m_max_value;
}; // SIZE(t_script_random_number, 0x10)

template <>
class t_script_numeric_expression<k_expression_random_number>
	: public t_script_numeric_expression_base<k_expression_random_number, t_script_random_number>
{
};

#endif
