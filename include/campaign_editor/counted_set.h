// A set that counts how often each key was inserted: the key goes away with the last erase.
#ifndef COUNTED_SET_H
#define COUNTED_SET_H

#include <functional>
#include <map>

#include "fixed_ints.h"

template <class t_key, class t_less = std::less<t_key>, class t_allocator = std::allocator<std::pair<t_key const, u32> > >
class t_counted_set
{
	typedef std::map<t_key, u32, t_less, t_allocator> t_map;

public:
	class const_iterator
	{
	public:
		const_iterator()
		{
		}
		const_iterator(typename t_map::const_iterator const& iterator)
			: m_iterator(iterator)
		{
		}

		t_key const& operator*() const
		{
			return m_iterator->first;
		}
		const_iterator& operator++()
		{
			++m_iterator;
			return *this;
		}
		bool operator==(const_iterator const& right) const
		{
			return m_iterator == right.m_iterator;
		}
		bool operator!=(const_iterator const& right) const
		{
			return m_iterator != right.m_iterator;
		}

	private:
		typename t_map::const_iterator m_iterator;
	};

	explicit t_counted_set(t_less const& less = t_less(), t_allocator const& allocator = t_allocator());

	const_iterator                  begin() const;
	bool                            empty() const;
	const_iterator                  end() const;
	const_iterator                  find(t_key const& key) const;
	size_t                          erase(t_key const& key); // how many keys were found, as std::set has it
	std::pair<const_iterator, bool> insert(t_key const& key);

private:
	t_map m_map;
};

template <class t_key, class t_less, class t_allocator>
t_counted_set<t_key, t_less, t_allocator>::t_counted_set(t_less const& less, t_allocator const& allocator)
	: m_map(less, allocator)
{
}

template <class t_key, class t_less, class t_allocator>
typename t_counted_set<t_key, t_less, t_allocator>::const_iterator t_counted_set<t_key, t_less, t_allocator>::begin() const
{
	return m_map.begin();
}

template <class t_key, class t_less, class t_allocator>
bool t_counted_set<t_key, t_less, t_allocator>::empty() const
{
	return m_map.empty();
}

template <class t_key, class t_less, class t_allocator>
typename t_counted_set<t_key, t_less, t_allocator>::const_iterator t_counted_set<t_key, t_less, t_allocator>::end() const
{
	return m_map.end();
}

template <class t_key, class t_less, class t_allocator>
typename t_counted_set<t_key, t_less, t_allocator>::const_iterator t_counted_set<t_key, t_less, t_allocator>::find(t_key const& key) const
{
	return m_map.find(key);
}

template <class t_key, class t_less, class t_allocator>
size_t t_counted_set<t_key, t_less, t_allocator>::erase(t_key const& key)
{
	typename t_map::iterator iterator = m_map.find(key);

	if (iterator == m_map.end())
		return 0;
	if (--iterator->second == 0)
		m_map.erase(iterator);
	return 1;
}

template <class t_key, class t_less, class t_allocator>
std::pair<typename t_counted_set<t_key, t_less, t_allocator>::const_iterator, bool>
t_counted_set<t_key, t_less, t_allocator>::insert(t_key const& key)
{
	std::pair<typename t_map::iterator, bool> result = m_map.insert(std::make_pair(key, 1));

	if (!result.second)
		++result.first->second;
	return std::make_pair(const_iterator(result.first), true);
}

#endif
