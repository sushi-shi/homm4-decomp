// An array of a fixed size whose elements are constructed one by one, as those of std::vector.
#ifndef STATIC_VECTOR_H
#define STATIC_VECTOR_H

#include <algorithm>
#include <new>
#include <stddef.h>

template <class t_type, int t_size>
class t_static_vector
{
public:
	typedef t_type&       reference;
	typedef t_type const& const_reference;
	typedef t_type*       iterator;
	typedef t_type const* const_iterator;

	t_static_vector()
	{
		iterator element = begin() + 1;

		try
		{
			for (; element != end(); element++)
				new (element) t_type;
		}
		catch (...)
		{
			while (element != begin() + 1)
			{
				element--;
				element->~t_type();
			}
			throw;
		}
	}
	explicit t_static_vector(t_type const& value)
		: m_first(value)
	{
		iterator element = begin() + 1;

		try
		{
			for (; element != end(); element++)
				new (element) t_type(value);
		}
		catch (...)
		{
			while (element != begin() + 1)
			{
				element--;
				element->~t_type();
			}
			throw;
		}
	}
	t_static_vector(t_static_vector const& other)
		: m_first(other.m_first)
	{
		const_iterator source = other.begin() + 1;
		iterator       element = begin() + 1;

		try
		{
			for (; element != end(); element++)
				new (element) t_type(*source++);
		}
		catch (...)
		{
			while (element != begin() + 1)
			{
				element--;
				element->~t_type();
			}
			throw;
		}
	}
	~t_static_vector()
	{
		iterator element = end();

		while (element != begin() + 1)
		{
			element--;
			element->~t_type();
		}
	}

	t_static_vector const& operator=(t_static_vector const& other)
	{
		if (this != &other)
			std::copy(other.begin(), other.end(), begin());
		return *this;
	}

	static size_t size()
	{
		return t_size;
	}

	iterator begin()
	{
		return &m_first;
	}
	const_iterator begin() const
	{
		return &m_first;
	}
	iterator end()
	{
		return &m_first + t_size;
	}
	const_iterator end() const
	{
		return &m_first + t_size;
	}

	reference operator[](size_t index)
	{
		return begin()[index];
	}
	const_reference operator[](size_t index) const
	{
		return begin()[index];
	}

private:
	t_type m_first;
	char   m_rest[(t_size - 1) * sizeof(t_type)];
};

#endif
