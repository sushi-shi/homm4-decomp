#include "precompiled.h"

#include "script_display_text.h"

#include "adventure_map.h"
#include "adventure_map_window.h"
#include "basic_dialog.h"
#include "player.h"
#include "script_context.h"
#include "streambuf_operators.h"
#include "va.h"

VA(0x00826990, 0x40)
bool t_script_display_text::read_from_map(std::streambuf& stream, int version)
{
	return read_string16(stream, m_text) && (version < 1 || t_script_sequence::read_from_map(stream, version));
}

VA(0x008269d0, 0x2e)
bool t_script_display_text::read(std::streambuf& stream, int version)
{
	if (!t_script_sequence::read(stream, version))
		return false;
	return read_string16(stream, m_text);
}

VA(0x00826a00, 0x6e)
bool t_script_display_text::write(std::streambuf& stream) const
{
	if (!t_script_sequence::write(stream))
		return false;
	return write_string16(stream, m_text);
}

void t_script_display_text::execute_dialog(t_basic_dialog* dialog) const
{
	if (m_text.empty())
		return;
	dialog->set_text(m_text, k_justify_left);
	dialog->add_ok_button();
	dialog->open(false);
	dialog->run_modal(false);
}

VA(0x00826a70, 0x30c)
void t_script_display_text::execute(t_script_context_hero const& context,
                                    t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_counted_ptr<t_basic_dialog>                                  dialog = new t_basic_dialog(0);
	int                                                            count = get_subaction_count();
	std::vector<t_counted_ptr<t_script_action_execution_context> > executions;
	int                                                            i;

	executions.resize(count);
	for (i = 0; i < count; i++)
	{
		t_abstract_script_action const& subaction = get_subaction(i);

		t_abstract_script_action::execute(subaction, context, executions[i]);
		if (context.adventure_map->is_game_over())
			return;
		t_abstract_script_action::add_icons(subaction, dialog.get(), executions[i]);
	}

	t_player const& player = context.adventure_map->get_current_player();

	if (player.is_local() && !player.is_computer())
		execute_dialog(dialog.get());
	for (i = 0; i < count; i++)
	{
		t_abstract_script_action const& subaction = get_subaction(i);

		t_abstract_script_action::finish_execute(subaction, executions[i]);
		if (context.adventure_map->is_game_over())
			return;
	}
}

VA(0x00826d80, 0x30c)
void t_script_display_text::execute(t_script_context_town const& context,
                                    t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_counted_ptr<t_basic_dialog>                                  dialog = new t_basic_dialog(0);
	int                                                            count = get_subaction_count();
	std::vector<t_counted_ptr<t_script_action_execution_context> > executions;
	int                                                            i;

	executions.resize(count);
	for (i = 0; i < count; i++)
	{
		t_abstract_script_action const& subaction = get_subaction(i);

		t_abstract_script_action::execute(subaction, context, executions[i]);
		if (context.adventure_map->is_game_over())
			return;
		t_abstract_script_action::add_icons(subaction, dialog.get(), executions[i]);
	}

	t_player const& player = context.adventure_map->get_current_player();

	if (player.is_local() && !player.is_computer())
		execute_dialog(dialog.get());
	for (i = 0; i < count; i++)
	{
		t_abstract_script_action const& subaction = get_subaction(i);

		t_abstract_script_action::finish_execute(subaction, executions[i]);
		if (context.adventure_map->is_game_over())
			return;
	}
}

VA(0x00827090, 0x309)
void t_script_display_text::execute(t_script_context_object const& context,
                                    t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_counted_ptr<t_basic_dialog>                                  dialog = new t_basic_dialog(0);
	int                                                            count = get_subaction_count();
	std::vector<t_counted_ptr<t_script_action_execution_context> > executions;
	int                                                            i;

	executions.resize(count);
	for (i = 0; i < count; i++)
	{
		t_abstract_script_action const& subaction = get_subaction(i);

		t_abstract_script_action::execute(subaction, context, executions[i]);
		if (context.adventure_map->is_game_over())
			return;
		t_abstract_script_action::add_icons(subaction, dialog.get(), executions[i]);
	}

	t_player const& player = context.adventure_map->get_current_player();

	if (player.is_local() && !player.is_computer())
		execute_dialog(dialog.get());
	for (i = 0; i < count; i++)
	{
		t_abstract_script_action const& subaction = get_subaction(i);

		t_abstract_script_action::finish_execute(subaction, executions[i]);
		if (context.adventure_map->is_game_over())
			return;
	}
}

VA(0x008273a0, 0x31b)
void t_script_display_text::execute(t_script_context_army const& context,
                                    t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_counted_ptr<t_basic_dialog>                                  dialog = new t_basic_dialog(0);
	int                                                            count = get_subaction_count();
	std::vector<t_counted_ptr<t_script_action_execution_context> > executions;
	int                                                            i;

	executions.resize(count);
	for (i = 0; i < count; i++)
	{
		t_abstract_script_action const& subaction = get_subaction(i);

		t_abstract_script_action::execute(subaction, context, executions[i]);
		if (context.adventure_map->is_game_over())
			return;
		t_abstract_script_action::add_icons(subaction, dialog.get(), executions[i]);
	}
	context.adventure_map->get_map_window()->halt_movement();

	t_player const& player = context.adventure_map->get_current_player();

	if (player.is_local() && !player.is_computer())
		execute_dialog(dialog.get());
	for (i = 0; i < count; i++)
	{
		t_abstract_script_action const& subaction = get_subaction(i);

		t_abstract_script_action::finish_execute(subaction, executions[i]);
		if (context.adventure_map->is_game_over())
			return;
	}
}

VA(0x008276c0, 0x309)
void t_script_display_text::execute(t_script_context_global const& context,
                                    t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_counted_ptr<t_basic_dialog>                                  dialog = new t_basic_dialog(0);
	int                                                            count = get_subaction_count();
	std::vector<t_counted_ptr<t_script_action_execution_context> > executions;
	int                                                            i;

	executions.resize(count);
	for (i = 0; i < count; i++)
	{
		t_abstract_script_action const& subaction = get_subaction(i);

		t_abstract_script_action::execute(subaction, context, executions[i]);
		if (context.adventure_map->is_game_over())
			return;
		t_abstract_script_action::add_icons(subaction, dialog.get(), executions[i]);
	}

	t_player const& player = context.adventure_map->get_current_player();

	if (player.is_local() && !player.is_computer())
		execute_dialog(dialog.get());
	for (i = 0; i < count; i++)
	{
		t_abstract_script_action const& subaction = get_subaction(i);

		t_abstract_script_action::finish_execute(subaction, executions[i]);
		if (context.adventure_map->is_game_over())
			return;
	}
}
