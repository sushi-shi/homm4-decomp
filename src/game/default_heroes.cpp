#include "precompiled.h"

#include "default_heroes.h"

#include <algorithm>
#include <assert.h>
#include <ctype.h>
#include <limits.h>
#include <string.h>

#include "cached_ptr.h"
#include "hero_class_properties.h"
#include "hero_ids.h"
#include "hero_portrait.h"
#include "pointer_cache.h"
#include "streambuf_operators.h"
#include "table.h"
#include "platform/runtime.h"

namespace
{
	// The columns of the table of the heroes.
	enum t_hero_column : i32
	{
		k_column_keyword,
		k_column_name,
		k_column_sex,
		k_column_class,
		k_column_biography,
		k_column_allowed_by_default,
		k_column_fighter_model,
		k_column_archer_model
	};

	struct t_hero_biography
	{
		std::string  keyword;
		i32          portrait_id; // less than 0 without one
		std::string  name;
		bool         is_male;
		bool         is_generic; // can stand for a hero of every class
		t_hero_class hero_class;
		std::string  text;
		bool         is_allowed;   // on a map that does not say which heroes it allows
		bool         is_available; // false for a hero of an expansion that is not installed
		std::string  model_name;
		std::string  ranged_model_name;
	};

	// The heroes that were used least come first.
	class t_sort_biography
	{
	public:
		t_sort_biography(i32 const* use_counts)
			: m_use_counts(use_counts)
		{
		}

		bool operator()(i32 left, i32 right) const
		{
			if (m_use_counts[left] != m_use_counts[right])
				return m_use_counts[left] < m_use_counts[right];
			return left < right;
		}

	private:
		i32 const* m_use_counts;
	};

	std::vector<t_hero_biography> g_default_heroes;
	t_pointer_cache<t_table>      g_hero_table("heroes");
	std::vector<i32>              g_portrait_to_biography_id_table; // the place in the table for each portrait

	// The table has a line of titles and then one for each hero: keyword, name, sex, class or
	// "generic", biography, a mark if maps allow the hero by default, and the names of two models.
	// Ten heroes have models. The others get the bare prefix here, and no file has that name.
	void read_table_helper()
	{
		t_cached_ptr<t_table>         table = g_hero_table.get();
		t_table::const_iterator       row = table->begin();
		t_hero_biography              biography;
		i32                           i;
		std::vector<t_hero_biography> biographies;
		std::vector<i32>              portrait_biographies(get_hero_portrait_count(), k_no_biography);
		std::string                   prefix = "hero.";

		for (++row; row != table->end(); ++row)
		{
			if ((*row)[k_column_keyword].empty())
				continue;
			biography.keyword = (*row)[k_column_keyword];
			biography.portrait_id = find_hero_portrait(biography.keyword);
			biography.name = (*row)[k_column_name];
			biography.is_male = platform::stricmp((*row)[k_column_sex].c_str(), "male") == 0;
			biography.is_generic = platform::stricmp((*row)[k_column_class].c_str(), "generic") == 0;
			biography.hero_class = get_hero_class((*row)[k_column_class]);
			biography.text = (*row)[k_column_biography];

			std::string allowed = (*row)[k_column_allowed_by_default];

			for (i = 0; i < allowed.size() && isspace(allowed[i]); i++)
				;
			biography.is_allowed = i < allowed.size();
			if (row->size() > k_column_archer_model)
			{
				biography.model_name = prefix + (*row)[k_column_fighter_model];
				biography.ranged_model_name = prefix + (*row)[k_column_archer_model];
			}
			if (biography.portrait_id >= 0)
			{
				assert(biography.portrait_id < portrait_biographies.size());
				assert(portrait_biographies[biography.portrait_id] == k_no_biography);
				portrait_biographies[biography.portrait_id] = biographies.size();
				biography.is_available = is_hero_portrait_available(biography.portrait_id);
			}
			else
				biography.is_available = true;
			biographies.push_back(biography);
		}
		g_default_heroes = biographies;
		g_portrait_to_biography_id_table.swap(portrait_biographies);
	}

	inline void read_table()
	{
		static bool initialized = false;

		if (!initialized)
		{
			read_table_helper();
			initialized = true;
		}
	}
}

