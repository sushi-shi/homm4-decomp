// The action that runs a list of others in order. Every script begins with one.
#ifndef EDITOR_SCRIPT_SEQUENCE_H
#define EDITOR_SCRIPT_SEQUENCE_H

#include <exception>
#include <vector>

#include "fixed_ints.h"
#include "editor_script_action_subtype_base.h"
#include "shared_ptr.h"

class t_editor_script_sequence;

class t_failed_to_read_script_action : public std::exception
{
};

// Also the second base of t_editor_script_display_text, whose list runs when its text was closed.
class t_editor_script_sequence_base
{
public:
	typedef std::vector<t_shared_ptr<t_editor_script_action> > t_action_vector;

	t_editor_script_sequence_base()
	{
	}
	t_editor_script_sequence_base(std::streambuf& stream, i32 version)
	{
		if (!t_editor_script_sequence_base::read(stream, version))
			throw t_failed_to_read_script_action();
	}
	t_editor_script_sequence_base(t_action_vector const& actions);
	t_editor_script_sequence_base(t_editor_script_sequence_base const& other);

	t_editor_script_action const& get_action(i32 index) const
	{
		return *m_actions[index];
	}
	i32 get_action_count() const
	{
		return m_actions.size();
	}

protected:
	void export_text(std::ostream& stream) const;
	bool has_text() const;
	void import_text(std::istream& stream);
	bool read(std::streambuf& stream, i32 version);
	bool write(std::streambuf& stream) const;

	t_action_vector m_actions;
};

bool        operator==(t_editor_script_sequence_base const& left, t_editor_script_sequence_base const& right);
std::string describe(t_editor_script_sequence const& action,
                            t_edit_script_context_info const& context, i32 indent);

template <>
struct t_editor_script_action_class<k_script_sequence>
{
	typedef t_editor_script_sequence t_class;
};

class t_editor_script_sequence : public t_editor_script_action_subtype_base<k_script_sequence>, public t_editor_script_sequence_base
{
public:
	t_editor_script_sequence()
	{
	}
	t_editor_script_sequence(t_action_vector const& actions)
		: t_editor_script_sequence_base(actions)
	{
	}
	t_editor_script_sequence(std::streambuf& stream, i32 version)
		: t_editor_script_sequence_base(stream, version)
	{
	}

	virtual void export_text(std::ostream& stream) const;
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);

protected:
	virtual bool write_data(std::streambuf& stream) const;
};

#endif
