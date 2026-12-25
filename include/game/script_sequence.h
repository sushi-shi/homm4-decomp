// The action that runs a list of others in order.
#ifndef SCRIPT_SEQUENCE_H
#define SCRIPT_SEQUENCE_H

#include <vector>

#include "abstract_script_action.h"

class t_script_sequence : public t_abstract_script_action
{
public:
	t_script_sequence()
	{
	}
	t_script_sequence(t_script_sequence const& other);

	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	t_abstract_script_action const& get_subaction(int num) const
	{
		assert(num >= 0 && num < get_subaction_count());
		return *m_subactions[num];
	}
	int get_subaction_count() const
	{
		return m_subactions.size();
	}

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
	std::vector<t_counted_ptr<t_abstract_script_action> > m_subactions;
}; // SIZE(t_script_sequence, 0x18)

template <>
class t_script_action<k_script_sequence> : public t_script_action_base<k_script_sequence, t_script_sequence>
{
};

#endif