t_default_hero_list::t_default_hero_list()
{
	read_table();

	i32 maximum = 0;
	i32 i;

	for (i = 0; i < g_default_heroes.size(); i++)
	{
		t_hero_biography const& biography = g_default_heroes[i];

		if (biography.portrait_id > maximum)
			maximum = biography.portrait_id;
	}
	m_portrait_count.insert(m_portrait_count.end(), maximum + 1, 0);
	m_biography_count.insert(m_biography_count.end(), g_default_heroes.size(), 0);
}

// The least used generic biography of the same sex. The table has 100 for men and 95 for women;
// none names a portrait, so all are available, and best always gets a value.
t_default_hero t_default_hero_list::get_generic(i32 portrait_id) const
{
	assert(g_portrait_to_biography_id_table[portrait_id] != k_no_biography);

	i32                     original_id = g_portrait_to_biography_id_table[portrait_id];
	t_hero_biography const& original = g_default_heroes[original_id];
	t_hero_class            hero_class = original.hero_class;
	bool                    is_male = original.is_male;
	i32                     minimum = INT_MAX;
	i32                     size = g_default_heroes.size();
	i32                     best;
	i32                     i;

	for (i = 0; i < size; i++)
	{
		t_hero_biography const& candidate = g_default_heroes[i];

		if (candidate.is_male != is_male || !candidate.is_generic)
			continue;
		if (!candidate.is_available)
			continue;

		i32 use_count = m_biography_count[i];

		if (use_count < minimum)
		{
			minimum = use_count;
			best = i;
		}
	}

	t_hero_biography const& biography = g_default_heroes[best];

	assert(biography.is_male == original.is_male && biography.is_generic);

	t_default_hero result;

	result.biography = biography.text;
	result.hero_class = hero_class;
	result.biography_id = best;
	result.is_male = is_male;
	result.name = biography.name;
	result.portrait_id = portrait_id;
	result.ranged_model_name = biography.ranged_model_name;
	result.model_name = biography.model_name;
	return result;
}

// The heroes of this class and sex that the map has used least, among those that it allows. Once
// every one of them has been used, they come again under the names of generic heroes, first those
// that were used least.
//
// Retail bug: a map can forbid all heroes of a class and sex. Then the list is empty, and the
// callers choose one of it at random all the same, which divides by 0.
std::vector<t_default_hero> t_default_hero_list::get_unused(t_hero_class hero_class, bool is_male) const
{
	std::vector<t_default_hero> result;
	t_default_hero              hero;
	i32                         minimum = INT_MAX;
	i32                         i;
	t_hero_biography const*     biography;

#if HOMM4_FIX_BUGS
	// If the map forbids them all, it gets them as if it had forbidden none.
	for (i = 0; i < g_default_heroes.size(); i++)
	{
		biography = &g_default_heroes[i];
		if (biography->hero_class == hero_class && biography->is_male == is_male && !biography->is_generic
      && biography->is_available && biography->portrait_id >= 0
      && !(biography->portrait_id < m_allowed_portraits.size() && !m_allowed_portraits[biography->portrait_id]))
			break;
	}
	if (i == g_default_heroes.size() && !m_allowed_portraits.empty())
	{
		t_default_hero_list all(*this);

		all.m_allowed_portraits.clear();
		return all.get_unused(hero_class, is_male);
	}
#endif
	for (i = 0; i < g_default_heroes.size(); i++)
	{
		biography = &g_default_heroes[i];
		if (biography->hero_class != hero_class || biography->is_male != is_male || biography->is_generic)
			continue;
		if (!biography->is_available)
			continue;
		if (biography->portrait_id < 0)
			continue;
		if (biography->portrait_id < m_allowed_portraits.size() && !m_allowed_portraits[biography->portrait_id])
			continue;

		if (m_portrait_count[biography->portrait_id] < minimum)
			minimum = m_portrait_count[biography->portrait_id];
	}
	for (i = 0; i < g_default_heroes.size(); i++)
	{
		biography = &g_default_heroes[i];
		if (biography->hero_class != hero_class || biography->is_male != is_male || biography->is_generic)
			continue;
		if (!biography->is_available)
			continue;
		if (biography->portrait_id < 0)
			continue;
		if (biography->portrait_id < m_allowed_portraits.size() && !m_allowed_portraits[biography->portrait_id])
			continue;
		if (m_portrait_count[biography->portrait_id] > minimum)
			continue;
		hero.portrait_id = biography->portrait_id;
		hero.hero_class = biography->hero_class;
		hero.is_male = biography->is_male;
		hero.biography_id = i;
		hero.name = biography->name;
		hero.biography = biography->text;
		hero.ranged_model_name = biography->ranged_model_name;
		hero.model_name = biography->model_name;
		result.push_back(hero);
	}
	if (minimum == 0)
	{
		assert(!result.empty());
		return result;
	}

	// Other names for the same faces.
	std::vector<i32> generic;
	i32              next;

	for (i = 0; i < g_default_heroes.size(); i++)
	{
		biography = &g_default_heroes[i];
		if (biography->is_male != is_male || !biography->is_generic)
			continue;
		if (!biography->is_available)
			continue;
		if (biography->portrait_id >= 0 && biography->portrait_id < m_allowed_portraits.size()
      && !m_allowed_portraits[biography->portrait_id])
			continue;
		generic.push_back(i);
	}
	std::sort(generic.begin(), generic.end(), t_sort_biography(&m_biography_count[0]));
	next = 0;
	for (i = 0; i < result.size(); i++)
	{
		biography = &g_default_heroes[generic[next]];
		result[i].biography_id = generic[next];
		result[i].name = biography->name;
		result[i].biography = biography->text;
		result[i].ranged_model_name = biography->ranged_model_name;
		result[i].model_name = biography->model_name;
		next++;
		if (next == generic.size())
			next = 0;
	}
	assert(!result.empty());
	return result;
}

