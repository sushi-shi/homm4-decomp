// The actions of a script, each with what the map stores for it.
//
// Evidence: the classes are in the type information with their bases, and their tables show
// which functions each has of its own. The factories give the bounds of each amount. The
// members of the bases follow script_branch_action.h and script_set_variable.h. The order of
// the classes is that of their functions in editor_script_action_subtypes.cpp and of their
// dialogs in create_script_action.cpp, where the members of the common base stand in the order
// in which the classes are complete.
#ifndef EDITOR_SCRIPT_ACTION_SUBTYPES_H
#define EDITOR_SCRIPT_ACTION_SUBTYPES_H

#include <exception>
#include <string>
#include <vector>

#include "building_traits.h"
#include "creature_type.h"
#include "editor_army_troops.h"
#include "editor_artifact.h"
#include "editor_hero_attribute.h"
#include "editor_material_range.h"
#include "editor_script_action_subtype_base.h"
#include "editor_script_expression.h"
#include "material.h"
#include "owned_ptr.h"
#include "random_town_building_traits.h"
#include "script_target_type.h"
#include "shared_ptr.h"
#include "skill.h"
#include "spell.h"
#include "streambuf_operators.h"
#include "string_import_export.h"
#include "town_building.h"

class t_failed_to_read_script_action : public std::exception
{
public:
	virtual char const* what() const;
};

class t_editor_script_player_action_base
{
public:
	t_editor_script_player_action_base(t_script_player_target target)
		: m_target(target)
	{
	}
	~t_editor_script_player_action_base()
	{
	}
	t_editor_script_player_action_base(std::streambuf& stream, int version);

	t_script_player_target get_target() const
	{
		return m_target;
	}

protected:
	bool read(std::streambuf& stream, int version);
	bool write(std::streambuf& stream) const;

private:
	t_script_player_target m_target;
}; // SIZE(t_editor_script_player_action_base, 0x4)

template <>
struct t_editor_script_action_class<k_script_clear_loss_condition_text>
{
	typedef t_editor_script_simple_player_action<k_script_clear_loss_condition_text> t_class;
};

template <>
struct t_editor_script_action_class<k_script_clear_loss_message>
{
	typedef t_editor_script_simple_player_action<k_script_clear_loss_message> t_class;
};

template <>
struct t_editor_script_action_class<k_script_clear_victory_condition_text>
{
	typedef t_editor_script_simple_player_action<k_script_clear_victory_condition_text> t_class;
};

template <>
struct t_editor_script_action_class<k_script_clear_victory_message>
{
	typedef t_editor_script_simple_player_action<k_script_clear_victory_message> t_class;
};

template <>
struct t_editor_script_action_class<k_script_disable_std_victory_condition>
{
	typedef t_editor_script_simple_player_action<k_script_disable_std_victory_condition> t_class;
};

template <>
struct t_editor_script_action_class<k_script_enable_std_victory_condition>
{
	typedef t_editor_script_simple_player_action<k_script_enable_std_victory_condition> t_class;
};

template <>
struct t_editor_script_action_class<k_script_lose>
{
	typedef t_editor_script_simple_player_action<k_script_lose> t_class;
};

template <>
struct t_editor_script_action_class<k_script_win>
{
	typedef t_editor_script_simple_player_action<k_script_win> t_class;
};

std::string get_description(t_editor_script_simple_player_action<k_script_clear_loss_condition_text> const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_simple_player_action<k_script_clear_loss_message> const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_simple_player_action<k_script_clear_victory_condition_text> const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_simple_player_action<k_script_clear_victory_message> const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_simple_player_action<k_script_disable_std_victory_condition> const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_simple_player_action<k_script_enable_std_victory_condition> const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_simple_player_action<k_script_lose> const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_simple_player_action<k_script_win> const& action,
                            t_edit_script_context_info const& context, int indent);

template <t_script_action_type t_type>
class t_editor_script_simple_player_action : public t_editor_script_action_subtype_base<t_type>,
                                             public t_editor_script_player_action_base
{
public:
	t_editor_script_simple_player_action(t_script_player_target target);
	t_editor_script_simple_player_action(std::streambuf& stream, int version);

protected:
	virtual bool write_data(std::streambuf& stream) const;
}; // SIZE(t_editor_script_simple_player_action, 0x8)

template <t_script_action_type t_type>
t_editor_script_simple_player_action<t_type>::t_editor_script_simple_player_action(t_script_player_target target)
	: t_editor_script_player_action_base(target)
{
}

template <t_script_action_type t_type>
t_editor_script_simple_player_action<t_type>::t_editor_script_simple_player_action(std::streambuf& stream, int version)
	: t_editor_script_player_action_base(stream, version)
{
}

template <t_script_action_type t_type>
bool t_editor_script_simple_player_action<t_type>::write_data(std::streambuf& stream) const
{
	return t_editor_script_player_action_base::write(stream);
}

// Evidence: this, the player messages and the variables compare in their own type.
// Through an operator of the base, as for the sequences, VC6 forms the address of the
// base in all fourteen equals.
template <t_script_action_type t_type>
inline bool operator==(t_editor_script_simple_player_action<t_type> const& left,
                       t_editor_script_simple_player_action<t_type> const& right)
{
	return left.get_target() == right.get_target();
}

template <>
struct t_editor_script_action_class<k_script_no_op>
{
	typedef t_editor_script_simple_action<k_script_no_op> t_class;
};

template <>
struct t_editor_script_action_class<k_script_remove_script>
{
	typedef t_editor_script_simple_action<k_script_remove_script> t_class;
};

template <>
struct t_editor_script_action_class<k_script_remove_this_adv_object>
{
	typedef t_editor_script_simple_action<k_script_remove_this_adv_object> t_class;
};

std::string get_description(t_editor_script_action const& action,
                            t_edit_script_context_info const& context, int indent);

template <t_script_action_type t_type>
class t_editor_script_simple_action : public t_editor_script_action_subtype_base<t_type>
{
public:
	t_editor_script_simple_action();
	t_editor_script_simple_action(std::streambuf& stream, int version);

protected:
	virtual bool write_data(std::streambuf& stream) const;
}; // SIZE(t_editor_script_simple_action, 0x4)

template <t_script_action_type t_type>
t_editor_script_simple_action<t_type>::t_editor_script_simple_action()
{
}

template <t_script_action_type t_type>
t_editor_script_simple_action<t_type>::t_editor_script_simple_action(std::streambuf& stream, int version)
{
}

template <t_script_action_type t_type>
bool t_editor_script_simple_action<t_type>::write_data(std::streambuf& stream) const
{
	return true;
}

template <t_script_action_type t_type>
inline bool operator==(t_editor_script_simple_action<t_type> const& left,
                       t_editor_script_simple_action<t_type> const& right)
{
	return true;
}

