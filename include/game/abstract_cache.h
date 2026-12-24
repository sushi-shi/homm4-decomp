// A cache: a pointer to data that is made when it is needed, and may leave the memory again when nothing uses it.
//
// t_abstract_cache is what the game passes around; it counts the references to a t_abstract_cache_data. The classes derived
// from t_abstract_cache_data know how to make the data: they read a file or change the data of another cache.
#ifndef ABSTRACT_CACHE_H
#define ABSTRACT_CACHE_H

#include "cached_ptr.h"
#include "counted_ptr.h"

class t_progress_handler;

template <class t_type>
class t_abstract_cache;

template <class t_type>
class t_abstract_cache_data : public t_abstract_cache_base
{
public:
	t_abstract_cache_data()
	{
	}
	virtual ~t_abstract_cache_data()
	{
	}

protected:
	friend class t_abstract_cache<t_type>;

	virtual t_type* do_get(t_progress_handler* handler) = 0;
};

template <class t_type>
class t_abstract_cache
{
public:
	t_abstract_cache()
	{
	}
	virtual ~t_abstract_cache()
	{
	}

	// The pointer is 0 if the data cannot be made.
	t_cached_ptr<t_type> get(t_progress_handler* handler = 0) const;

	bool operator==(t_abstract_cache const& other) const
	{
		return m_data == other.m_data;
	}
	bool is_valid() const
	{
		return m_data != 0;
	}

protected:
	t_abstract_cache(t_abstract_cache_data<t_type>* data)
		: m_data(data)
	{
	}

	void set(t_abstract_cache_data<t_type>* data)
	{
		m_data = data;
	}

	t_counted_ptr<t_abstract_cache_data<t_type> > m_data;
};

// Evidence: the debug build of 2002 first asks the data for its load cost and keeps the answer in a variable that nothing reads.
template <class t_type>
t_cached_ptr<t_type> t_abstract_cache<t_type>::get(t_progress_handler* handler) const
{
	m_data->m_lock.lock();
	m_data->add_reference();

	t_type*                        data = m_data->do_get(handler);
	t_abstract_cache_data<t_type>* cache = data != 0 ? m_data : 0;
	t_cached_ptr<t_type>           result(data, cache);

	m_data->remove_reference();
	m_data->m_lock.unlock();
	return result;
}

#endif
