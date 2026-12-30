#include "precompiled.h"

#include "script_change_owner.h"

#include "adventure_map.h"
#include "army.h"
#include "creature_array.h"
#include "owned_adv_object.h"
#include "streambuf_operators.h"

VA(0x00823bd0, 0x5b)
bool t_script_change_owner::read_from_map(std::streambuf& stream, int version)
{
	m_owner_color = static_cast<t_player_color>(get<unsigned char>(stream));
	return m_owner_color >= 0 && m_owner_color < k_player_color_count;
}

VA(0x00823c30, 0x58)
bool t_script_change_owner::read(std::streambuf& stream, int version)
{
	m_owner_color = get<t_player_color>(stream);
	return m_owner_color >= 0 && m_owner_color < k_player_color_count;
}

VA(0x00823c90, 0x51)
bool t_script_change_owner::write(std::streambuf& stream) const
{
	if (!t_abstract_script_action::write(stream))
		return false;
	put(stream, m_owner_color);
	return true;
}

void t_script_change_owner::execute(t_script_context_hero const& context,
                                    t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(false);
}

VA(0x00823cf0, 0x2a)
void t_script_change_owner::execute(t_script_context_town const& context,
                                    t_counted_ptr<t_script_action_execution_context>& execution) const
{
	if (context.object != NULL)
	{
		assert(context.adventure_map != NULL);
		context.object->set_owner(context.adventure_map->get_player_number(get_owner_color()));
	}
}

VA(0x00823d20, 0x29)
void t_script_change_owner::execute(t_script_context_object const& context,
                                    t_counted_ptr<t_script_action_execution_context>& execution) const
{
	if (context.object != NULL)
	{
		assert(context.adventure_map != NULL);
		context.object->set_owner(context.adventure_map->get_player_number(get_owner_color()));
	}
}

VA(0x00823d50, 0x30)
void t_script_change_owner::execute(t_script_context_army const& context,
                                    t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(context.army != NULL);
	assert(context.adventure_map != NULL);
	context.army->get_army()->set_owner(context.adventure_map->get_player_number(get_owner_color()));
}

void t_script_change_owner::execute(t_script_context_global const& context,
                                    t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(false);
}
