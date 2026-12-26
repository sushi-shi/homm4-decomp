#include "precompiled.h"

#include "external_string.h"

#include <algorithm>
#include <assert.h>
#include <utility>
#include <vector>

#include "string_insensitive_compare.h"
#include "string_table.h"

namespace
{
	typedef std::pair<std::string, std::string> t_key_and_text;
	typedef std::vector<t_key_and_text>         t_key_and_text_vector;

	struct t_compare_keys
	{
		bool operator()(t_key_and_text const& left, t_key_and_text const& right) const
		{
			return string_insensitive_compare(left.first, right.first) < 0;
		}
		bool operator()(t_key_and_text const& left, std::string const& key) const
		{
			return string_insensitive_compare(left.first, key) < 0;
		}
	};

	// The texts of all tables in the order of their names.
	t_key_and_text_vector& get_string_vector()
	{
		DATA(0x00aba728)
		static t_key_and_text_vector s_strings;

		return s_strings;
	}
}

VA(0x00713630, 0x2c3)
void t_external_string::add_table(t_string_table const& table)
{
	t_key_and_text_vector& strings = get_string_vector();
	t_key_and_text_vector  merged(strings.size() + table.size());

	std::merge(strings.begin(), strings.end(), table.begin(), table.end(), merged.begin(), t_compare_keys());
	merged.swap(strings);
}

VA(0x00713ab0, 0x135)
t_external_string::t_external_string(std::string const& name)
	: m_text(name), m_is_loaded(false)
{
	m_is_found = false;
#ifdef _DEBUG
	m_list = get_list();
	m_list->push_front(this);
#endif
}

#ifdef _DEBUG
t_shared_ptr<t_external_string::t_list> t_external_string::get_list()
{
	static t_shared_ptr<t_list> s_list(new t_list);

	return s_list;
}

t_external_string::~t_external_string()
{
	m_list->remove(this);
}

// The body is ours. The debug build has a std::fstream here as well and writes something to it,
// most likely the names of the texts that are missing.
//
// Evidence: 0x1be bytes and 19 calls. The first eight are those of this loop, with the list and the
// iterators beyond 0x80; the file is made at 0xe9 behind the loop, three texts are written to it at
// 0x154, 0x15d and 0x166, and it goes at 0x186. is_found is in no unit of the debug build. Tried:
// load_string in the loop alone, with a local pointer and with a copy of the name. Open: 0xb2, 0xc4
// and 0xdc.
int t_external_string::load_all()
{
	t_shared_ptr<t_list>   list = get_list();
	t_list::const_iterator i = list->begin();
	int                    missing_count = 0;

	while (i != list->end())
	{
		if (!(*i)->is_found())
			missing_count++;
		++i;
	}
	return missing_count;
}
#endif

VA(0x00713bf0, 0x1dc)
void t_external_string::load_string()
{
	assert(!m_is_found);
	t_key_and_text_vector&          strings = get_string_vector();
	t_key_and_text_vector::iterator position
	    = std::lower_bound(strings.begin(), strings.end(), m_text, t_compare_keys());

	if (position != strings.end() && string_insensitive_compare(position->first, m_text) == 0)
	{
		m_text = position->second;
		m_is_found = true;
	}
	m_is_loaded = true;
}
