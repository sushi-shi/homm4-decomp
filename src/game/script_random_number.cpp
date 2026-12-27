#include "precompiled.h"

#include "script_random_number.h"

#include "random.h"

bool t_script_random_number::read_values(std::streambuf& stream)
{
	m_min_value = get<i32>(stream);
	if (m_min_value < 0)
		return false;
	m_max_value = get<i32>(stream);
	return m_max_value >= m_min_value;
}

bool t_script_random_number::read_from_map(std::streambuf& stream, i32 version)
{
	return read_values(stream);
}

bool t_script_random_number::read(std::streambuf& stream, i32 version)
{
	return read_values(stream);
}

bool t_script_random_number::write(std::streambuf& stream) const
{
	if (!t_abstract_script_numeric_expression::write(stream))
		return false;
	put<i32>(stream, m_min_value);
	put<i32>(stream, m_max_value);
	return true;
}

i32 t_script_random_number::evaluate(t_expression_context_global const& context) const
{
	return random(get_min_value(), get_max_value());
}
