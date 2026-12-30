// An array of a fixed size whose elements are constructed one by one, as those of std::vector.
//
// Evidence: the debug build keeps no temporary for end() inside the try blocks of the constructors,
// so end() was declared throw(); and it uses the constructors, the destructor and operator= one
// round later than the other members, so they stood outside the class.
#ifndef STATIC_VECTOR_H
#define STATIC_VECTOR_H

#include <algorithm>
#include <new>
#include <stddef.h>
#include <stdexcept>

template <class t_type, size_t t_size>
class t_static_vector
{
public:
	typedef t_type&       reference;
	typedef t_type const& const_reference;
	typedef t_type*       iterator;
	typedef t_type const* const_iterator;

	t_static_vector();
	explicit t_static_vector(t_type const& value);
	t_static_vector(t_static_vector const& other);
	~t_static_vector();

	t_static_vector const& operator=(t_static_vector const& other);

	static size_t size() throw()
	{
		return t_size;
	}

	iterator begin() throw()
	{
		return &m_first;
	}
	const_iterator begin() const throw()
	{
		return &m_first;
	}
	iterator end() throw()
	{
		return &m_first + t_size;
	}
	const_iterator end() const throw()
	{
		return &m_first + t_size;
	}

	reference operator[](size_t index) throw()
	{
		return begin()[index];
	}
	const_reference operator[](size_t index) const throw()
	{
		return begin()[index];
	}

	// Evidence: the campaign editor sets a built-in event of a garrison through it, at 0x0051bbc0.
	reference at(size_t index) // throws std::out_of_range
	{
		if (index >= t_size)
			throw_out_of_range();
		return begin()[index];
	}
	const_reference at(size_t index) const // throws std::out_of_range
	{
		if (index >= t_size)
			throw_out_of_range();
		return begin()[index];
	}

	bool operator==(t_static_vector const& other) const
	{
		return std::equal(begin(), end(), other.begin());
	}
	bool operator!=(t_static_vector const& other) const
	{
		return !(*this == other);
	}

private:
	void throw_out_of_range() const
	{
		throw std::out_of_range("Invalid t_static_vector subscript.");
	}

	t_type m_first;
	char   m_rest[(t_size - 1) * sizeof(t_type)];
};

template <class t_type, size_t t_size>
inline t_static_vector<t_type, t_size>::t_static_vector()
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

template <class t_type, size_t t_size>
inline t_static_vector<t_type, t_size>::t_static_vector(t_type const& value)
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

template <class t_type, size_t t_size>
inline t_static_vector<t_type, t_size>::t_static_vector(t_static_vector const& other)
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

template <class t_type, size_t t_size>
inline t_static_vector<t_type, t_size>::~t_static_vector()
{
	iterator element = end();

	while (element != begin() + 1)
	{
		element--;
		element->~t_type();
	}
}

template <class t_type, size_t t_size>
inline t_static_vector<t_type, t_size> const& t_static_vector<t_type, t_size>::operator=(t_static_vector const& other)
{
	if (this != &other)
		std::copy(other.begin(), other.end(), begin());
	return *this;
}

#endif
