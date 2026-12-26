#include "precompiled.h"

#include "external_string.h"

#include <algorithm>
#include <assert.h>
#include <fstream>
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
		DATA_AT(0x00aba728)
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

#ifdef _DEBUG
t_shared_ptr<t_external_string::t_list> t_external_string::get_list()
{
	static t_shared_ptr<t_list> s_list(new t_list);

	return s_list;
}
#endif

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

#ifdef _DEBUG
t_external_string::~t_external_string()
{
	m_list->remove(this);
}

// Writes the names of the texts that no table has into a file.
//
// Evidence: equal to the debug build, 0x1be bytes and 19 calls. The words, the name of the file and
// the names of the locals are ours, the flags of open() may be others. get() has the length of
// load_string(), which would stop at the assertion for a text that is loaded already.
int t_external_string::load_all()
{
	t_shared_ptr<t_list>   list = get_list();
	t_list::const_iterator i = list->begin();
	t_list::const_iterator end = list->end();
	int                    result = 0;
	std::fstream           stream;
	t_external_string*     string;

	for (; i != end; ++i)
	{
		string = *i;
		string->get();
		if (string->m_is_found)
			continue;
		if (result == 0)
			stream.open("missing_strings.txt", std::ios::out);
		result++;
		stream << "External string " << string->m_text << " is missing.\n";
	}
	return result;
}
#endif
