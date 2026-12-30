// The base of objects that count the t_counted_ptr that point at them, and die with the last one.
#ifndef COUNTED_OBJECT_H
#define COUNTED_OBJECT_H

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

	// Both may be called for a null pointer.
	void add_reference() const
	{
		if (this != NULL)
			m_reference_count++;
	}
	void remove_reference() const
	{
		if (this && --m_reference_count == 0)
			delete this;
	}

	mutable int m_reference_count;
}; // SIZE(t_counted_object, 0x8)

#endif
