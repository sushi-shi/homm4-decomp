// The bases of the expressions in the scripts of a map, and templates for the final classes.
//
// An expression has a number or true and false as its value. As with the actions, a file gives a
// keyword and then the data, and each type has a factory that enters itself in a table.
//
// t_script_numeric_expression<t_type> is the class of the objects. It derives from
// t_script_numeric_expression_base, and that from the class with the behavior, whose header
// specializes t_script_numeric_expression. The boolean expressions work in the same way.
#ifndef ABSTRACT_SCRIPT_EXPRESSION_H
#define ABSTRACT_SCRIPT_EXPRESSION_H

#include <assert.h>
#include <streambuf>

#include "fixed_ints.h"
#include "counted_ptr.h"
#include "names_static_member.h"
#include "script_context.h"
#include "script_expression_type.h"
#include "streambuf_operators.h"
#include "uncopyable.h"

// t_expression is the class that derives from this one, t_type the enumeration of its kinds and
// t_result the type of the value.
template <class t_expression, class t_type, class t_result>
class t_abstract_script_expression_base : public t_counted_object
{
public:
	typedef t_type   t_expression_type;
	typedef t_result t_result_type;

	virtual ~t_abstract_script_expression_base()
	{
	}

	virtual t_counted_ptr<t_expression> clone() const = 0;
	// An expression that needs no more than the map only has the last of these.
	virtual t_result evaluate(t_expression_context_hero const& context) const;
	virtual t_result evaluate(t_expression_context_town const& context) const;
	virtual t_result evaluate(t_expression_context_object const& context) const;
	virtual t_result evaluate(t_expression_context_army const& context) const;
	virtual t_result evaluate(t_expression_context_global const& context) const = 0;
	virtual t_type   get_type() const = 0;
	virtual bool     read(std::streambuf& stream, i32 version) = 0;
	virtual bool     read_from_map(std::streambuf& stream, i32 version) = 0;
	virtual bool     write(std::streambuf& stream) const = 0;
};

template <class t_expression, class t_type, class t_result>
inline t_result t_abstract_script_expression_base<t_expression, t_type, t_result>::evaluate(
	t_expression_context_hero const& context) const
{
	return evaluate(t_expression_context_global(context.adventure_map));
}

template <class t_expression, class t_type, class t_result>
inline t_result t_abstract_script_expression_base<t_expression, t_type, t_result>::evaluate(
	t_expression_context_town const& context) const
{
	return evaluate(t_expression_context_global(context.adventure_map));
}

template <class t_expression, class t_type, class t_result>
inline t_result t_abstract_script_expression_base<t_expression, t_type, t_result>::evaluate(
	t_expression_context_object const& context) const
{
	return evaluate(t_expression_context_global(context.adventure_map));
}

template <class t_expression, class t_type, class t_result>
inline t_result t_abstract_script_expression_base<t_expression, t_type, t_result>::evaluate(
	t_expression_context_army const& context) const
{
	return evaluate(t_expression_context_global(context.adventure_map));
}

template <class t_expression, class t_type, class t_result>
inline bool t_abstract_script_expression_base<t_expression, t_type, t_result>::read(std::streambuf& stream, i32 version)
{
	return true;
}

template <class t_expression, class t_type, class t_result>
inline bool t_abstract_script_expression_base<t_expression, t_type, t_result>::write(std::streambuf& stream) const
{
	return write_string16(stream, get_keyword(get_type()));
}

template <class t_expression>
class t_abstract_script_expression_factory : private t_uncopyable
{
public:
	virtual t_counted_ptr<t_expression> create() const = 0;

protected:
	~t_abstract_script_expression_factory()
	{
	}
};

class t_abstract_script_numeric_expression
	: public t_abstract_script_expression_base<t_abstract_script_numeric_expression, t_script_numeric_expression_type,
                                               i32>
{
public:
	typedef t_abstract_script_expression_factory<t_abstract_script_numeric_expression> t_factory;

	// These read an expression of any type; NULL if the file is wrong.
	static t_counted_ptr<t_abstract_script_numeric_expression> reconstruct(std::streambuf& stream, i32 version);
	static t_counted_ptr<t_abstract_script_numeric_expression> reconstruct_from_map(std::streambuf& stream);
	static t_counted_ptr<t_abstract_script_numeric_expression> reconstruct_from_map(std::streambuf& stream,
                                                                                 i32             version);

	static void register_factory(t_script_numeric_expression_type type, t_factory const& factory);
};

