// The actions that run other actions or evaluate an expression.
//
// Evidence: the classes are in the type information with their bases, and their tables show which
// functions each has of its own; the copies and the comparisons are those of the base of each
// kind. The members of the bases follow script_branch_action.h and script_set_variable.h.
#ifndef EDITOR_SCRIPT_ACTION_SUBTYPES_H
#define EDITOR_SCRIPT_ACTION_SUBTYPES_H

#include <string>

#include "editor_army_troops.h"
#include "editor_script_action_subtype_base.h"
#include "editor_script_expression.h"
#include "editor_script_sequence.h"
#include "owned_ptr.h"
#include "script_target_type.h"
#include "streambuf_operators.h"
#include "string_import_export.h"

bool is_valid_variable_name(std::string const& name);

class t_editor_script_branch_action_base
{
public:
	t_editor_script_branch_action_base()
	{
	}
	t_editor_script_branch_action_base(std::auto_ptr<t_editor_script_action> true_subaction,
	                                   std::auto_ptr<t_editor_script_action> false_subaction);
	t_editor_script_branch_action_base(t_editor_script_branch_action_base const& other)
		: m_true_subaction(other.m_true_subaction->clone()), m_false_subaction(other.m_false_subaction->clone())
	{
	}

	t_editor_script_action const& get_false_subaction() const
	{
		return *m_false_subaction;
	}
	t_editor_script_action const& get_true_subaction() const
	{
		return *m_true_subaction;
	}

protected:
	void export_text(std::ostream& stream) const
	{
		m_true_subaction->export_text(stream);
		m_false_subaction->export_text(stream);
	}
	bool has_text() const
	{
		return m_true_subaction->has_text() || m_false_subaction->has_text();
	}
	void import_text(std::istream& stream)
	{
		m_true_subaction->import_text(stream);
		m_false_subaction->import_text(stream);
	}
	bool read(std::streambuf& stream, int version);
	bool write(std::streambuf& stream) const
	{
		return m_true_subaction->write(stream) && m_false_subaction->write(stream);
	}

	t_owned_ptr<t_editor_script_action> m_true_subaction;
	t_owned_ptr<t_editor_script_action> m_false_subaction;
}; // SIZE(t_editor_script_branch_action_base, 0x8)

inline bool operator==(t_editor_script_branch_action_base const& left, t_editor_script_branch_action_base const& right)
{
	return left.get_true_subaction().equals(right.get_true_subaction())
	    && left.get_false_subaction().equals(right.get_false_subaction());
}

class t_editor_script_set_variable_base
{
public:
	t_editor_script_set_variable_base(std::string const& variable_name)
		: m_variable_name(variable_name)
	{
	}
	t_editor_script_set_variable_base(std::streambuf& stream, int version)
	{
		if (!read_string16(stream, m_variable_name) || !is_valid_variable_name(m_variable_name))
			throw t_failed_to_read_script_action();
	}
	std::string const& get_variable_name() const
	{
		return m_variable_name;
	}

protected:
	std::string m_variable_name;
}; // SIZE(t_editor_script_set_variable_base, 0x10)

inline bool operator==(t_editor_script_set_variable_base const& left, t_editor_script_set_variable_base const& right)
{
	return left.get_variable_name() == right.get_variable_name();
}

class t_editor_script_combat;
class t_editor_script_conditional;
class t_editor_script_display_text;
class t_editor_script_question;
template <t_script_action_type t_type, class t_expression>
class t_editor_script_set_variable;

typedef t_editor_script_set_variable<k_script_set_boolean_variable, t_editor_script_boolean_expression> t_editor_script_set_boolean_variable;
typedef t_editor_script_set_variable<k_script_set_numeric_variable, t_editor_script_numeric_expression> t_editor_script_set_numeric_variable;

std::string get_description(t_editor_script_combat const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_conditional const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_display_text const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_question const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_set_boolean_variable const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_set_numeric_variable const& action,
                            t_edit_script_context_info const& context, int indent);

template <>
struct t_editor_script_action_class<k_script_combat>
{
	typedef t_editor_script_combat t_class;
};

template <>
struct t_editor_script_action_class<k_script_conditional>
{
	typedef t_editor_script_conditional t_class;
};

template <>
struct t_editor_script_action_class<k_script_display_text>
{
	typedef t_editor_script_display_text t_class;
};

template <>
struct t_editor_script_action_class<k_script_question>
{
	typedef t_editor_script_question t_class;
};

template <>
struct t_editor_script_action_class<k_script_set_boolean_variable>
{
	typedef t_editor_script_set_boolean_variable t_class;
};

template <>
struct t_editor_script_action_class<k_script_set_numeric_variable>
{
	typedef t_editor_script_set_numeric_variable t_class;
};

class t_editor_script_combat : public t_editor_script_action_subtype_base<k_script_combat>,
                               public t_editor_script_branch_action_base
{
public:
	t_editor_script_combat(t_script_army_target target, t_editor_army_troops const& opponents,
	                       std::auto_ptr<t_editor_script_action> true_subaction,
	                       std::auto_ptr<t_editor_script_action> false_subaction);
	t_editor_script_combat(std::streambuf& stream, int version);

	t_script_army_target get_target() const
	{
		return m_target;
	}
	t_editor_army_troops const& get_opponents() const
	{
		return m_opponents;
	}
	virtual void export_text(std::ostream& stream) const;
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	t_script_army_target m_target;
	t_editor_army_troops m_opponents;
}; // SIZE(t_editor_script_combat, 0x2c)

inline bool operator==(t_editor_script_combat const& left, t_editor_script_combat const& right)
{
	return left.get_target() == right.get_target() && left.get_opponents() == right.get_opponents()
	    && static_cast<t_editor_script_branch_action_base const&>(left)
	        == static_cast<t_editor_script_branch_action_base const&>(right);
}

