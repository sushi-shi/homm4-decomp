#include "precompiled.h"

#include "script_question.h"

#include "adventure_map.h"
#include "adventure_map_window.h"
#include "simple_dialog.h"
#include "streambuf_operators.h"

bool t_script_question::read_from_map(std::streambuf& stream, int version)
{
	return read_string16(stream, m_text) && t_script_branch_action::read_from_map(stream, version);
}

bool t_script_question::read(std::streambuf& stream, int version)
{
	if (!t_script_branch_action::read(stream, version))
		return false;
	return read_string16(stream, m_text);
}

bool t_script_question::write(std::streambuf& stream) const
{
	if (!t_script_branch_action::write(stream))
		return false;
	return write_string16(stream, m_text);
}

bool t_script_question::choose_branch(t_script_context_hero const& context) const
{
	if (context.adventure_map != NULL && context.adventure_map->get_map_window() != NULL)
		context.adventure_map->get_map_window()->halt_movement();
	return yes_no_dialog(get_text());
}

bool t_script_question::choose_branch(t_script_context_town const& context) const
{
	if (context.adventure_map != NULL && context.adventure_map->get_map_window() != NULL)
		context.adventure_map->get_map_window()->halt_movement();
	return yes_no_dialog(get_text());
}

bool t_script_question::choose_branch(t_script_context_object const& context) const
{
	if (context.adventure_map != NULL && context.adventure_map->get_map_window() != NULL)
		context.adventure_map->get_map_window()->halt_movement();
	return yes_no_dialog(get_text());
}

bool t_script_question::choose_branch(t_script_context_army const& context) const
{
	if (context.adventure_map != NULL && context.adventure_map->get_map_window() != NULL)
		context.adventure_map->get_map_window()->halt_movement();
	return yes_no_dialog(get_text());
}

bool t_script_question::choose_branch(t_script_context_global const& context) const
{
	if (context.adventure_map != NULL && context.adventure_map->get_map_window() != NULL)
		context.adventure_map->get_map_window()->halt_movement();
	return yes_no_dialog(get_text());
}
