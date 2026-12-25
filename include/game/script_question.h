// The action that asks the player a question and executes one action for yes and
// another one for no.
#ifndef SCRIPT_QUESTION_H
#define SCRIPT_QUESTION_H

#include <string>

#include "script_branch_action.h"
#include "script_context.h"

class t_script_question : public t_script_branch_action
{
public:
	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	std::string const& get_text() const
	{
		return m_text;
	}

protected:
	virtual bool choose_branch(t_script_context_hero const& context) const;
	virtual bool choose_branch(t_script_context_town const& context) const;
	virtual bool choose_branch(t_script_context_object const& context) const;
	virtual bool choose_branch(t_script_context_army const& context) const;
	virtual bool choose_branch(t_script_context_global const& context) const;

private:
	std::string m_text;
}; // SIZE(t_script_question, 0x20)

template <>
class t_script_action<k_script_question> : public t_script_action_base<k_script_question, t_script_question>
{
};

#endif
