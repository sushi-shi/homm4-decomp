#include "precompiled.h"

#include "bitmap_pool.h"

#include <algorithm>

#include "string_insensitive_compare.h"
#include "va.h"

namespace
{
	struct t_sort
	{
		t_sort(t_bitmap_pool const& bitmap_pool)
			: pool(bitmap_pool)
		{
		}

		bool operator()(int left, int right) const
		{
			t_bitmap_layer_cache left_layer = pool.get_cache(left);
			t_bitmap_layer_cache right_layer = pool.get_cache(right);

			return string_insensitive_compare(left_layer.get_name(), right_layer.get_name()) < 0;
		}

		t_bitmap_pool const& pool;
	};

	struct t_find
	{
		t_find(t_bitmap_pool const& bitmap_pool)
			: pool(bitmap_pool)
		{
		}

		bool operator()(int index, std::string const& name) const
		{
			t_bitmap_layer_cache layer = pool.get_cache(index);

			return string_insensitive_compare(layer.get_name(), name) < 0;
		}

		t_bitmap_pool const& pool;
	};
}

VA(0x005982a0, 0x26)
t_bitmap_pool::t_bitmap_pool()
{
}

VA(0x005982d0, 0x2a1)
t_bitmap_pool::t_bitmap_pool(t_bitmap_group_cache const* groups, t_char_ptr_pair const* begin,
                             t_char_ptr_pair const* end)
{
	int index = 0;

	while (begin != end)
	{
		t_bitmap_layer_cache layer(groups[begin->value], begin->name);

		m_layers.push_back(layer);
		m_sorted.push_back(index++);
		begin++;
	}
	std::sort(m_sorted.begin(), m_sorted.end(), t_sort(*this));
}

// Evidence: the original has a copy of t_sort::operator() inside std::sort. It lacks 2 of the budget: with
// "this && --m_reference_count == 0" in t_counted_object::remove_reference (59 instead of 61) the function is exact.
VA(0x00598870, 0x3a8)
t_bitmap_pool::t_bitmap_pool(t_bitmap_group_cache const* groups, t_string_pair const* begin, t_string_pair const* end)
{
	int index = 0;

	while (begin != end)
	{
		t_bitmap_layer_cache layer(groups[begin->value], begin->name);

		m_layers.push_back(layer);
		m_sorted.push_back(index++);
		begin++;
	}
	std::sort(m_sorted.begin(), m_sorted.end(), t_sort(*this));
}

VA(0x00598c20, 0x178)
int t_bitmap_pool::find(std::string const& name) const
{
	std::vector<int>::const_iterator index = std::lower_bound(m_sorted.begin(), m_sorted.end(), name, t_find(*this));

	if (index == m_sorted.end())
		return -1;

	t_bitmap_layer_cache layer = m_layers[*index];

	if (string_insensitive_compare(layer.get_name(), name) != 0)
		return -1;
	return *index;
}

VA(0x00598e70, 0x67)
t_cached_ptr<t_bitmap_layer> t_bitmap_pool::get(int index) const
{
	if (index < 0)
		return t_cached_ptr<t_bitmap_layer>();
	return m_layers[index].get();
}
