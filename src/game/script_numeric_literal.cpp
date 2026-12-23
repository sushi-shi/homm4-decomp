#include "precompiled.h"

#include "script_numeric_literal.h"

#include "va.h"

bool t_script_numeric_literal::read(std::streambuf& stream, int version)
{
	m_value = get<long>(stream);
	return true;
}

VA(0x00830650, 0x43)
bool t_script_numeric_literal::read_from_map(std::streambuf& stream, int version)
{
	m_value = get<long>(stream);
	return true;
}

VA(0x008306a0, 0xaa)
bool t_script_numeric_literal::write(std::streambuf& stream) const
{
	if (!t_abstract_script_numeric_expression::write(stream))
		return false;
	put<long>(stream, m_value);
	return true;
}