class t_editor_script_branch_action_base
{
public:
	t_editor_script_branch_action_base()
	{
	}
	VA(0x0059e570, 0x85)
	t_editor_script_branch_action_base(std::auto_ptr<t_editor_script_action> true_subaction,
	                                   std::auto_ptr<t_editor_script_action> false_subaction)
		: m_true_subaction_ptr(true_subaction), m_false_subaction_ptr(false_subaction)
	{
	}
	t_editor_script_branch_action_base(t_editor_script_branch_action_base const& other)
		: m_true_subaction_ptr(other.m_true_subaction_ptr->clone()), m_false_subaction_ptr(other.m_false_subaction_ptr->clone())
	{
	}

	t_editor_script_action const& get_false_subaction() const
	{
		return *m_false_subaction_ptr;
	}
	t_editor_script_action const& get_true_subaction() const
	{
		return *m_true_subaction_ptr;
	}

protected:
	void export_text(std::ostream& stream) const
	{
		m_true_subaction_ptr->export_text(stream);
		m_false_subaction_ptr->export_text(stream);
	}
	bool has_text() const
	{
		return m_true_subaction_ptr->has_text() || m_false_subaction_ptr->has_text();
	}
	void import_text(std::istream& stream)
	{
		m_true_subaction_ptr->import_text(stream);
		m_false_subaction_ptr->import_text(stream);
	}
	bool read(std::streambuf& stream, int version);
	bool write(std::streambuf& stream) const
	{
		return m_true_subaction_ptr->write(stream) && m_false_subaction_ptr->write(stream);
	}

	t_owned_ptr<t_editor_script_action> m_true_subaction_ptr;
	t_owned_ptr<t_editor_script_action> m_false_subaction_ptr;
}; // SIZE(t_editor_script_branch_action_base, 0x8)

inline bool operator==(t_editor_script_branch_action_base const& left, t_editor_script_branch_action_base const& right)
{
	return left.get_true_subaction().equals(right.get_true_subaction())
	    && left.get_false_subaction().equals(right.get_false_subaction());
}

template <>
struct t_editor_script_action_class<k_script_conditional>
{
	typedef t_editor_script_conditional t_class;
};

std::string get_description(t_editor_script_conditional const& action,
                            t_edit_script_context_info const& context, int indent);

class t_editor_script_conditional : public t_editor_script_action_subtype_base<k_script_conditional>,
                                    public t_editor_script_branch_action_base
{
public:
	t_editor_script_conditional(std::auto_ptr<t_editor_script_boolean_expression> condition,
	                            std::auto_ptr<t_editor_script_action> true_subaction,
	                            std::auto_ptr<t_editor_script_action> false_subaction);
	t_editor_script_conditional(std::streambuf& stream, int version);
	t_editor_script_conditional(t_editor_script_conditional const& other);

	virtual void                              export_text(std::ostream& stream) const;
	t_editor_script_boolean_expression const& get_condition() const
	{
		return *m_condition_ptr;
	}
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	t_owned_ptr<t_editor_script_boolean_expression> m_condition_ptr;
}; // SIZE(t_editor_script_conditional, 0x10)

inline bool operator==(t_editor_script_conditional const& left, t_editor_script_conditional const& right)
{
	return static_cast<t_editor_script_branch_action_base const&>(left) == static_cast<t_editor_script_branch_action_base const&>(right)
	    && left.get_condition().equals(right.get_condition());
}

template <>
struct t_editor_script_action_class<k_script_question>
{
	typedef t_editor_script_question t_class;
};

std::string get_description(t_editor_script_question const& action,
                            t_edit_script_context_info const& context, int indent);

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

// Also the second base of t_editor_script_display_text, whose list runs when its text was closed.
class t_editor_script_sequence_base
{
public:
	typedef std::vector<t_shared_ptr<t_editor_script_action> > t_action_vector;

	t_editor_script_sequence_base()
	{
	}
	t_editor_script_sequence_base(std::streambuf& stream, int version);
	t_editor_script_sequence_base(t_action_vector const& actions);
	t_editor_script_sequence_base(t_editor_script_sequence_base const& other);

	t_editor_script_action const& get_subaction(int index) const
	{
		return *m_subactions[index];
	}
	int get_subaction_count() const
	{
		return m_subactions.size();
	}

protected:
	void export_text(std::ostream& stream) const;
	bool has_text() const;
	void import_text(std::istream& stream);
	bool read(std::streambuf& stream, int version);
	bool write(std::streambuf& stream) const;

	t_action_vector m_subactions;
}; // SIZE(t_editor_script_sequence_base, 0x10)

bool        operator==(t_editor_script_sequence_base const& left, t_editor_script_sequence_base const& right);
std::string get_description(t_editor_script_sequence const& action,
                            t_edit_script_context_info const& context, int indent);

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
	t_editor_script_sequence(std::streambuf& stream, int version);

	virtual void export_text(std::ostream& stream) const;
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);

protected:
	virtual bool write_data(std::streambuf& stream) const;
}; // SIZE(t_editor_script_sequence, 0x14)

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

std::string get_description(t_editor_script_set_boolean_variable const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_set_numeric_variable const& action,
                            t_edit_script_context_info const& context, int indent);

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

template <t_script_action_type t_type, class t_expression>
class t_editor_script_set_variable : public t_editor_script_action_subtype_base<t_type>, public t_editor_script_set_variable_base
{
public:
	t_editor_script_set_variable(std::string const& variable_name, std::auto_ptr<t_expression> expression);
	t_editor_script_set_variable(std::streambuf& stream, int version);
	t_editor_script_set_variable(t_editor_script_set_variable const& other);

	virtual void export_text(std::ostream& stream) const;
	t_expression const& get_expression() const
	{
		return *m_expression_ptr;
	}
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	t_owned_ptr<t_expression> m_expression_ptr;
}; // SIZE(t_editor_script_set_variable, 0x18)

template <t_script_action_type t_type, class t_expression>
t_editor_script_set_variable<t_type, t_expression>::t_editor_script_set_variable(std::string const& variable_name,
                                                                                 std::auto_ptr<t_expression> expression)
	: t_editor_script_set_variable_base(variable_name), m_expression_ptr(expression)
{
}

template <t_script_action_type t_type, class t_expression>
t_editor_script_set_variable<t_type, t_expression>::t_editor_script_set_variable(std::streambuf& stream, int version)
	: t_editor_script_set_variable_base(stream, version)
{
	m_expression_ptr = t_expression::read(stream, version);
	if (m_expression_ptr.get() == NULL)
		throw t_failed_to_read_script_action();
}

template <t_script_action_type t_type, class t_expression>
t_editor_script_set_variable<t_type, t_expression>::t_editor_script_set_variable(t_editor_script_set_variable const& other)
	: t_editor_script_action_subtype_base<t_type>(other), t_editor_script_set_variable_base(other),
	  m_expression_ptr(other.m_expression_ptr->clone())
{
}

