#include "precompiled.h"

#include "script_random_number.h"

#include "random.h"
#include "va.h"

bool t_script_random_number::read_values(std::streambuf& stream)
{
	m_min_value = get<long>(stream);
	if (m_min_value < 0)
		return false;
	m_max_value = get<long>(stream);
	return m_max_value >= m_min_value;
}

VA(0x00832780, 0x8d)
bool t_script_random_number::read_from_map(std::streambuf& stream, int version)
{
	return read_values(stream);
}

bool t_script_random_number::read(std::streambuf& stream, int version)
{
	return read_values(stream);
}

VA(0x00832810, 0xdc)
bool t_script_random_number::write(std::streambuf& stream) const
{
	if (!t_abstract_script_numeric_expression::write(stream))
		return false;
	put<long>(stream, m_min_value);
	put<long>(stream, m_max_value);
	return true;
}

VA(0x008328f0, 0x3e)
int t_script_random_number::evaluate(t_expression_context_global const& context) const
{
	return random(get_min_value(), get_max_value());
}