bool t_default_hero_list::write(std::streambuf& stream) const
{
	put<u16>(stream, m_portrait_count.size());
	::write(stream, m_portrait_count.data(), m_portrait_count.size() * sizeof(i32));
	put<u16>(stream, m_biography_count.size());
	::write(stream, m_biography_count.data(), m_biography_count.size() * sizeof(i32));
	return true;
}

bool t_default_hero_list::read(std::streambuf& stream)
{
	i32 size;

	size = get<u16>(stream);
	m_portrait_count.resize(size);
	::read(stream, m_portrait_count.data(), size * sizeof(i32));
	size = get<u16>(stream);
	m_biography_count.resize(size);
	::read(stream, m_biography_count.data(), size * sizeof(i32));
	return true;
}

// Never called: only the editor calls it.
std::string get_default_biography(i32 biography_id)
{
	read_table();
	assert(biography_id >= 0 && biography_id < g_default_heroes.size());
	return g_default_heroes[biography_id].text;
}

i32 get_default_biography_id_from_portrait_id(i32 portrait_id)
{
	read_table();
	assert(portrait_id >= 0 && portrait_id < g_portrait_to_biography_id_table.size());
	return g_portrait_to_biography_id_table[portrait_id];
}

t_default_hero get_default_hero(i32 biography_id)
{
	read_table();
	assert(biography_id >= 0 && biography_id < g_default_heroes.size());

	t_hero_biography const& biography = g_default_heroes[biography_id];
	t_default_hero          result;

	result.biography = biography.text;
	result.biography_id = biography_id;
	result.hero_class = biography.hero_class;
	result.is_male = biography.is_male;
	result.name = biography.name;
	result.portrait_id = biography.portrait_id;
	result.ranged_model_name = biography.ranged_model_name;
	result.model_name = biography.model_name;
	return result;
}

// Never called: only the editor calls it.
t_hero_class get_default_hero_class(i32 biography_id)
{
	read_table();
	assert(biography_id >= 0 && biography_id < g_default_heroes.size());
	return g_default_heroes[biography_id].hero_class;
}

// Never called: only the editor calls it.
bool get_default_is_male(i32 biography_id)
{
	read_table();
	assert(biography_id >= 0 && biography_id < g_default_heroes.size());
	return g_default_heroes[biography_id].is_male;
}

std::string get_default_name(i32 biography_id)
{
	read_table();
	assert(biography_id >= 0 && biography_id < g_default_heroes.size());
	return g_default_heroes[biography_id].name;
}

// Never called.
i32 get_default_portrait_id(i32 biography_id)
{
	read_table();
	assert(biography_id >= 0 && biography_id < g_default_heroes.size());
	return g_default_heroes[biography_id].portrait_id;
}

bool hero_allowed_by_default(i32 portrait_id)
{
	read_table();

	i32 biography_id = get_default_biography_id_from_portrait_id(portrait_id);

	if (biography_id >= 0 && biography_id < g_default_heroes.size())
		return g_default_heroes[biography_id].is_allowed;
	return false;
}
