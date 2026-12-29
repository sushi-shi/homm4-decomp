// A cache: a pointer to data that is made when it is needed, and may leave the memory again when
// nothing uses it. And a pointer to the data that a cache holds; the cache keeps the data as long
// as such a pointer exists.
//
// t_abstract_cache is what the game passes around; it counts the references to a
// t_abstract_cache_data. The classes derived from t_abstract_cache_data know how to make the data:
// they read a file or change the data of another cache.
//
// Evidence: the assert of get with the path of this header is in the debug map, and get has the
// size and the calls of the debug build with it. The members of the templates are defined behind
// their classes: the executable has get and the constructor of t_conversion_cache behind all
// members that a class has to have, together with the function templates. t_abstract_cache_base has
// no constructor of its own: adv_actor_model_cache has it behind the class that needs it.
#ifndef CACHED_PTR_H
#define CACHED_PTR_H

#include <assert.h>

#include "counted_object.h"
#include "counted_ptr.h"
#include "data_lock.h"
#include "uncopyable.h"

class t_cached_ptr_base;
class t_progress_handler;

class t_abstract_cache_base : public t_counted_object, private t_uncopyable
{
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
		if (cache != NULL)
		{
			cache->m_lock.lock();
			cache->add_reference();
			cache->m_lock.unlock();
		}
	}
	void remove_reference(t_abstract_cache_base* cache) const
	{
		if (cache != NULL)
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
private:
	t_cached_ptr(t_type* data, t_abstract_cache_base* cache);

	void assign(t_type* data, t_cached_ptr_base const& other);

public:
	t_cached_ptr();
	// It must stand before the copy constructor, or VC6 takes the two for one.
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
	~t_cached_ptr();

	t_type* get() const;
	operator t_type*() const;
	t_type*       operator->() const;
	t_type&       operator*() const;
	t_cached_ptr& operator=(t_cached_ptr const& other);
	bool          operator==(t_type const* data) const;
	bool          operator!=(t_type const* data) const;

private:
	friend class t_abstract_cache<t_type>;

	t_type* m_data;
};

template <class t_type>
t_cached_ptr<t_type>::t_cached_ptr()
{
	m_cache = NULL;
	m_data = NULL;
}

template <class t_type>
t_cached_ptr<t_type>::~t_cached_ptr()
{
	remove_reference(m_cache);
}

template <class t_type>
t_cached_ptr<t_type>& t_cached_ptr<t_type>::operator=(t_cached_ptr const& other)
{
	assign(other.get(), other);
	return *this;
}

template <class t_type>
t_type* t_cached_ptr<t_type>::get() const
{
	return m_data;
}

template <class t_type>
t_type& t_cached_ptr<t_type>::operator*() const
{
	return *m_data;
}

template <class t_type>
t_cached_ptr<t_type>::operator t_type*() const
{
	return m_data;
}

template <class t_type>
t_type* t_cached_ptr<t_type>::operator->() const
{
	return m_data;
}

template <class t_type>
bool t_cached_ptr<t_type>::operator==(t_type const* data) const
{
	return m_data == data;
}

template <class t_type>
bool t_cached_ptr<t_type>::operator!=(t_type const* data) const
{
	return m_data != data;
}

template <class t_type>
t_cached_ptr<t_type>::t_cached_ptr(t_type* data, t_abstract_cache_base* cache)
{
	m_data = data;
	m_cache = cache;
	add_reference(cache);
}

template <class t_type>
void t_cached_ptr<t_type>::assign(t_type* data, t_cached_ptr_base const& other)
{
	t_abstract_cache_base* new_cache = other.get_cache();

	add_reference(new_cache);
	remove_reference(get_cache());
	m_cache = new_cache;
	m_data = data;
}

template <class t_type>
class t_abstract_cache_data : public t_abstract_cache_base
{
public:
	virtual ~t_abstract_cache_data();

protected:
	friend class t_abstract_cache<t_type>;

	virtual t_type* do_get(t_progress_handler* handler) = 0;
};

template <class t_type>
t_abstract_cache_data<t_type>::~t_abstract_cache_data()
{
}

template <class t_type>
class t_abstract_cache
{
public:
	t_abstract_cache();
	virtual ~t_abstract_cache();

	bool is_valid() const;
	// The pointer is NULL if the data cannot be made.
	t_cached_ptr<t_type> get(t_progress_handler* handler = NULL) const;
	int                  get_load_cost() const; // what get() adds to the progress of the handler

	bool operator==(t_abstract_cache const& other) const;

protected:
	t_abstract_cache(t_abstract_cache_data<t_type>* cache);

	void set(t_abstract_cache_data<t_type>* cache);

	t_counted_ptr<t_abstract_cache_data<t_type> > m_cache;
};

template <class t_type>
t_abstract_cache<t_type>::t_abstract_cache()
{
}

template <class t_type>
t_abstract_cache<t_type>::~t_abstract_cache()
{
}

template <class t_type>
int t_abstract_cache<t_type>::get_load_cost() const
{
	return m_cache->get_load_cost();
}

template <class t_type>
bool t_abstract_cache<t_type>::operator==(t_abstract_cache const& other) const
{
	return m_cache == other.m_cache;
}

template <class t_type>
bool t_abstract_cache<t_type>::is_valid() const
{
	return m_cache != NULL;
}

template <class t_type>
t_abstract_cache<t_type>::t_abstract_cache(t_abstract_cache_data<t_type>* cache)
	: m_cache(cache)
{
}

template <class t_type>
void t_abstract_cache<t_type>::set(t_abstract_cache_data<t_type>* cache)
{
	m_cache = cache;
}

template <class t_type>
t_cached_ptr<t_type> t_abstract_cache<t_type>::get(t_progress_handler* handler) const
{
	assert(m_cache != NULL);
	m_cache->m_lock.lock();
	m_cache->add_reference();

	t_type*                        data = m_cache->do_get(handler);
	t_abstract_cache_data<t_type>* cache = data != NULL ? m_cache : NULL;
	t_cached_ptr<t_type>           result(data, cache);

	m_cache->remove_reference();
	m_cache->m_lock.unlock();
	return result;
}

#endif