template <t_script_action_type t_type, class t_expression>
void t_editor_script_set_variable<t_type, t_expression>::export_text(std::ostream& stream) const
{
	t_editor_script_action::export_text(stream);
	m_expression_ptr->export_text(stream);
}

template <t_script_action_type t_type, class t_expression>
bool t_editor_script_set_variable<t_type, t_expression>::has_text() const
{
	return t_editor_script_action::has_text() || m_expression_ptr->has_text();
}

template <t_script_action_type t_type, class t_expression>
void t_editor_script_set_variable<t_type, t_expression>::import_text(std::istream& stream)
{
	try
	{
		t_editor_script_action::import_text(stream);
		m_expression_ptr->import_text(stream);
	}
	catch (t_import_text_error const&)
	{
		typedef t_typed_import_text_error<t_editor_script_action, t_import_text_error> t_base_error;

		throw t_typed_import_text_error<t_editor_script_set_variable, t_base_error>();
	}
}

template <t_script_action_type t_type, class t_expression>
bool t_editor_script_set_variable<t_type, t_expression>::write_data(std::streambuf& stream) const
{
	return write_string16(stream, m_variable_name) && m_expression_ptr->write(stream);
}

template <t_script_action_type t_type, class t_expression>
inline bool operator==(t_editor_script_set_variable<t_type, t_expression> const& left,
                       t_editor_script_set_variable<t_type, t_expression> const& right)
{
	return left.get_variable_name() == right.get_variable_name()
	    && left.get_expression().equals(right.get_expression());
}

class t_editor_script_set_player_message_base : public t_editor_script_player_action_base
{
public:
	t_editor_script_set_player_message_base(t_script_player_target target, std::string const& text)
		: t_editor_script_player_action_base(target), m_text(text)
	{
	}
	t_editor_script_set_player_message_base(std::streambuf& stream, int version)
		: t_editor_script_player_action_base(stream, version)
	{
		if (!read_string16(stream, m_text))
			throw t_failed_to_read_script_action();
	}

	void export_text(std::ostream& stream) const;
	bool has_text() const;
	void import_text(std::istream& stream);
	std::string const& get_text() const
	{
		return m_text;
	}

protected:
	bool write(std::streambuf& stream) const;

private:
	std::string m_text;
}; // SIZE(t_editor_script_set_player_message_base, 0x14)

template <>
struct t_editor_script_action_class<k_script_set_loss_condition_text>
{
	typedef t_editor_script_set_player_message<k_script_set_loss_condition_text> t_class;
};

template <>
struct t_editor_script_action_class<k_script_set_loss_message>
{
	typedef t_editor_script_set_player_message<k_script_set_loss_message> t_class;
};

template <>
struct t_editor_script_action_class<k_script_set_victory_condition_text>
{
	typedef t_editor_script_set_player_message<k_script_set_victory_condition_text> t_class;
};

template <>
struct t_editor_script_action_class<k_script_set_victory_message>
{
	typedef t_editor_script_set_player_message<k_script_set_victory_message> t_class;
};

std::string get_description(t_editor_script_set_player_message<k_script_set_loss_condition_text> const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_set_player_message<k_script_set_loss_message> const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_set_player_message<k_script_set_victory_condition_text> const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_set_player_message<k_script_set_victory_message> const& action,
                            t_edit_script_context_info const& context, int indent);

template <t_script_action_type t_type>
class t_editor_script_set_player_message : public t_editor_script_action_subtype_base<t_type>,
                                           public t_editor_script_set_player_message_base
{
public:
	t_editor_script_set_player_message(t_script_player_target target, std::string const& text);
	t_editor_script_set_player_message(std::streambuf& stream, int version);

	virtual void export_text(std::ostream& stream) const;
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);

protected:
	virtual bool write_data(std::streambuf& stream) const;
}; // SIZE(t_editor_script_set_player_message, 0x18)

template <t_script_action_type t_type>
t_editor_script_set_player_message<t_type>::t_editor_script_set_player_message(t_script_player_target target,
                                                                               std::string const& text)
	: t_editor_script_set_player_message_base(target, text)
{
}

template <t_script_action_type t_type>
t_editor_script_set_player_message<t_type>::t_editor_script_set_player_message(std::streambuf& stream, int version)
	: t_editor_script_set_player_message_base(stream, version)
{
}

template <t_script_action_type t_type>
void t_editor_script_set_player_message<t_type>::export_text(std::ostream& stream) const
{
	t_editor_script_action::export_text(stream);
	t_editor_script_set_player_message_base::export_text(stream);
}

template <t_script_action_type t_type>
bool t_editor_script_set_player_message<t_type>::has_text() const
{
	return t_editor_script_action::has_text() || t_editor_script_set_player_message_base::has_text();
}

template <t_script_action_type t_type>
void t_editor_script_set_player_message<t_type>::import_text(std::istream& stream)
{
	try
	{
		t_editor_script_action::import_text(stream);
		t_editor_script_set_player_message_base::import_text(stream);
	}
	catch (t_import_text_error const&)
	{
		typedef t_typed_import_text_error<t_editor_script_action, t_import_text_error> t_base_error;

		throw t_typed_import_text_error<t_editor_script_set_player_message, t_base_error>();
	}
}

template <t_script_action_type t_type>
bool t_editor_script_set_player_message<t_type>::write_data(std::streambuf& stream) const
{
	return t_editor_script_set_player_message_base::write(stream);
}

template <t_script_action_type t_type>
inline bool operator==(t_editor_script_set_player_message<t_type> const& left,
                       t_editor_script_set_player_message<t_type> const& right)
{
	return left.get_target() == right.get_target() && left.get_text() == right.get_text();
}

template <>
struct t_editor_script_action_class<k_script_display_text>
{
	typedef t_editor_script_display_text t_class;
};

std::string get_description(t_editor_script_display_text const& action,
                            t_edit_script_context_info const& context, int indent);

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

class t_editor_script_artifact_action_base
{
public:
	typedef std::vector<t_shared_ptr<t_editor_artifact> > t_artifact_vector;

	t_editor_script_artifact_action_base(t_script_stack_target target, t_artifact_vector const& artifacts);
	t_editor_script_artifact_action_base(std::streambuf& stream, int version);
	t_editor_script_artifact_action_base(t_editor_script_artifact_action_base const& other);
	~t_editor_script_artifact_action_base();

	t_script_stack_target get_target() const
	{
		return m_target;
	}
	t_artifact_vector const& get_artifacts() const
	{
		return m_artifacts;
	}
	int get_artifact_count() const
	{
		return m_artifacts.size();
	}
	t_editor_artifact const& get_artifact(int index) const
	{
		return *m_artifacts[index];
	}

protected:
	bool write(std::streambuf& stream) const;

private:
	t_script_stack_target m_target;
	t_artifact_vector     m_artifacts;
}; // SIZE(t_editor_script_artifact_action_base, 0x14)

