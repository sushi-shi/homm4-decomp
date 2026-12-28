// A set that keeps its keys sorted in a vector.
#ifndef VECTOR_SET_H
#define VECTOR_SET_H

#include <algorithm>
#include <functional>
#include <utility>
#include <vector>

template <class t_key, class t_less = std::less<t_key>, class t_allocator = std::allocator<t_key> >
class t_vector_set : private t_less
{
	typedef std::vector<t_key, t_allocator> t_data;

public:
	typedef typename t_data::const_iterator const_iterator;
	typedef const_iterator                  iterator;
	typedef typename t_data::size_type      size_type;

	explicit t_vector_set(t_less const& less = t_less(), t_allocator const& allocator = t_allocator())
		: t_less(less),
		  m_data(allocator)
	{
	}

	const_iterator begin() const
	{
		return m_data.begin();
	}
	void clear()
	{
		m_data.clear();
	}
	bool empty() const
	{
		return m_data.empty();
	}
	const_iterator end() const
	{
		return m_data.end();
	}
	std::pair<const_iterator, const_iterator> equal_range(t_key const& key) const;
	iterator                                  erase(iterator first, iterator last);
	iterator                                  erase(iterator position);
	size_type                                 erase(t_key const& key);
	const_iterator                            find(t_key const& key) const;
	std::pair<iterator, bool>                 insert(t_key const& key);
	void                                      insert(iterator first, iterator last);
	t_less                                    key_comp() const
	{
		return *this;
	}
	const_iterator lower_bound(t_key const& key) const;
	void           reserve(size_type count)
	{
		m_data.reserve(count);
	}
	size_type      size() const
	{
		return m_data.size();
	}
	void swap(t_vector_set& other);

private:
	t_data m_data;
};

template <class t_key, class t_less, class t_allocator>
inline std::pair<t_vector_set<t_key, t_less, t_allocator>::const_iterator,
                 t_vector_set<t_key, t_less, t_allocator>::const_iterator>
t_vector_set<t_key, t_less, t_allocator>::equal_range(t_key const& key) const
{
	return std::equal_range(begin(), end(), key, key_comp());
}

template <class t_key, class t_less, class t_allocator>
inline typename t_vector_set<t_key, t_less, t_allocator>::size_type
t_vector_set<t_key, t_less, t_allocator>::erase(t_key const& key)
{
	std::pair<const_iterator, const_iterator> range = equal_range(key);
	size_type                                 count = range.second - range.first;

	erase(range.first, range.second);
	return count;
}

template <class t_key, class t_less, class t_allocator>
inline typename t_vector_set<t_key, t_less, t_allocator>::iterator
t_vector_set<t_key, t_less, t_allocator>::erase(iterator first, iterator last)
{
	typename t_data::iterator begin = m_data.begin();
	typename t_data::iterator data_first = begin + (first - begin);
	typename t_data::iterator data_last = begin + (last - begin);

	return m_data.erase(data_first, data_last);
}

template <class t_key, class t_less, class t_allocator>
inline typename t_vector_set<t_key, t_less, t_allocator>::iterator
t_vector_set<t_key, t_less, t_allocator>::erase(iterator position)
{
	typename t_data::iterator begin = m_data.begin();

	return m_data.erase(begin + (position - begin));
}

template <class t_key, class t_less, class t_allocator>
inline typename t_vector_set<t_key, t_less, t_allocator>::const_iterator
t_vector_set<t_key, t_less, t_allocator>::find(t_key const& key) const
{
	const_iterator stop = end();
	const_iterator i = lower_bound(key);

	return i == stop || !key_comp()(key, *i) ? i : stop;
}

// Evidence: get_differing_points, which only the campaign editor has kept, wants this to cost 2
// to 7 more than without the braces of the else; no function of the game decides it, in
// Complete, the Chinese edition, 2.2, 1.1 or 1.0. Chosen for that, not proven: `!= false`
// behind key_comp() would do as well. One bool set in front of the test, or two returns, fit
// none of them.
template <class t_key, class t_less, class t_allocator>
inline std::pair<t_vector_set<t_key, t_less, t_allocator>::iterator, bool>
t_vector_set<t_key, t_less, t_allocator>::insert(t_key const& key)
{
	iterator i = lower_bound(key);
	bool     is_new;

	if (i == end() || key_comp()(key, *i))
	{
		typename t_data::iterator begin = m_data.begin();

		i = m_data.insert(begin + (i - begin), key);
		is_new = true;
	}
	else
	{
		is_new = false;
	}
	return std::pair<iterator, bool>(i, is_new);
}

// Evidence: the obstacle brush at 0x60b7a0 adds a range one key at a time. The
// loop is inline so we know the operation, not the spelling or the iterator type.
template <class t_key, class t_less, class t_allocator>
inline void t_vector_set<t_key, t_less, t_allocator>::insert(iterator first, iterator last)
{
	while (first != last)
		insert(*first++);
}

template <class t_key, class t_less, class t_allocator>
inline typename t_vector_set<t_key, t_less, t_allocator>::const_iterator
t_vector_set<t_key, t_less, t_allocator>::lower_bound(t_key const& key) const
{
	const_iterator result = std::lower_bound(begin(), end(), key, key_comp());

	return result;
}

template <class t_key, class t_less, class t_allocator>
inline void t_vector_set<t_key, t_less, t_allocator>::swap(t_vector_set& other)
{
	std::swap(static_cast<t_less&>(*this), static_cast<t_less&>(other));
	m_data.swap(other.m_data);
}

#endif