class t_editor_script_conditional : public t_editor_script_action_subtype_base<k_script_conditional>,
                                    public t_editor_script_branch_action_base
{
public:
	t_editor_script_conditional(std::auto_ptr<t_editor_script_boolean_expression> condition,
	                            std::auto_ptr<t_editor_script_action> true_subaction,
	                            std::auto_ptr<t_editor_script_action> false_subaction);
	t_editor_script_conditional(std::streambuf& stream, int version);
	t_editor_script_conditional(t_editor_script_conditional const& other)
		: t_editor_script_action_subtype_base<k_script_conditional>(other), t_editor_script_branch_action_base(other),
		  m_condition(other.m_condition->clone())
	{
	}

	virtual void                              export_text(std::ostream& stream) const;
	t_editor_script_boolean_expression const& get_condition() const
	{
		return *m_condition;
	}
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	t_owned_ptr<t_editor_script_boolean_expression> m_condition;
}; // SIZE(t_editor_script_conditional, 0x10)

inline bool operator==(t_editor_script_conditional const& left, t_editor_script_conditional const& right)
{
	return static_cast<t_editor_script_branch_action_base const&>(left) == static_cast<t_editor_script_branch_action_base const&>(right)
	    && left.get_condition().equals(right.get_condition());
}

// The actions follow when the text was closed.
class t_editor_script_display_text : public t_editor_script_action_subtype_base<k_script_display_text>,
                                     public t_editor_script_sequence_base
{
public:
	t_editor_script_display_text(std::string const& text, t_action_vector const& actions);
	t_editor_script_display_text(std::streambuf& stream, int version)
	{
		if (!read_string16(stream, m_text) || (version >= 1 && !t_editor_script_sequence_base::read(stream, version)))
			throw t_failed_to_read_script_action();
	}

	virtual void export_text(std::ostream& stream) const;
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);
	std::string const& get_text() const
	{
		return m_text;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	std::string m_text;
}; // SIZE(t_editor_script_display_text, 0x24)

inline bool operator==(t_editor_script_display_text const& left, t_editor_script_display_text const& right)
{
	return left.get_text() == right.get_text()
	    && static_cast<t_editor_script_sequence_base const&>(left) == static_cast<t_editor_script_sequence_base const&>(right);
}

class t_editor_script_question : public t_editor_script_action_subtype_base<k_script_question>,
                                 public t_editor_script_branch_action_base
{
public:
	t_editor_script_question(std::string const& text, std::auto_ptr<t_editor_script_action> true_subaction,
	                         std::auto_ptr<t_editor_script_action> false_subaction);
	t_editor_script_question(std::streambuf& stream, int version)
	{
		if (!read_string16(stream, m_text) || !t_editor_script_branch_action_base::read(stream, version))
			throw t_failed_to_read_script_action();
	}

	virtual void export_text(std::ostream& stream) const;
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);
	std::string const& get_text() const
	{
		return m_text;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	std::string m_text;
}; // SIZE(t_editor_script_question, 0x1c)

inline bool operator==(t_editor_script_question const& left, t_editor_script_question const& right)
{
	return static_cast<t_editor_script_branch_action_base const&>(left) == static_cast<t_editor_script_branch_action_base const&>(right)
	    && left.get_text() == right.get_text();
}

template <t_script_action_type t_type, class t_expression>
class t_editor_script_set_variable : public t_editor_script_action_subtype_base<t_type>, public t_editor_script_set_variable_base
{
public:
	t_editor_script_set_variable(std::string const& variable_name, std::auto_ptr<t_expression> expression)
		: t_editor_script_set_variable_base(variable_name), m_expression(expression)
	{
	}
	t_editor_script_set_variable(std::streambuf& stream, int version)
		: t_editor_script_set_variable_base(stream, version)
	{
		m_expression = t_expression::read(stream, version);
		if (m_expression.get() == 0)
			throw t_failed_to_read_script_action();
	}
	t_editor_script_set_variable(t_editor_script_set_variable const& other)
		: t_editor_script_action_subtype_base<t_type>(other), t_editor_script_set_variable_base(other),
		  m_expression(other.m_expression->clone())
	{
	}

	virtual void export_text(std::ostream& stream) const
	{
		t_editor_script_action::export_text(stream);
		m_expression->export_text(stream);
	}
	t_expression const& get_expression() const
	{
		return *m_expression;
	}
	virtual bool has_text() const
	{
		return t_editor_script_action::has_text() || m_expression->has_text();
	}
	virtual void import_text(std::istream& stream)
	{
		try
		{
			t_editor_script_action::import_text(stream);
			m_expression->import_text(stream);
		}
		catch (t_import_text_error const&)
		{
			typedef t_typed_import_text_error<t_editor_script_action, t_import_text_error> t_base_error;

			throw t_typed_import_text_error<t_editor_script_set_variable, t_base_error>();
		}
	}

protected:
	virtual bool write_data(std::streambuf& stream) const
	{
		return write_string16(stream, m_variable_name) && m_expression->write(stream);
	}

private:
	t_owned_ptr<t_expression> m_expression;
}; // SIZE(t_editor_script_set_variable, 0x18)

template <t_script_action_type t_type, class t_expression>
inline bool operator==(t_editor_script_set_variable<t_type, t_expression> const& left,
                       t_editor_script_set_variable<t_type, t_expression> const& right)
{
	return static_cast<t_editor_script_set_variable_base const&>(left) == static_cast<t_editor_script_set_variable_base const&>(right)
	    && left.get_expression().equals(right.get_expression());
}

#endif