bool operator==(t_editor_script_artifact_action_base const& left, t_editor_script_artifact_action_base const& right);

template <>
struct t_editor_script_action_class<k_script_give_artifacts>
{
	typedef t_editor_script_artifact_action<k_script_give_artifacts> t_class;
};

template <>
struct t_editor_script_action_class<k_script_take_artifacts>
{
	typedef t_editor_script_artifact_action<k_script_take_artifacts> t_class;
};

std::string get_description(t_editor_script_artifact_action<k_script_give_artifacts> const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_artifact_action<k_script_take_artifacts> const& action,
                            t_edit_script_context_info const& context, int indent);

template <t_script_action_type t_type>
class t_editor_script_artifact_action : public t_editor_script_action_subtype_base<t_type>,
                                        public t_editor_script_artifact_action_base
{
public:
	t_editor_script_artifact_action(t_script_stack_target target, t_artifact_vector const& artifacts);
	t_editor_script_artifact_action(std::streambuf& stream, int version);

protected:
	virtual bool write_data(std::streambuf& stream) const;
}; // SIZE(t_editor_script_artifact_action, 0x18)

template <t_script_action_type t_type>
t_editor_script_artifact_action<t_type>::t_editor_script_artifact_action(t_script_stack_target target,
                                                                         t_artifact_vector const& artifacts)
	: t_editor_script_artifact_action_base(target, artifacts)
{
}

template <t_script_action_type t_type>
t_editor_script_artifact_action<t_type>::t_editor_script_artifact_action(std::streambuf& stream, int version)
	: t_editor_script_artifact_action_base(stream, version)
{
}

template <t_script_action_type t_type>
bool t_editor_script_artifact_action<t_type>::write_data(std::streambuf& stream) const
{
	return t_editor_script_artifact_action_base::write(stream);
}

template <class t_target, class t_amount>
class t_editor_script_adjustment_action_base
{
public:
	t_editor_script_adjustment_action_base(t_target target, int adjustment);
	~t_editor_script_adjustment_action_base()
	{
	}
	t_editor_script_adjustment_action_base(std::streambuf& stream, int version, int minimum, int maximum);

	int get_adjustment() const
	{
		return m_adjustment;
	}
	t_target get_target() const
	{
		return m_target;
	}

protected:
	bool write(std::streambuf& stream) const;

private:
	t_target m_target;
	int      m_adjustment;
}; // SIZE(t_editor_script_adjustment_action_base, 0x8)

template <class t_target, class t_amount>
t_editor_script_adjustment_action_base<t_target, t_amount>::t_editor_script_adjustment_action_base(t_target target,
                                                                                                   int adjustment)
	: m_target(target), m_adjustment(adjustment)
{
}

template <class t_target, class t_amount>
t_editor_script_adjustment_action_base<t_target, t_amount>::t_editor_script_adjustment_action_base(std::streambuf& stream,
                                                                                                   int version, int minimum,
                                                                                                   int maximum)
{
	try
	{
		if (!read_script_target_from_map(stream, version, m_target))
			throw t_failed_to_read_script_action();
		m_adjustment = get<t_amount>(stream);
		if (m_adjustment < minimum || m_adjustment > maximum)
			throw t_failed_to_read_script_action();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_script_action();
	}
}

template <class t_target, class t_amount>
bool t_editor_script_adjustment_action_base<t_target, t_amount>::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, get_target());
		put<t_amount>(stream, m_adjustment);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

template <class t_target, class t_amount>
inline bool operator==(t_editor_script_adjustment_action_base<t_target, t_amount> const& left,
                       t_editor_script_adjustment_action_base<t_target, t_amount> const& right)
{
	return left.get_target() == right.get_target() && left.get_adjustment() == right.get_adjustment();
}

class t_editor_script_adjust_hero_attribute_base
	: public t_editor_script_adjustment_action_base<t_script_hero_target, unsigned short>
{
public:
	enum
	{
		k_maximum_adjustment = 99
	};

	t_editor_script_adjust_hero_attribute_base(t_script_hero_target target, int adjustment, bool is_permanent)
		: t_editor_script_adjustment_action_base<t_script_hero_target, unsigned short>(target, adjustment),
		  m_is_permanent(is_permanent)
	{
	}
	t_editor_script_adjust_hero_attribute_base(std::streambuf& stream, int version, int maximum);

	bool is_permanent() const
	{
		return m_is_permanent;
	}

protected:
	bool write(std::streambuf& stream) const;

private:
	bool m_is_permanent;
}; // SIZE(t_editor_script_adjust_hero_attribute_base, 0xc)

inline bool operator==(t_editor_script_adjust_hero_attribute_base const& left,
                       t_editor_script_adjust_hero_attribute_base const& right)
{
	typedef t_editor_script_adjustment_action_base<t_script_hero_target, unsigned short> t_base;

	return static_cast<t_base const&>(left) == static_cast<t_base const&>(right)
	    && left.is_permanent() == right.is_permanent();
}

template <>
struct t_editor_script_action_class<k_script_decrease_damage>
{
	typedef t_editor_script_decrease_damage t_class;
};

template <>
struct t_editor_script_action_class<k_script_decrease_max_hit_points>
{
	typedef t_editor_script_decrease_max_hit_points t_class;
};

template <>
struct t_editor_script_action_class<k_script_decrease_max_spell_points>
{
	typedef t_editor_script_decrease_max_spell_points t_class;
};

template <>
struct t_editor_script_action_class<k_script_decrease_speed>
{
	typedef t_editor_script_decrease_speed t_class;
};

template <>
struct t_editor_script_action_class<k_script_increase_damage>
{
	typedef t_editor_script_increase_damage t_class;
};

template <>
struct t_editor_script_action_class<k_script_increase_max_hit_points>
{
	typedef t_editor_script_increase_max_hit_points t_class;
};

template <>
struct t_editor_script_action_class<k_script_increase_max_spell_points>
{
	typedef t_editor_script_increase_max_spell_points t_class;
};

template <>
struct t_editor_script_action_class<k_script_increase_speed>
{
	typedef t_editor_script_increase_speed t_class;
};

std::string get_description(t_editor_script_decrease_damage const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_decrease_max_hit_points const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_decrease_max_spell_points const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_decrease_speed const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_increase_damage const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_increase_max_hit_points const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_increase_max_spell_points const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_increase_speed const& action,
                            t_edit_script_context_info const& context, int indent);

