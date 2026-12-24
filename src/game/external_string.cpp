#include "precompiled.h"

#include "external_string.h"

#include <algorithm>
#include <assert.h>
#include <utility>
#include <vector>

#include "string_insensitive_compare.h"
#include "string_table.h"
#include "va.h"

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
	: m_text(name)
{
	m_is_loaded = false;
	m_is_found = false;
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
