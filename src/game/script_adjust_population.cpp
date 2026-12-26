#include "precompiled.h"

#include "script_adjust_population.h"

#include "streambuf_operators.h"
#include "town.h"
#include "va.h"

// Retail bug: a decrease loses its sign in a saved game. After loading, -5 is 65531.
VA(0x0081f680, 0x9b)
bool t_script_adjust_population::read(std::streambuf& stream, int version)
{
	if (!t_abstract_script_action::read(stream, version))
		return false;
	m_dwelling_number = get<unsigned char>(stream);
	m_adjustment = get<unsigned short>(stream);
	return true;
}

// The number behind the last dwelling passes too. adjust_population() then does nothing.
VA(0x0081f720, 0x9a)
bool t_script_adjust_population::read_from_map(std::streambuf& stream, int version)
{
	m_dwelling_number = get<unsigned char>(stream);
	if (m_dwelling_number < 0 || m_dwelling_number > k_dwelling_count)
		return false;
	m_adjustment = get<unsigned short>(stream) * m_sign;
	return true;
}

VA(0x0081f7c0, 0x8c)
bool t_script_adjust_population::write(std::streambuf& stream) const
{
	if (!t_abstract_script_action::write(stream))
		return false;
	put<unsigned char>(stream, m_dwelling_number);
	put<unsigned short>(stream, m_adjustment);
	return true;
}

void t_script_adjust_population::execute(t_script_context_hero const& context,
                                         t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(false);
}

VA(0x0081f850, 0x1d)
void t_script_adjust_population::execute(t_script_context_town const& context,
                                         t_counted_ptr<t_script_action_execution_context>& execution) const
{
	if (context.town == 0)
	{
		assert(false);
		return;
	}
	context.town->adjust_population(get_dwelling_number(), get_adjustment());
}

void t_script_adjust_population::execute(t_script_context_object const& context,
                                         t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(false);
}

void t_script_adjust_population::execute(t_script_context_army const& context,
                                         t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(false);
}

void t_script_adjust_population::execute(t_script_context_global const& context,
                                         t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(false);
}