template <t_script_action_type t_type, t_editor_hero_attribute t_attribute>
class t_editor_script_adjust_hero_attribute : public t_editor_script_action_subtype_base<t_type>,
                                              public t_editor_script_adjust_hero_attribute_base
{
public:
	static t_editor_hero_attribute get_attribute()
	{
		return t_attribute;
	}

	t_editor_script_adjust_hero_attribute(t_script_hero_target target, int adjustment, bool is_permanent);
	t_editor_script_adjust_hero_attribute(std::streambuf& stream, int version);

protected:
	virtual bool write_data(std::streambuf& stream) const;
}; // SIZE(t_editor_script_adjust_hero_attribute, 0x10)

template <t_script_action_type t_type, t_editor_hero_attribute t_attribute>
t_editor_script_adjust_hero_attribute<t_type, t_attribute>::t_editor_script_adjust_hero_attribute(t_script_hero_target target,
                                                                                                  int adjustment,
                                                                                                  bool is_permanent)
	: t_editor_script_adjust_hero_attribute_base(target, adjustment, is_permanent)
{
}

template <t_script_action_type t_type, t_editor_hero_attribute t_attribute>
t_editor_script_adjust_hero_attribute<t_type, t_attribute>::t_editor_script_adjust_hero_attribute(std::streambuf& stream,
                                                                                                  int version)
	: t_editor_script_adjust_hero_attribute_base(stream, version, k_maximum_adjustment)
{
}

template <t_script_action_type t_type, t_editor_hero_attribute t_attribute>
bool t_editor_script_adjust_hero_attribute<t_type, t_attribute>::write_data(std::streambuf& stream) const
{
	return t_editor_script_adjust_hero_attribute_base::write(stream);
}

// Evidence: at 0x004a6ca0 and the other attribute comparisons, the duration
// breaks a tie in target and amount. Without this overload VC6 selects the
// generic comparison of the adjustment alone.
template <t_script_action_type t_type, t_editor_hero_attribute t_attribute>
inline bool operator==(t_editor_script_adjust_hero_attribute<t_type, t_attribute> const& left,
                       t_editor_script_adjust_hero_attribute<t_type, t_attribute> const& right)
{
	typedef t_editor_script_adjust_hero_attribute_base t_base;

	return static_cast<t_base const&>(left) == static_cast<t_base const&>(right);
}

class t_editor_script_adjust_cur_spell_points_base
	: public t_editor_script_adjustment_action_base<t_script_hero_target, unsigned short>
{
public:
	enum
	{
		k_maximum_adjustment = 99
	};

	t_editor_script_adjust_cur_spell_points_base(t_script_hero_target target, int adjustment)
		: t_editor_script_adjustment_action_base<t_script_hero_target, unsigned short>(target, adjustment)
	{
	}
	t_editor_script_adjust_cur_spell_points_base(std::streambuf& stream, int version)
		: t_editor_script_adjustment_action_base<t_script_hero_target, unsigned short>(
		      stream, version, 1, k_maximum_adjustment)
	{
	}
}; // SIZE(t_editor_script_adjust_cur_spell_points_base, 0x8)

template <>
struct t_editor_script_action_class<k_script_decrease_cur_spell_points>
{
	typedef t_editor_script_adjust_cur_spell_points<k_script_decrease_cur_spell_points> t_class;
};

template <>
struct t_editor_script_action_class<k_script_increase_cur_spell_points>
{
	typedef t_editor_script_adjust_cur_spell_points<k_script_increase_cur_spell_points> t_class;
};

std::string get_description(t_editor_script_adjust_cur_spell_points<k_script_decrease_cur_spell_points> const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_adjust_cur_spell_points<k_script_increase_cur_spell_points> const& action,
                            t_edit_script_context_info const& context, int indent);

template <t_script_action_type t_type>
class t_editor_script_adjust_cur_spell_points : public t_editor_script_action_subtype_base<t_type>,
                                                public t_editor_script_adjust_cur_spell_points_base
{
public:
	t_editor_script_adjust_cur_spell_points(t_script_hero_target target, int adjustment);
	t_editor_script_adjust_cur_spell_points(std::streambuf& stream, int version);

protected:
	virtual bool write_data(std::streambuf& stream) const;
}; // SIZE(t_editor_script_adjust_cur_spell_points, 0xc)

template <t_script_action_type t_type>
t_editor_script_adjust_cur_spell_points<t_type>::t_editor_script_adjust_cur_spell_points(t_script_hero_target target,
                                                                                         int adjustment)
	: t_editor_script_adjust_cur_spell_points_base(target, adjustment)
{
}

template <t_script_action_type t_type>
t_editor_script_adjust_cur_spell_points<t_type>::t_editor_script_adjust_cur_spell_points(std::streambuf& stream, int version)
	: t_editor_script_adjust_cur_spell_points_base(stream, version)
{
}

template <t_script_action_type t_type>
bool t_editor_script_adjust_cur_spell_points<t_type>::write_data(std::streambuf& stream) const
{
	return t_editor_script_adjust_cur_spell_points_base::write(stream);
}

template <>
struct t_editor_script_action_class<k_script_increase_experience>
{
	typedef t_editor_script_increase_experience t_class;
};

std::string get_description(t_editor_script_increase_experience const& action,
                            t_edit_script_context_info const& context, int indent);

class t_editor_script_increase_experience : public t_editor_script_action_subtype_base<k_script_increase_experience>,
                                            public t_editor_script_adjustment_action_base<t_script_hero_target, unsigned long>
{
public:
	enum
	{
		k_maximum_adjustment = 9999999
	};

	t_editor_script_increase_experience(t_script_hero_target target, int adjustment)
		: t_editor_script_adjustment_action_base<t_script_hero_target, unsigned long>(target, adjustment)
	{
	}
	t_editor_script_increase_experience(std::streambuf& stream, int version)
		: t_editor_script_adjustment_action_base<t_script_hero_target, unsigned long>(
		      stream, version, 1, k_maximum_adjustment)
	{
	}

protected:
	virtual bool write_data(std::streambuf& stream) const
	{
		return t_editor_script_adjustment_action_base<t_script_hero_target, unsigned long>::write(stream);
	}
}; // SIZE(t_editor_script_increase_experience, 0xc)

template <>
struct t_editor_script_action_class<k_script_increase_experience_level>
{
	typedef t_editor_script_increase_experience_level t_class;
};

std::string get_description(t_editor_script_increase_experience_level const& action,
                            t_edit_script_context_info const& context, int indent);

class t_editor_script_increase_experience_level : public t_editor_script_action_subtype_base<k_script_increase_experience_level>,
                                                  public t_editor_script_adjustment_action_base<t_script_hero_target, unsigned char>
{
public:
	enum
	{
		k_maximum_adjustment = 70
	};

	t_editor_script_increase_experience_level(t_script_hero_target target, int adjustment)
		: t_editor_script_adjustment_action_base<t_script_hero_target, unsigned char>(target, adjustment)
	{
	}
	t_editor_script_increase_experience_level(std::streambuf& stream, int version)
		: t_editor_script_adjustment_action_base<t_script_hero_target, unsigned char>(
		      stream, version, 1, k_maximum_adjustment)
	{
	}

protected:
	virtual bool write_data(std::streambuf& stream) const
	{
		return t_editor_script_adjustment_action_base<t_script_hero_target, unsigned char>::write(stream);
	}
}; // SIZE(t_editor_script_increase_experience_level, 0xc)

