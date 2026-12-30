#include "precompiled.h"

#include "adv_object_strings.h"

#include <map>
#include <string>
#include <vector>

#include "adv_object_type.h"
#include "adv_object_type_properties.h"
#include "enum_operators.h"
#include "pointer_cache.h"
#include "string_insensitive_compare.h"
#include "table.h"

namespace
{
	// The columns of the table. Its headings call the first three "Major Type", "Minor Type" and
	// "Subtype".
	enum t_string_column : i32
	{
		k_column_type,
		k_column_major_subtype,
		k_column_minor_subtype,
		k_column_keyword,
		k_column_text
	};

	// The texts by their keywords.
	class t_string_map : public std::map<std::string, std::string, t_string_insensitive_less>
	{
	};

	// The texts for a major subtype, and those for its minor ones.
	class t_minor_type_strings
	{
	public:
		t_minor_type_strings(t_adv_object_type_properties const& properties, i32 major_subtype);

		void        add(std::string const& minor_keyword, std::string const& keyword, std::string const& text);
		std::string get_string(t_qualified_adv_object_type const& type, std::string keyword) const;

	private:
		t_adv_object_major_subtype_properties const* m_properties;
		t_string_map                                 m_strings;
		std::vector<t_string_map>                    m_subtype_strings;
	};

	// The texts for a kind of object, and those for its subtypes.
	class t_major_type_strings
	{
	public:
		t_major_type_strings(t_adv_object_type type);

		void        add(std::string const& major_keyword, std::string const& minor_keyword, std::string const& keyword,
                  std::string const& text);
		std::string get_string(t_qualified_adv_object_type const& type, std::string keyword) const;

	private:
		t_adv_object_type                 m_type;
		t_string_map                      m_strings;
		std::vector<t_minor_type_strings> m_subtype_strings;
	};

	// The texts of the table "adventure object".
	class t_adv_object_strings : public std::vector<t_major_type_strings>
	{
	public:
		t_adv_object_strings();

		std::string get_string(t_qualified_adv_object_type const& type, std::string keyword) const
		{
			t_adv_object_type object_type = type; // Never read

			return (*this)[type].get_string(type, keyword);
		}
	};

	t_minor_type_strings::t_minor_type_strings(t_adv_object_type_properties const& properties, i32 major_subtype)
		: m_properties(&properties.get_subtype_properties(major_subtype))
	{
		if (m_properties->has_subtypes())
			m_subtype_strings.resize(m_properties->get_subtype_count());
	}

	void t_minor_type_strings::add(std::string const& minor_keyword, std::string const& keyword, std::string const& text)
	{
		i32 subtype = k_no_subtype;

		if (!minor_keyword.empty())
			subtype = m_properties->get_subtype_value(minor_keyword);
		if (subtype < 0)
			m_strings[keyword] = text;
		else
			m_subtype_strings[subtype][keyword] = text;
	}

	std::string t_minor_type_strings::get_string(t_qualified_adv_object_type const& type, std::string keyword) const
	{
		i32                          subtype = type.minor_subtype();
		t_string_map::const_iterator i;

		if (subtype < m_subtype_strings.size())
		{
			i = m_subtype_strings[subtype].find(keyword);
			if (i != m_subtype_strings[subtype].end())
				return i->second;
		}
		i = m_strings.find(keyword);
		if (i != m_strings.end())
			return i->second;
		return "";
	}

	t_major_type_strings::t_major_type_strings(t_adv_object_type type)
	{
		t_adv_object_type_properties const& properties = get_adv_object_type_properties(type);
		i32                                 i;

		m_type = type;
		if (properties.has_subtypes())
		{
			for (i = 0; i < properties.get_subtype_count(); i++)
				m_subtype_strings.push_back(t_minor_type_strings(properties, i));
		}
	}

	void t_major_type_strings::add(std::string const& major_keyword, std::string const& minor_keyword,
                                std::string const& keyword, std::string const& text)
	{
		i32 subtype = k_no_subtype;

		if (!major_keyword.empty())
			subtype = get_adv_object_type_properties(m_type).get_subtype_value(major_keyword);
		if (subtype < 0)
			m_strings[keyword] = text;
		else
			m_subtype_strings[subtype].add(minor_keyword, keyword, text);
	}

	std::string t_major_type_strings::get_string(t_qualified_adv_object_type const& type, std::string keyword) const
	{
		std::string result;
		i32         subtype = type.major_subtype();

		if (subtype < m_subtype_strings.size())
		{
			result = m_subtype_strings[subtype].get_string(type, keyword);
			if (!result.empty())
				return result;
		}

		t_string_map::const_iterator i = m_strings.find(keyword);

		if (i != m_strings.end())
			return i->second;
		return "";
	}

	t_adv_object_strings::t_adv_object_strings()
	{
		t_pointer_cache<t_table> cache("adventure object");
		t_cached_ptr<t_table>    table = cache.get();
		std::string              type_keyword;
		t_adv_object_type        type;
		t_table::const_iterator  row;

		for (type = static_cast<t_adv_object_type>(0); type < k_adv_object_type_count; enum_incr(type))
			push_back(t_major_type_strings(type));
		row = table->begin();
		row++; // the titles
		for (; row != table->end(); row++)
		{
			if (row->size() == 0)
				continue;
			type_keyword = (*row)[k_column_type];
			if (type_keyword.empty())
				continue;
			type = get_adv_object_type(type_keyword);
			if (type == k_adv_object_nothing)
				continue;
			(*this)[type].add((*row)[k_column_major_subtype], (*row)[k_column_minor_subtype], (*row)[k_column_keyword],
                     (*row)[k_column_text]);
		}
	}
}

std::string get_string(t_qualified_adv_object_type const& type, std::string keyword)
{
	static t_adv_object_strings strings;

	return strings.get_string(type, keyword);
}

std::string get_name(t_qualified_adv_object_type const& type)
{
	return get_string(type, "name");
}