class t_abstract_script_boolean_expression
	: public t_abstract_script_expression_base<t_abstract_script_boolean_expression, t_script_boolean_expression_type,
                                               bool>
{
public:
	typedef t_abstract_script_expression_factory<t_abstract_script_boolean_expression> t_factory;

	static t_counted_ptr<t_abstract_script_boolean_expression> reconstruct(std::streambuf& stream, i32 version);
	static t_counted_ptr<t_abstract_script_boolean_expression> reconstruct_from_map(std::streambuf& stream);
	static t_counted_ptr<t_abstract_script_boolean_expression> reconstruct_from_map(std::streambuf& stream,
                                                                                 i32             version);

	static void register_factory(t_script_boolean_expression_type type, t_factory const& factory);
};

template <t_script_numeric_expression_type t_type>
class t_script_numeric_expression;

template <t_script_boolean_expression_type t_type>
class t_script_boolean_expression;

template <t_script_numeric_expression_type t_type>
class t_script_numeric_expression_factory
	: public t_abstract_script_expression_factory<t_abstract_script_numeric_expression>
{
public:
	t_script_numeric_expression_factory()
	{
		t_abstract_script_numeric_expression::register_factory(t_type, *this);
	}

	virtual t_counted_ptr<t_abstract_script_numeric_expression> create() const;
};

template <t_script_numeric_expression_type t_type>
inline t_counted_ptr<t_abstract_script_numeric_expression> t_script_numeric_expression_factory<t_type>::create() const
{
	return new t_script_numeric_expression<t_type>;
}

template <t_script_boolean_expression_type t_type>
class t_script_boolean_expression_factory
	: public t_abstract_script_expression_factory<t_abstract_script_boolean_expression>
{
public:
	t_script_boolean_expression_factory()
	{
		t_abstract_script_boolean_expression::register_factory(t_type, *this);
	}

	virtual t_counted_ptr<t_abstract_script_boolean_expression> create() const;
};

template <t_script_boolean_expression_type t_type>
inline t_counted_ptr<t_abstract_script_boolean_expression> t_script_boolean_expression_factory<t_type>::create() const
{
	return new t_script_boolean_expression<t_type>;
}

// The line that names k_factory enters the factory in its table; see t_script_action_base.
template <t_script_numeric_expression_type t_type, class t_base>
class t_script_numeric_expression_base : public t_base
{
public:
	virtual t_counted_ptr<t_abstract_script_numeric_expression> clone() const;
	virtual t_script_numeric_expression_type                    get_type() const;

private:
	static t_script_numeric_expression_factory<t_type> const k_factory;
#ifdef __clang__
	// Enters the factory in its table in every program that sees the class.
	typedef t_names_static_member<k_factory> t_factory_is_entered;
#endif
};

template <t_script_numeric_expression_type t_type, class t_base>
t_script_numeric_expression_factory<t_type> const t_script_numeric_expression_base<t_type, t_base>::k_factory;

template <t_script_numeric_expression_type t_type, class t_base>
inline t_counted_ptr<t_abstract_script_numeric_expression> t_script_numeric_expression_base<t_type, t_base>::clone()
	const
{
	typedef t_script_numeric_expression<t_type> t_actual;

	assert(dynamic_cast<t_actual const*>(this) != 0);
	return new t_actual(static_cast<t_actual const&>(*this));
}

template <t_script_numeric_expression_type t_type, class t_base>
inline t_script_numeric_expression_type t_script_numeric_expression_base<t_type, t_base>::get_type() const
{
	k_factory;
	return t_type;
}

template <t_script_boolean_expression_type t_type, class t_base>
class t_script_boolean_expression_base : public t_base
{
public:
	virtual t_counted_ptr<t_abstract_script_boolean_expression> clone() const;
	virtual t_script_boolean_expression_type                    get_type() const;

private:
	static t_script_boolean_expression_factory<t_type> const k_factory;
#ifdef __clang__
	// Enters the factory in its table in every program that sees the class.
	typedef t_names_static_member<k_factory> t_factory_is_entered;
#endif
};

template <t_script_boolean_expression_type t_type, class t_base>
t_script_boolean_expression_factory<t_type> const t_script_boolean_expression_base<t_type, t_base>::k_factory;

template <t_script_boolean_expression_type t_type, class t_base>
inline t_counted_ptr<t_abstract_script_boolean_expression> t_script_boolean_expression_base<t_type, t_base>::clone()
	const
{
	typedef t_script_boolean_expression<t_type> t_actual;

	assert(dynamic_cast<t_actual const*>(this) != 0);
	return new t_actual(static_cast<t_actual const&>(*this));
}

template <t_script_boolean_expression_type t_type, class t_base>
inline t_script_boolean_expression_type t_script_boolean_expression_base<t_type, t_base>::get_type() const
{
	k_factory;
	return t_type;
}

#endif
