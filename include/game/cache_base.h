// The base of what a cache keeps in memory. An object that is no longer used goes to the free list,
// and stays there until it is used again or the memory is needed for something else.
#ifndef CACHE_BASE_H
#define CACHE_BASE_H

#include "uncopyable.h"

#include <list>

class t_cache_base_list;

class t_cache_base : public t_uncopyable
{
public:
	t_cache_base();
	virtual ~t_cache_base();

	// Releases the objects that have been unused for the longest time while there
	// are too many of them.
	static void check_memory();

protected:
	friend class t_cache_base_list;

	void add_reference()
	{
		if (m_reference_count == 0)
			remove_from_free_list();
		m_reference_count++;
	}
	void remove_reference()
	{
		if (!m_is_destroyed && --m_reference_count == 0)
			add_to_free_list();
	}

	void         add_to_free_list();
	virtual int  get_size() = 0;
	virtual void release_memory() = 0;
	void         remove_from_free_list();

	int                                m_size; // when the object was added to the free list
	bool                               m_is_destroyed;
	std::list<t_cache_base*>::iterator m_position; // in the free list; NULL while the object is in use
	int                                m_reference_count;
}; // SIZE(t_cache_base, 0x14)

#endif