class t_editor_script_adjust_luck_or_morale_base
	: public t_editor_script_adjustment_action_base<t_script_stack_target, unsigned char>
{
public:
	enum
	{
		k_maximum_adjustment = 20
	};

	t_editor_script_adjust_luck_or_morale_base(t_script_stack_target target, int adjustment)
		: t_editor_script_adjustment_action_base<t_script_stack_target, unsigned char>(target, adjustment)
	{
	}
	t_editor_script_adjust_luck_or_morale_base(std::streambuf& stream, int version)
		: t_editor_script_adjustment_action_base<t_script_stack_target, unsigned char>(
		      stream, version, 1, k_maximum_adjustment)
	{
	}
}; // SIZE(t_editor_script_adjust_luck_or_morale_base, 0x8)

template <>
struct t_editor_script_action_class<k_script_decrease_luck>
{
	typedef t_editor_script_adjust_luck_or_morale<k_script_decrease_luck> t_class;
};

template <>
struct t_editor_script_action_class<k_script_decrease_morale>
{
	typedef t_editor_script_adjust_luck_or_morale<k_script_decrease_morale> t_class;
};

template <>
struct t_editor_script_action_class<k_script_increase_luck>
{
	typedef t_editor_script_adjust_luck_or_morale<k_script_increase_luck> t_class;
};

template <>
struct t_editor_script_action_class<k_script_increase_morale>
{
	typedef t_editor_script_adjust_luck_or_morale<k_script_increase_morale> t_class;
};

std::string get_description(t_editor_script_adjust_luck_or_morale<k_script_decrease_luck> const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_adjust_luck_or_morale<k_script_decrease_morale> const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_adjust_luck_or_morale<k_script_increase_luck> const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_adjust_luck_or_morale<k_script_increase_morale> const& action,
                            t_edit_script_context_info const& context, int indent);

template <t_script_action_type t_type>
class t_editor_script_adjust_luck_or_morale : public t_editor_script_action_subtype_base<t_type>,
                                              public t_editor_script_adjust_luck_or_morale_base
{
public:
	t_editor_script_adjust_luck_or_morale(t_script_stack_target target, int adjustment);
	t_editor_script_adjust_luck_or_morale(std::streambuf& stream, int version);

protected:
	virtual bool write_data(std::streambuf& stream) const;
}; // SIZE(t_editor_script_adjust_luck_or_morale, 0xc)

template <t_script_action_type t_type>
t_editor_script_adjust_luck_or_morale<t_type>::t_editor_script_adjust_luck_or_morale(t_script_stack_target target,
                                                                                     int adjustment)
	: t_editor_script_adjust_luck_or_morale_base(target, adjustment)
{
}

template <t_script_action_type t_type>
t_editor_script_adjust_luck_or_morale<t_type>::t_editor_script_adjust_luck_or_morale(std::streambuf& stream, int version)
	: t_editor_script_adjust_luck_or_morale_base(stream, version)
{
}

template <t_script_action_type t_type>
bool t_editor_script_adjust_luck_or_morale<t_type>::write_data(std::streambuf& stream) const
{
	return t_editor_script_adjust_luck_or_morale_base::write(stream);
}

t_material_range get_script_material_range(t_material material);

class t_editor_script_material_action_base
{
public:
	typedef t_static_vector<int, k_material_count> t_materials;

	t_editor_script_material_action_base(t_script_player_target target, t_materials const& materials)
		: m_target(target), m_materials(materials)
	{
	}
	t_editor_script_material_action_base(std::streambuf& stream, int version);

	t_script_player_target get_target() const
	{
		return m_target;
	}
	t_materials const& get_materials() const
	{
		return m_materials;
	}

protected:
	bool write(std::streambuf& stream) const;

private:
	t_script_player_target m_target;
	t_materials            m_materials;
}; // SIZE(t_editor_script_material_action_base, 0x20)

inline bool operator==(t_editor_script_material_action_base const& left,
                       t_editor_script_material_action_base const& right)
{
	return left.get_target() == right.get_target()
	    && left.get_materials() == right.get_materials();
}

template <>
struct t_editor_script_action_class<k_script_give_materials>
{
	typedef t_editor_script_material_action<k_script_give_materials> t_class;
};

template <>
struct t_editor_script_action_class<k_script_take_materials>
{
	typedef t_editor_script_material_action<k_script_take_materials> t_class;
};

std::string get_description(t_editor_script_material_action<k_script_give_materials> const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_material_action<k_script_take_materials> const& action,
                            t_edit_script_context_info const& context, int indent);

template <t_script_action_type t_type>
class t_editor_script_material_action : public t_editor_script_action_subtype_base<t_type>,
                                        public t_editor_script_material_action_base
{
public:
	t_editor_script_material_action(t_script_player_target target, t_materials const& materials);
	t_editor_script_material_action(std::streambuf& stream, int version);

protected:
	virtual bool write_data(std::streambuf& stream) const;
}; // SIZE(t_editor_script_material_action, 0x24)

template <t_script_action_type t_type>
t_editor_script_material_action<t_type>::t_editor_script_material_action(t_script_player_target target,
                                                                         t_materials const& materials)
	: t_editor_script_material_action_base(target, materials)
{
}

template <t_script_action_type t_type>
t_editor_script_material_action<t_type>::t_editor_script_material_action(std::streambuf& stream, int version)
	: t_editor_script_material_action_base(stream, version)
{
}

template <t_script_action_type t_type>
bool t_editor_script_material_action<t_type>::write_data(std::streambuf& stream) const
{
	return t_editor_script_material_action_base::write(stream);
}

template <>
struct t_editor_script_action_class<k_script_give_spell>
{
	typedef t_editor_script_give_spell t_class;
};

std::string get_description(t_editor_script_give_spell const& action,
                            t_edit_script_context_info const& context, int indent);

class t_editor_script_give_spell : public t_editor_script_action_subtype_base<k_script_give_spell>
{
public:
	t_editor_script_give_spell(t_script_hero_target target, t_spell spell)
		: m_target(target), m_spell(spell)
	{
	}
	t_editor_script_give_spell(std::streambuf& stream, int version);

