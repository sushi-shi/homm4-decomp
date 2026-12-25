// The action that shows a text in a dialog, with the icons of its subactions below it.
#ifndef SCRIPT_DISPLAY_TEXT_H
#define SCRIPT_DISPLAY_TEXT_H

#include <string>

#include "script_sequence.h"

class t_basic_dialog;

class t_script_display_text : public t_script_sequence
{
public:
	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

protected:
	virtual void execute(t_script_context_hero const&                      context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void execute(t_script_context_town const&                      context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void execute(t_script_context_object const&                    context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void execute(t_script_context_army const&                      context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void execute(t_script_context_global const&                    context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const;

private:
	void execute_dialog(t_basic_dialog* dialog) const;

	std::string m_text;
}; // SIZE(t_script_display_text, 0x28)

template <>
class t_script_action<k_script_display_text> : public t_script_action_base<k_script_display_text, t_script_display_text>
{
};

#endif
