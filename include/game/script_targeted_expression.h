// An expression with a target: which hero, army or player it asks about.
#ifndef SCRIPT_TARGETED_EXPRESSION_H
#define SCRIPT_TARGETED_EXPRESSION_H

#include "fixed_ints.h"
#include "abstract_script_expression.h"
#include "script_target_type.h"
#include "streambuf_operators.h"

template <class t_expression, class t_target>
class t_script_targeted_expression : public t_expression
{
public:
	t_script_targeted_expression();

	t_target get_target() const;

	virtual bool read(std::streambuf& stream, i32 version);
	virtual bool read_from_map(std::streambuf& stream, i32 version);
	virtual bool write(std::streambuf& stream) const;

private:
	t_target m_target;
};

template <class t_expression, class t_target>
inline t_script_targeted_expression<t_expression, t_target>::t_script_targeted_expression()
	: m_target(t_target())
{
}

template <class t_expression, class t_target>
inline bool t_script_targeted_expression<t_expression, t_target>::read(std::streambuf& stream, i32 version)
{
	m_target = get<t_target>(stream);
	return true;
}

template <class t_expression, class t_target>
inline bool t_script_targeted_expression<t_expression, t_target>::read_from_map(std::streambuf& stream, i32 version)
{
	return read_script_target_from_map(stream, version, m_target);
}

template <class t_expression, class t_target>
inline bool t_script_targeted_expression<t_expression, t_target>::write(std::streambuf& stream) const
{
	if (!t_expression::write(stream))
		return false;
	put(stream, m_target);
	return true;
}

template <class t_expression, class t_target>
inline t_target t_script_targeted_expression<t_expression, t_target>::get_target() const
{
	return m_target;
}

template <class t_target>
class t_script_targeted_boolean_expression
	: public t_script_targeted_expression<t_abstract_script_boolean_expression, t_target>
{
};

template <class t_target>
class t_script_targeted_numeric_expression
	: public t_script_targeted_expression<t_abstract_script_numeric_expression, t_target>
{
};

#endif
