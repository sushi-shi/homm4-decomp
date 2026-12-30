// Keeps for each adventure object the state in which it was last written, for
// the record of the events.
//
// Evidence: the debug map has the names, spelled as here. That adventure_object.h includes
// this header is what the numbers of the initializers say: every unit with an object of the
// map has the map of the caches.
#ifndef ADVENTURE_OBJECT_MEMORY_CACHE_H
#define ADVENTURE_OBJECT_MEMORY_CACHE_H

#include <map>
#include <streambuf>

#include "counted_object.h"
#include "counted_ptr.h"
#include "memory_buffer.h"

class t_adventure_map;
class t_adventure_object;

class t_adventure_object_memory_cache : public t_counted_object
{
public:
	t_adventure_object_memory_cache();
	virtual ~t_adventure_object_memory_cache();

	virtual bool read(std::streambuf& stream);
	virtual bool write(std::streambuf& stream);

	t_counted_ptr<t_memory_buffer_counted> const& get_data_buffer();
	int                                           decrement(); // the number of objects that use it
	int                                           increment();
	bool                                          update_state(t_adventure_object* object);

private:
	t_counted_ptr<t_memory_buffer_counted> m_data;
	bool                                   m_unused_flag; // read and saved, but always false: nothing sets or asks for it
	int                                    m_use_count;
}; // SIZE(t_adventure_object_memory_cache, 0x14)

class t_adventure_object_cache_manager : public t_counted_object
{
public:
	t_adventure_object_cache_manager();
	virtual ~t_adventure_object_cache_manager();

	virtual bool read(std::streambuf& stream);
	virtual bool write(std::streambuf& stream);

	bool                             attach_adv_objects_to_their_cache(t_adventure_map* map);
	t_adventure_object_memory_cache* get_memory_cache(t_adventure_object* object); // NULL if it has none
	void                             insert(t_adventure_object* object);
	bool                             is_empty(unsigned int const& global_id); // no cache for this object
	void                             remove(t_adventure_object* object);
	void                             remove(unsigned int global_id);
	void                             update(t_adventure_object* object);

private:
	typedef std::map<unsigned int, t_counted_ptr<t_adventure_object_memory_cache> > t_cache_map;

	t_cache_map m_caches; // by the global number of the object
}; // SIZE(t_adventure_object_cache_manager, 0x18)

// The reference of an object to its last recorded state: a base class of t_adventure_object.
//
// Evidence: 0x004fbc50 and 0x004fbc90 set the members, 0x004f25e0 copies them.
class t_adventure_object_memory_cache_refrence
{
public:
	t_adventure_object_memory_cache_refrence();
	virtual ~t_adventure_object_memory_cache_refrence();

	void set_adventure_manager_for_memory_cache(t_adventure_map* map);
	void set_cache_for_memory_cache(t_adventure_object_memory_cache* cache);
	void set_global_id_for_memory_cache(unsigned int global_id);

private:
	t_counted_ptr<t_adventure_object_memory_cache>  m_cache;
	t_counted_ptr<t_adventure_object_cache_manager> m_cache_manager;
	unsigned int                                    m_global_id_for_cache;
}; // SIZE(t_adventure_object_memory_cache_refrence, 0x10)

#endif
