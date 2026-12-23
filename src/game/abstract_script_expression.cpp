#include "precompiled.h"

#include "abstract_script_expression.h"

#include "enum_operators.h"
#include "va.h"

#include <assert.h>

template <class t_type>
struct t_script_expression_type_type_traits;

template <>
struct t_script_expression_type_type_traits<t_script_numeric_expression_type>
{
	enum
	{
		k_type_count = k_script_numeric_expression_type_count
	};

	static t_script_numeric_expression_type get_type(std::string const& keyword)
	{
		return get_script_numeric_expression_type(keyword);
	}
};

template <>
struct t_script_expression_type_type_traits<t_script_boolean_expression_type>
{
	enum
	{
		k_type_count = k_script_boolean_expression_type_count
	};

	static t_script_boolean_expression_type get_type(std::string const& keyword)
	{
		return get_script_boolean_expression_type(keyword);
	}
};

namespace
{

// The factories for one of the two kinds of expressions.
template <class t_expression>
class t_expression_type_details
{
public:
	typedef typename t_expression::t_expression_type           t_type;
	typedef t_abstract_script_expression_factory<t_expression> t_factory;
	typedef t_script_expression_type_type_traits<t_type>       t_traits;

	static t_counted_ptr<t_expression> reconstruct(std::streambuf& stream, int version);
	static t_counted_ptr<t_expression> reconstruct_from_map(std::streambuf& stream);
	static t_counted_ptr<t_expression> reconstruct_from_map(std::streambuf& stream, int version);
	static void                        register_factory(t_type type, t_factory const& factory);

private:
	enum
	{
		k_expression_type_count = t_traits::k_type_count
	};

	static t_factory const& get_factory(t_type type);
	static bool             has_missing_entries(t_factory const** table);

	static t_factory const* g_factory_ptr_table[k_expression_type_count];
};

template <class t_expression>
t_abstract_script_expression_factory<t_expression> const*
	t_expression_type_details<t_expression>::g_factory_ptr_table[k_expression_type_count];

template <class t_expression>
inline t_counted_ptr<t_expression> t_expression_type_details<t_expression>::reconstruct(std::streambuf& stream,
                                                                                        int             version)
{
	std::string keyword;

	if (!read_string16(stream, keyword))
		return 0;

	t_type type = t_traits::get_type(keyword);

	if (type < 0 || type >= k_expression_type_count)
		return 0;

	t_counted_ptr<t_expression> result = get_factory(type).create();

	if (!result->read(stream, version))
		return 0;
	return result;
}

template <class t_expression>
inline t_counted_ptr<t_expression> t_expression_type_details<t_expression>::reconstruct_from_map(
	std::streambuf& stream, int version)
{
	std::string keyword;

	if (!read_string16(stream, keyword))
		return 0;

	t_type type = t_traits::get_type(keyword);

	if (type < 0 || type >= k_expression_type_count)
		return 0;

	t_counted_ptr<t_expression> result = get_factory(type).create();

	if (!result->read_from_map(stream, version))
		return 0;
	return result;
}

template <class t_expression>
inline t_counted_ptr<t_expression> t_expression_type_details<t_expression>::reconstruct_from_map(
	std::streambuf& stream)
{
	int version = get<unsigned short>(stream);

	return reconstruct_from_map(stream, version);
}

template <class t_expression>
inline void t_expression_type_details<t_expression>::register_factory(t_type type, t_factory const& factory)
{
	assert(type >= 0 && type < k_expression_type_count);
	assert(g_factory_ptr_table[type] == 0);
	g_factory_ptr_table[type] = &factory;
}

template <class t_expression>
inline t_abstract_script_expression_factory<t_expression> const& t_expression_type_details<t_expression>::get_factory(
	t_type type)
{
	assert(type >= 0 && type < k_expression_type_count);
	assert(!has_missing_entries(g_factory_ptr_table));
	return *g_factory_ptr_table[type];
}

// Dead in retail (debug build only): only the assertion of get_factory calls it.
template <class t_expression>
inline bool t_expression_type_details<t_expression>::has_missing_entries(t_factory const** table)
{
	for (t_type type = static_cast<t_type>(0); type < k_expression_type_count; enum_incr(type))
	{
		assert(table[type] != 0);
		if (table[type] == 0)
			return true;
	}
	return false;
}

} // namespace

// Dead in retail (never called)
t_counted_ptr<t_abstract_script_numeric_expression> t_abstract_script_numeric_expression::reconstruct_from_map(
	std::streambuf& stream)
{
	return t_expression_type_details<t_abstract_script_numeric_expression>::reconstruct_from_map(stream);
}

VA(0x00411230, 0x26)
t_counted_ptr<t_abstract_script_numeric_expression> t_abstract_script_numeric_expression::reconstruct_from_map(
	std::streambuf& stream, int version)
{
	return t_expression_type_details<t_abstract_script_numeric_expression>::reconstruct_from_map(stream, version);
}

VA(0x00411260, 0x26)
t_counted_ptr<t_abstract_script_numeric_expression> t_abstract_script_numeric_expression::reconstruct(
	std::streambuf& stream, int version)
{
	return t_expression_type_details<t_abstract_script_numeric_expression>::reconstruct(stream, version);
}

VA(0x00411290, 0x10)
void t_abstract_script_numeric_expression::register_factory(t_script_numeric_expression_type type,
                                                            t_factory const&                 factory)
{
	t_expression_type_details<t_abstract_script_numeric_expression>::register_factory(type, factory);
}

VA(0x004112a0, 0x21)
t_counted_ptr<t_abstract_script_boolean_expression> t_abstract_script_boolean_expression::reconstruct_from_map(
	std::streambuf& stream)
{
	return t_expression_type_details<t_abstract_script_boolean_expression>::reconstruct_from_map(stream);
}

VA(0x004112d0, 0x26)
t_counted_ptr<t_abstract_script_boolean_expression> t_abstract_script_boolean_expression::reconstruct_from_map(
	std::streambuf& stream, int version)
{
	return t_expression_type_details<t_abstract_script_boolean_expression>::reconstruct_from_map(stream, version);
}

VA(0x00411300, 0x26)
t_counted_ptr<t_abstract_script_boolean_expression> t_abstract_script_boolean_expression::reconstruct(
	std::streambuf& stream, int version)
{
	return t_expression_type_details<t_abstract_script_boolean_expression>::reconstruct(stream, version);
}

VA(0x00411330, 0x10)
void t_abstract_script_boolean_expression::register_factory(t_script_boolean_expression_type type,
                                                            t_factory const&                 factory)
{
	t_expression_type_details<t_abstract_script_boolean_expression>::register_factory(type, factory);
}
