// The base of the actions in the scripts of a map, and templates for the final classes.
//
// A file gives the keyword of an action and then its data. Each type of action has a factory,
// which enters itself in a table when the program starts.
//
// t_script_action<t_type> is the class of the objects. It derives from t_script_action_base, and
// that from the class with the behavior of the action, whose header specializes t_script_action.
#ifndef ABSTRACT_SCRIPT_ACTION_H
#define ABSTRACT_SCRIPT_ACTION_H

#include <assert.h>
#include <streambuf>

#include "counted_ptr.h"
#include "script_action_type.h"
#include "script_context.h"
#include "uncopyable.h"

// The versions of the scripts in a saved game, by what came with them.
int const k_script_version_with_material = 3; // before, a condition asks for gold only
int const k_script_version_with_patrol = 4;   // of the creatures of a combat, and their place
int const k_script_version_with_creature_array_version = 5;
int const k_script_version_with_message_text = 6;
int const k_current_script_version = k_script_version_with_message_text;

class t_basic_dialog;
class t_script_action_execution_context;

class t_abstract_script_action : public t_counted_object
{
public:
	class t_factory;

	virtual ~t_abstract_script_action()
	{
	}

	// These read an action of any type; NULL if the file is wrong.
	static t_counted_ptr<t_abstract_script_action> reconstruct(std::streambuf& stream, int version);
	static t_counted_ptr<t_abstract_script_action> reconstruct_from_map(std::streambuf& stream);
	static t_counted_ptr<t_abstract_script_action> reconstruct_from_map(std::streambuf& stream, int version);

	// An action that removes the object with the script leaves this flag for its caller.
	static void clear_removal();
	static void flag_for_removal();
	static bool pending_removal();

	static int get_version();

	virtual t_counted_ptr<t_abstract_script_action> clone() const = 0;
	virtual t_script_action_type                    get_type() const = 0;
	virtual bool                                    read(std::streambuf& stream, int version) = 0;
	virtual bool                                    read_from_map(std::streambuf& stream, int version) = 0;
	virtual bool                                    write(std::streambuf& stream) const = 0;

protected:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;
	virtual void execute(t_script_context_hero const&                      context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const = 0;
	virtual void execute(t_script_context_town const&                      context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const = 0;
	virtual void execute(t_script_context_object const&                    context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const = 0;
	virtual void execute(t_script_context_army const&                      context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const = 0;
	virtual void execute(t_script_context_global const&                    context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const = 0;
	virtual void finish_execute(t_counted_ptr<t_script_action_execution_context> execution) const;

	// With these an action that holds others can call their protected functions.
	static void add_icons(t_abstract_script_action const& action, t_basic_dialog* dialog,
	                      t_counted_ptr<t_script_action_execution_context> execution);
	static void execute(t_abstract_script_action const& action, t_script_context_hero const& context,
	                    t_counted_ptr<t_script_action_execution_context>& execution);
	static void execute(t_abstract_script_action const& action, t_script_context_town const& context,
	                    t_counted_ptr<t_script_action_execution_context>& execution);
	static void execute(t_abstract_script_action const& action, t_script_context_object const& context,
	                    t_counted_ptr<t_script_action_execution_context>& execution);
	static void execute(t_abstract_script_action const& action, t_script_context_army const& context,
	                    t_counted_ptr<t_script_action_execution_context>& execution);
	static void execute(t_abstract_script_action const& action, t_script_context_global const& context,
	                    t_counted_ptr<t_script_action_execution_context>& execution);
	static void finish_execute(t_abstract_script_action const&                  action,
	                           t_counted_ptr<t_script_action_execution_context> execution);

	// Evidence: these stand behind the virtual functions of the same name. The compiler gives all
	// overloads neighboring places in the table, from the first declaration of the name on, and
	// add_icons comes before them.
public:
	void execute(t_script_context_hero const& context) const;
	void execute(t_script_context_town const& context) const;
	void execute(t_script_context_object const& context) const;
	void execute(t_script_context_army const& context) const;
	void execute(t_script_context_global const& context) const;

private:
	static t_counted_ptr<t_abstract_script_action> construct(std::streambuf& stream);

	static bool m_removal_flag;
}; // SIZE(t_abstract_script_action, 0x8)

class t_abstract_script_action::t_factory : private t_uncopyable
{
public:
	virtual t_counted_ptr<t_abstract_script_action> create() const = 0;

protected:
	explicit t_factory(t_script_action_type type);
	~t_factory()
	{
	}
};

template <t_script_action_type t_type>
class t_script_action;

template <t_script_action_type t_type>
class t_script_action_factory : public t_abstract_script_action::t_factory
{
public:
	t_script_action_factory()
		: t_factory(t_type)
	{
	}

	virtual t_counted_ptr<t_abstract_script_action> create() const;
};

template <t_script_action_type t_type>
inline t_counted_ptr<t_abstract_script_action> t_script_action_factory<t_type>::create() const
{
	return new t_script_action<t_type>;
}

template <t_script_action_type t_type, class t_base>
class t_script_action_base : public t_base
{
public:
	virtual t_counted_ptr<t_abstract_script_action> clone() const;
	virtual t_script_action_type                    get_type() const;

private:
	static t_script_action_factory<t_type> const k_factory;
};

template <t_script_action_type t_type, class t_base>
inline t_counted_ptr<t_abstract_script_action> t_script_action_base<t_type, t_base>::clone() const
{
	typedef t_script_action<t_type> t_actual;

	assert(dynamic_cast<t_actual const*>(this) != NULL);
	return new t_actual(static_cast<t_actual const&>(*this));
}

template <t_script_action_type t_type, class t_base>
t_script_action_factory<t_type> const t_script_action_base<t_type, t_base>::k_factory;

// The compiler makes a static member of a template only where something names it, and it reads the
// virtual functions of every class it sees. So the line that does nothing but name k_factory is
// needed: without it no factory exists, and the game could not read such an action from a map.
//
// Evidence: quest_site constructs the factories of all classes in its headers, used or not, so a
// virtual function names them, and it was defined outside of its class: only then does the compiler
// construct the factory in the same initializer as ctype<wchar_t>::id, and behind it.
//
// Chosen for the match, not proven: that this function does it, and in this form. The debug build
// has no call here, so nothing of the factory is asked for.
template <t_script_action_type t_type, class t_base>
inline t_script_action_type t_script_action_base<t_type, t_base>::get_type() const
{
	k_factory;
	return t_type;
}

#endif
