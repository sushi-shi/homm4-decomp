// A vector of flags with a byte for each, whose elements have addresses. That is what std::vector<bool>
// was in the library of Visual C++ 6.0, with pointers as iterators. The standard one packs eight flags
// into a byte.
#ifndef BOOL_VECTOR_H
#define BOOL_VECTOR_H

#include <algorithm>
#include <memory>
#include <vector>

#include "fixed_ints.h"

class t_bool_vector
{
public:
	typedef bool*       iterator;
	typedef bool const* const_iterator;

	t_bool_vector()
		: m_size(0), m_capacity(0)
	{
	}
	explicit t_bool_vector(i32 count, bool value = false)
		: m_size(0), m_capacity(0)
	{
		resize(count, value);
	}
	t_bool_vector(t_bool_vector const& other)
		: m_size(0), m_capacity(0)
	{
		*this = other;
	}
	t_bool_vector& operator=(t_bool_vector const& other)
	{
		if (this != &other)
		{
			m_size = 0;
			resize(other.m_size);
			std::copy(other.begin(), other.end(), begin());
		}
		return *this;
	}

	bool* begin()
	{
		return m_flags.get();
	}
	bool const* begin() const
	{
		return m_flags.get();
	}
	bool* end()
	{
		return m_flags.get() + m_size;
	}
	bool const* end() const
	{
		return m_flags.get() + m_size;
	}
	i32 size() const
	{
		return m_size;
	}
	bool empty() const
	{
		return m_size == 0;
	}
	bool& operator[](i32 index)
	{
		return m_flags[index];
	}
	bool const& operator[](i32 index) const
	{
		return m_flags[index];
	}
	void clear()
	{
		m_size = 0;
	}
	void erase(bool* position)
	{
		std::copy(position + 1, end(), position);
		m_size--;
	}
	void reserve(i32 count)
	{
		i32 size = m_size;

		if (count > size)
		{
			resize(count);
			m_size = size;
		}
	}
	// New elements get the value, the others keep theirs.
	void resize(i32 count, bool value = false)
	{
		if (count > m_capacity)
		{
			i32                     capacity = std::max(count, m_capacity * 2);
			std::unique_ptr<bool[]> flags(new bool[capacity]);

			std::copy(begin(), end(), flags.get());
			m_flags.swap(flags);
			m_capacity = capacity;
		}
		if (count > m_size)
			std::fill(begin() + m_size, begin() + count, value);
		m_size = count;
	}
	void push_back(bool value)
	{
		resize(m_size + 1, value);
	}
	void insert(bool* position, i32 count, bool value)
	{
		i32 index = position - begin();

		resize(m_size + count);
		std::copy_backward(begin() + index, end() - count, end());
		std::fill(begin() + index, begin() + index + count, value);
	}

private:
	std::unique_ptr<bool[]> m_flags;
	i32                     m_size;
	i32                     m_capacity;
};

// The vector of a template that is also used with bool and refers to its elements.
template <class t_type>
struct t_vector_with_addresses
{
	typedef std::vector<t_type> t_vector;
};

template <>
struct t_vector_with_addresses<bool>
{
	typedef t_bool_vector t_vector;
};

#endif