	t_script_hero_target get_target() const
	{
		return m_target;
	}
	t_spell get_spell() const
	{
		return m_spell;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	t_script_hero_target m_target;
	t_spell              m_spell;
}; // SIZE(t_editor_script_give_spell, 0xc)

inline bool operator==(t_editor_script_give_spell const& left, t_editor_script_give_spell const& right)
{
	return left.get_target() == right.get_target()
	    && left.get_spell() == right.get_spell();
}

template <>
struct t_editor_script_action_class<k_script_increase_cur_movement>
{
	typedef t_editor_script_increase_cur_movement t_class;
};

std::string get_description(t_editor_script_increase_cur_movement const& action,
                            t_edit_script_context_info const& context, int indent);

class t_editor_script_increase_cur_movement : public t_editor_script_action_subtype_base<k_script_increase_cur_movement>,
                                              public t_editor_script_adjustment_action_base<t_script_army_target, unsigned char>
{
public:
	enum
	{
		k_maximum_adjustment = 50
	};

	t_editor_script_increase_cur_movement(t_script_army_target target, int adjustment)
		: t_editor_script_adjustment_action_base<t_script_army_target, unsigned char>(target, adjustment)
	{
	}
	t_editor_script_increase_cur_movement(std::streambuf& stream, int version)
		: t_editor_script_adjustment_action_base<t_script_army_target, unsigned char>(
		      stream, version, 1, k_maximum_adjustment)
	{
	}

protected:
	virtual bool write_data(std::streambuf& stream) const
	{
		return t_editor_script_adjustment_action_base<t_script_army_target, unsigned char>::write(stream);
	}
}; // SIZE(t_editor_script_increase_cur_movement, 0xc)

template <>
struct t_editor_script_action_class<k_script_change_owner>
{
	typedef t_editor_script_change_owner t_class;
};

std::string get_description(t_editor_script_change_owner const& action,
                            t_edit_script_context_info const& context, int indent);

class t_editor_script_change_owner : public t_editor_script_action_subtype_base<k_script_change_owner>
{
public:
	t_editor_script_change_owner(t_player_color owner_color)
		: m_owner_color(owner_color)
	{
	}
	t_editor_script_change_owner(std::streambuf& stream, int version);

