#include "precompiled.h"

#include "script_sequence.h"

#include "adventure_map.h"
#include "script_context.h"
#include "streambuf_operators.h"
#include "va.h"

VA(0x00833a60, 0x179)
t_script_sequence::t_script_sequence(t_script_sequence const& other)
	: t_abstract_script_action(other)
{
	int count = other.m_subactions.size();
	int i;

	m_subactions.reserve(count);
	for (i = 0; i < count; i++)
		m_subactions.push_back(other.m_subactions[i]->clone());
}

VA(0x00833be0, 0x1e6)
bool t_script_sequence::read_from_map(std::streambuf& stream, int version)
{
	int                                                   count = get<unsigned short>(stream);
	std::vector<t_counted_ptr<t_abstract_script_action> > subactions;

	subactions.reserve(count);
	while (count > 0)
	{
		subactions.push_back(reconstruct_from_map(stream, version));
		if (subactions.back().get() == 0)
			return false;
		count--;
	}
	m_subactions.swap(subactions);
	return true;
}

VA(0x00833dd0, 0x1e6)
bool t_script_sequence::read(std::streambuf& stream, int version)
{
	int                                                   count = get<unsigned short>(stream);
	std::vector<t_counted_ptr<t_abstract_script_action> > subactions;

	subactions.reserve(count);
	while (count > 0)
	{
		subactions.push_back(reconstruct(stream, version));
		if (subactions.back().get() == 0)
			return false;
		count--;
	}
	m_subactions.swap(subactions);
	return true;
}

VA(0x00833fc0, 0x8d)
bool t_script_sequence::write(std::streambuf& stream) const
{
	if (!t_abstract_script_action::write(stream))
		return false;

	int count = m_subactions.size();
	int i;

	put<unsigned short>(stream, count);
	for (i = 0; i < count; i++)
	{
		if (!m_subactions[i]->write(stream))
			return false;
	}
	return true;
}

VA(0x00834050, 0x136)
void t_script_sequence::execute(t_script_context_hero const&                      context,
                                t_counted_ptr<t_script_action_execution_context>& execution) const
{
	int i = 0;
	int count = get_subaction_count();

	for (i = 0; i < count; i++)
	{
		t_counted_ptr<t_script_action_execution_context> subexecution;
		t_abstract_script_action const&                  subaction = get_subaction(i);

		t_abstract_script_action::execute(subaction, context, subexecution);
		if (context.adventure_map->is_game_over())
			return;
		t_abstract_script_action::finish_execute(subaction, subexecution);
		if (context.adventure_map->is_game_over())
			return;
	}
}

VA(0x00834190, 0x136)
void t_script_sequence::execute(t_script_context_town const&                      context,
                                t_counted_ptr<t_script_action_execution_context>& execution) const
{
	int count = get_subaction_count();
	int i;

	for (i = 0; i < count; i++)
	{
		t_counted_ptr<t_script_action_execution_context> subexecution;
		t_abstract_script_action const&                  subaction = get_subaction(i);

		t_abstract_script_action::execute(subaction, context, subexecution);
		if (context.adventure_map->is_game_over())
			return;
		t_abstract_script_action::finish_execute(subaction, subexecution);
		if (context.adventure_map->is_game_over())
			return;
	}
}

VA(0x008342d0, 0x134)
void t_script_sequence::execute(t_script_context_object const&                    context,
                                t_counted_ptr<t_script_action_execution_context>& execution) const
{
	int count = get_subaction_count();
	int i;

	for (i = 0; i < count; i++)
	{
		t_counted_ptr<t_script_action_execution_context> subexecution;
		t_abstract_script_action const&                  subaction = get_subaction(i);

		t_abstract_script_action::execute(subaction, context, subexecution);
		if (context.adventure_map->is_game_over())
			return;
		t_abstract_script_action::finish_execute(subaction, subexecution);
		if (context.adventure_map->is_game_over())
			return;
	}
}

VA(0x00834410, 0x136)
void t_script_sequence::execute(t_script_context_army const&                      context,
                                t_counted_ptr<t_script_action_execution_context>& execution) const
{
	int count = get_subaction_count();
	int i;

	for (i = 0; i < count; i++)
	{
		t_counted_ptr<t_script_action_execution_context> subexecution;
		t_abstract_script_action const&                  subaction = get_subaction(i);

		t_abstract_script_action::execute(subaction, context, subexecution);
		if (context.adventure_map->is_game_over())
			return;
		t_abstract_script_action::finish_execute(subaction, subexecution);
		if (context.adventure_map->is_game_over())
			return;
	}
}

VA(0x00834550, 0x134)
void t_script_sequence::execute(t_script_context_global const&                    context,
                                t_counted_ptr<t_script_action_execution_context>& execution) const
{
	int count = get_subaction_count();
	int i;

	for (i = 0; i < count; i++)
	{
		t_counted_ptr<t_script_action_execution_context> subexecution;
		t_abstract_script_action const&                  subaction = get_subaction(i);

		t_abstract_script_action::execute(subaction, context, subexecution);
		if (context.adventure_map->is_game_over())
			return;
		t_abstract_script_action::finish_execute(subaction, subexecution);
		if (context.adventure_map->is_game_over())
			return;
	}
}
