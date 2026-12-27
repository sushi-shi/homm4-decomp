// The base of objects that count the t_counted_ptr that point at them, and die with the last one.
#ifndef COUNTED_OBJECT_H
#define COUNTED_OBJECT_H

#include "fixed_ints.h"

class t_counted_ptr_base;

class t_counted_object
{
public:
	t_counted_object()
	{
		m_reference_count = 0;
	}
	// The pointers to the original do not point at the copy.
	t_counted_object(t_counted_object const&)
	{
		m_reference_count = 0;
	}
	virtual ~t_counted_object()
	{
	}

	t_counted_object& operator=(t_counted_object const&)
	{
		return *this;
	}

private:
	friend class t_counted_ptr_base;

	// The pointer asks whether it is null before it calls these: the original asked `this` here, which a newer compiler
	// may take for never null.
	void add_reference() const
	{
		m_reference_count++;
	}
	void remove_reference() const
	{
		if (--m_reference_count == 0)
			delete this;
	}

	mutable i32 m_reference_count;
};

#endif