	t_player_color get_owner_color() const
	{
		return m_owner_color;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	t_player_color m_owner_color;
}; // SIZE(t_editor_script_change_owner, 0x8)

inline bool operator==(t_editor_script_change_owner const& left, t_editor_script_change_owner const& right)
{
	return left.get_owner_color() == right.get_owner_color();
}

template <>
struct t_editor_script_action_class<k_script_increase_skill>
{
	typedef t_editor_script_increase_skill t_class;
};

std::string get_description(t_editor_script_increase_skill const& action,
                            t_edit_script_context_info const& context, int indent);

class t_editor_script_increase_skill : public t_editor_script_action_subtype_base<k_script_increase_skill>,
                                       public t_editor_script_adjustment_action_base<t_script_hero_target, unsigned char>
{
public:
	t_editor_script_increase_skill(t_script_hero_target target, t_skill_type skill_type, int adjustment)
		: t_editor_script_adjustment_action_base<t_script_hero_target, unsigned char>(target, adjustment),
		  m_skill_type(skill_type)
	{
	}
	t_editor_script_increase_skill(std::streambuf& stream, int version);

	t_skill_type get_skill_type() const
	{
		return m_skill_type;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	t_skill_type m_skill_type;
}; // SIZE(t_editor_script_increase_skill, 0x10)

inline bool operator==(t_editor_script_increase_skill const& left, t_editor_script_increase_skill const& right)
{
	typedef t_editor_script_adjustment_action_base<t_script_hero_target, unsigned char> t_base;

	return static_cast<t_base const&>(left) == static_cast<t_base const&>(right)
	    && left.get_skill_type() == right.get_skill_type();
}

template <>
struct t_editor_script_action_class<k_script_give_skill>
{
	typedef t_editor_script_give_skill t_class;
};

std::string get_description(t_editor_script_give_skill const& action,
                            t_edit_script_context_info const& context, int indent);

class t_editor_script_give_skill : public t_editor_script_action_subtype_base<k_script_give_skill>
{
public:
	t_editor_script_give_skill(t_script_hero_target target, t_skill_type skill_type, t_skill_mastery mastery)
		: m_target(target), m_skill_type(skill_type), m_mastery(mastery)
	{
	}
	t_editor_script_give_skill(std::streambuf& stream, int version);

	t_script_hero_target get_target() const
	{
		return m_target;
	}
	t_skill_type get_skill_type() const
	{
		return m_skill_type;
	}
	t_skill_mastery get_mastery() const
	{
		return m_mastery;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	t_script_hero_target m_target;
	t_skill_type         m_skill_type;
	t_skill_mastery      m_mastery;
}; // SIZE(t_editor_script_give_skill, 0x10)

inline bool operator==(t_editor_script_give_skill const& left, t_editor_script_give_skill const& right)
{
	return left.get_target() == right.get_target()
	    && left.get_skill_type() == right.get_skill_type()
	    && left.get_mastery() == right.get_mastery();
}

class t_editor_script_creature_action_base
{
public:
	enum
	{
		k_maximum_quantity = 9999,
		k_digit_count = 4
	};

	t_editor_script_creature_action_base(t_script_army_target target, t_creature_type creature_type, int quantity)
		: m_target(target), m_creature_type(creature_type), m_quantity(quantity)
	{
	}
	t_editor_script_creature_action_base(std::streambuf& stream, int version);

	t_script_army_target get_target() const
	{
		return m_target;
	}
	t_creature_type get_creature_type() const
	{
		return m_creature_type;
	}
	int get_quantity() const
	{
		return m_quantity;
	}

protected:
	bool write(std::streambuf& stream) const;

private:
	t_script_army_target m_target;
	t_creature_type      m_creature_type;
	int                  m_quantity;
}; // SIZE(t_editor_script_creature_action_base, 0xc)

inline bool operator==(t_editor_script_creature_action_base const& left,
                       t_editor_script_creature_action_base const& right)
{
	return left.get_target() == right.get_target()
	    && left.get_creature_type() == right.get_creature_type()
	    && left.get_quantity() == right.get_quantity();
}

template <>
struct t_editor_script_action_class<k_script_give_creatures>
{
	typedef t_editor_script_creature_action<k_script_give_creatures> t_class;
};

template <>
struct t_editor_script_action_class<k_script_take_creatures>
{
	typedef t_editor_script_creature_action<k_script_take_creatures> t_class;
};

std::string get_description(t_editor_script_creature_action<k_script_give_creatures> const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_creature_action<k_script_take_creatures> const& action,
                            t_edit_script_context_info const& context, int indent);

template <t_script_action_type t_type>
class t_editor_script_creature_action : public t_editor_script_action_subtype_base<t_type>,
                                        public t_editor_script_creature_action_base
{
public:
	t_editor_script_creature_action(t_script_army_target target, t_creature_type creature_type, int quantity);
	t_editor_script_creature_action(std::streambuf& stream, int version);

protected:
	virtual bool write_data(std::streambuf& stream) const;
}; // SIZE(t_editor_script_creature_action, 0x10)

template <t_script_action_type t_type>
t_editor_script_creature_action<t_type>::t_editor_script_creature_action(t_script_army_target target,
                                                                         t_creature_type creature_type, int quantity)
	: t_editor_script_creature_action_base(target, creature_type, quantity)
{
}

template <t_script_action_type t_type>
t_editor_script_creature_action<t_type>::t_editor_script_creature_action(std::streambuf& stream, int version)
	: t_editor_script_creature_action_base(stream, version)
{
}

template <t_script_action_type t_type>
bool t_editor_script_creature_action<t_type>::write_data(std::streambuf& stream) const
{
	return t_editor_script_creature_action_base::write(stream);
}

template <>
struct t_editor_script_action_class<k_script_delete_adv_objects>
{
	typedef t_editor_script_delete_adv_objects t_class;
};

std::string get_description(t_editor_script_delete_adv_objects const& action,
                            t_edit_script_context_info const& context, int indent);

class t_editor_script_delete_adv_objects : public t_editor_script_action_subtype_base<k_script_delete_adv_objects>
{
public:
	t_editor_script_delete_adv_objects(std::string const& marker_name)
		: m_marker_name(marker_name)
	{
	}
	t_editor_script_delete_adv_objects(std::streambuf& stream, int version)
	{
		if (!read_string16(stream, m_marker_name))
			throw t_failed_to_read_script_action();
	}

	std::string const& get_marker_name() const
	{
		return m_marker_name;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	std::string m_marker_name;
}; // SIZE(t_editor_script_delete_adv_objects, 0x14)

inline bool operator==(t_editor_script_delete_adv_objects const& left, t_editor_script_delete_adv_objects const& right)
{
	return left.get_marker_name() == right.get_marker_name();
}

template <>
struct t_editor_script_action_class<k_script_trigger_event>
{
	typedef t_editor_script_trigger_event t_class;
};

std::string get_description(t_editor_script_trigger_event const& action,
                            t_edit_script_context_info const& context, int indent);

class t_editor_script_trigger_event : public t_editor_script_action_subtype_base<k_script_trigger_event>
{
public:
	t_editor_script_trigger_event(std::string const& event_name)
		: m_event_name(event_name)
	{
	}
	t_editor_script_trigger_event(std::streambuf& stream, int version)
	{
		if (!read_string16(stream, m_event_name))
			throw t_failed_to_read_script_action();
	}

	std::string const& get_event_name() const
	{
		return m_event_name;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	std::string m_event_name;
}; // SIZE(t_editor_script_trigger_event, 0x14)

inline bool operator==(t_editor_script_trigger_event const& left, t_editor_script_trigger_event const& right)
{
	return left.get_event_name() == right.get_event_name();
}

// The script describes a building by the same name as the dialog offers it.
inline std::string const& get_building_name(t_town_type town, t_town_building building)
{
	if (town != k_town_none)
		return get_traits(town, building).name;
	return get_random_town_building_name(building);
}

class t_editor_script_adjust_population_base
{
public:
	enum
	{
		// The map stores the dwelling number from zero through seven.
		k_dwelling_count = k_building_dwelling_8 - k_building_dwelling_1 + 1,
		k_maximum_adjustment = 9999,
		k_digit_count = 4
	};

	t_editor_script_adjust_population_base(int dwelling_number, int adjustment)
		: m_dwelling_number(dwelling_number), m_adjustment(adjustment)
	{
	}
	t_editor_script_adjust_population_base(std::streambuf& stream, int version);

	int get_dwelling_number() const
	{
		return m_dwelling_number;
	}
	int get_adjustment() const
	{
		return m_adjustment;
	}

protected:
	bool write(std::streambuf& stream) const;

private:
	int m_dwelling_number;
	int m_adjustment;
}; // SIZE(t_editor_script_adjust_population_base, 0x8)

inline bool operator==(t_editor_script_adjust_population_base const& left,
                       t_editor_script_adjust_population_base const& right)
{
	return left.get_dwelling_number() == right.get_dwelling_number()
	    && left.get_adjustment() == right.get_adjustment();
}

template <>
struct t_editor_script_action_class<k_script_decrease_population>
{
	typedef t_editor_script_adjust_population<k_script_decrease_population> t_class;
};

template <>
struct t_editor_script_action_class<k_script_increase_population>
{
	typedef t_editor_script_adjust_population<k_script_increase_population> t_class;
};

std::string get_description(t_editor_script_adjust_population<k_script_decrease_population> const& action,
                            t_edit_script_context_info const& context, int indent);
std::string get_description(t_editor_script_adjust_population<k_script_increase_population> const& action,
                            t_edit_script_context_info const& context, int indent);

template <t_script_action_type t_type>
class t_editor_script_adjust_population : public t_editor_script_action_subtype_base<t_type>,
                                          public t_editor_script_adjust_population_base
{
public:
	t_editor_script_adjust_population(int dwelling_number, int adjustment);
	t_editor_script_adjust_population(std::streambuf& stream, int version);

protected:
	virtual bool write_data(std::streambuf& stream) const;
}; // SIZE(t_editor_script_adjust_population, 0xc)

template <t_script_action_type t_type>
t_editor_script_adjust_population<t_type>::t_editor_script_adjust_population(int dwelling_number, int adjustment)
	: t_editor_script_adjust_population_base(dwelling_number, adjustment)
{
}

template <t_script_action_type t_type>
t_editor_script_adjust_population<t_type>::t_editor_script_adjust_population(std::streambuf& stream, int version)
	: t_editor_script_adjust_population_base(stream, version)
{
}

template <t_script_action_type t_type>
bool t_editor_script_adjust_population<t_type>::write_data(std::streambuf& stream) const
{
	return t_editor_script_adjust_population_base::write(stream);
}

template <>
struct t_editor_script_action_class<k_script_build_building>
{
	typedef t_editor_script_build_building t_class;
};

std::string get_description(t_editor_script_build_building const& action,
                            t_edit_script_context_info const& context, int indent);

class t_editor_script_build_building : public t_editor_script_action_subtype_base<k_script_build_building>
{
public:
	t_editor_script_build_building(t_town_building building)
		: m_building(building)
	{
	}
	t_editor_script_build_building(std::streambuf& stream, int version);

	t_town_building get_building() const
	{
		return m_building;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	t_town_building m_building;
}; // SIZE(t_editor_script_build_building, 0x8)

inline bool operator==(t_editor_script_build_building const& left, t_editor_script_build_building const& right)
{
	return left.get_building() == right.get_building();
}

template <>
struct t_editor_script_action_class<k_script_combat>
{
	typedef t_editor_script_combat t_class;
};

std::string get_description(t_editor_script_combat const& action,
                            t_edit_script_context_info const& context, int indent);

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

#endif
