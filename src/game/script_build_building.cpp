#include "precompiled.h"

#include "script_build_building.h"

#include "owned_adv_object.h"
#include "streambuf_operators.h"
#include "va.h"

VA(0x00823980, 0x5e)
bool t_script_build_building::read(std::streambuf& stream, int version)
{
	if (!t_abstract_script_action::read(stream, version))
		return false;
	m_building = get<t_town_building>(stream);
	return true;
}

VA(0x008239e0, 0x5b)
bool t_script_build_building::read_from_map(std::streambuf& stream, int version)
{
	m_building = static_cast<t_town_building>(get<unsigned char>(stream));
	return m_building >= 0 && m_building < k_town_building_count;
}

bool t_script_build_building::write(std::streambuf& stream) const
{
	if (!t_abstract_script_action::write(stream))
		return false;
	put(stream, m_building);
	return true;
}

void t_script_build_building::execute(t_script_context_hero const& context,
                                      t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(false);
}

// Retail bug: nobody asks whether the building stands already. If it does, the creatures that wait
// in a dwelling are replaced by those of a new one, half of a week's growth, and heroes who have
// been to the academy, the grove, the arena or the training grounds can go there once more.
//
// Evidence: t_town::create_building has the asserts of the debug build for the last two.
VA(0x00823a40, 0x37)
void t_script_build_building::execute(t_script_context_town const& context,
                                      t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_town* town = context.object != 0 ? context.object->get_town() : context.town;

	if (town == 0)
	{
		assert(false);
		return;
	}
	town->create_building(get_building());
}

void t_script_build_building::execute(t_script_context_object const& context,
                                      t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(false);
}

void t_script_build_building::execute(t_script_context_army const& context,
                                      t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(false);
}

void t_script_build_building::execute(t_script_context_global const& context,
                                      t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(false);
}
