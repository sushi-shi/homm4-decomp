// A pointer to data that a cache holds. The cache keeps the data as long as such a pointer exists.
#ifndef CACHED_PTR_H
#define CACHED_PTR_H

#include "counted_object.h"
#include "counted_ptr.h"
#include "data_lock.h"
#include "uncopyable.h"

class t_cached_ptr_base;

class t_abstract_cache_base : public t_counted_object, private t_uncopyable
{
public:
	t_abstract_cache_base()
	{
	}

protected:
	friend class t_cached_ptr_base;

	virtual int  get_load_cost();
	virtual void add_reference() = 0;
	virtual void remove_reference() = 0;

	t_data_lock m_lock;
};

class t_cached_ptr_base
{
public:
	t_abstract_cache_base* get_cache() const
	{
		return m_cache;
	}

protected:
	void add_reference(t_abstract_cache_base* cache) const
	{
		if (cache != 0)
		{
			cache->m_lock.lock();
			cache->add_reference();
			cache->m_lock.unlock();
		}
	}
	void remove_reference(t_abstract_cache_base* cache) const
	{
		if (cache != 0)
		{
			cache->m_lock.lock();
			cache->remove_reference();
			cache->m_lock.unlock();
		}
	}

	t_counted_ptr<t_abstract_cache_base> m_cache;
};

template <class t_type>
class t_abstract_cache;

template <class t_type>
class t_cached_ptr : public t_cached_ptr_base
{
public:
	t_cached_ptr()
	{
		m_cache = 0;
		m_data = 0;
	}
	// VC6 takes the two constructors for one if this one stands after the copy constructor.
	template <class t_other>
	t_cached_ptr(t_cached_ptr<t_other> const& other)
	{
		m_data = other.get();
		m_cache = other.get_cache();
		add_reference(get_cache());
	}
	t_cached_ptr(t_cached_ptr const& other)
	{
		m_data = other.get();
		m_cache = other.get_cache();
		add_reference(get_cache());
	}
	~t_cached_ptr()
	{
		remove_reference(get_cache());
	}

	t_cached_ptr& operator=(t_cached_ptr const& other)
	{
		assign(other.get(), other);
		return *this;
	}

	t_type* get() const
	{
		return m_data;
	}
	t_type& operator*() const
	{
		return *m_data;
	}
	operator t_type*() const
	{
		return m_data;
	}
	t_type* operator->() const
	{
		return m_data;
	}
	bool operator==(t_type const* data) const
	{
		return m_data == data;
	}
	bool operator!=(t_type const* data) const
	{
		return m_data != data;
	}

private:
	friend class t_abstract_cache<t_type>;

	t_cached_ptr(t_type* data, t_abstract_cache_base* cache)
	{
		m_data = data;
		m_cache = cache;
		add_reference(cache);
	}

	void assign(t_type* data, t_cached_ptr_base const& other)
	{
		t_abstract_cache_base* new_cache = other.get_cache();

		add_reference(new_cache);
		remove_reference(get_cache());
		m_cache = new_cache;
		m_data = data;
	}

	t_type* m_data;
};

#endif
