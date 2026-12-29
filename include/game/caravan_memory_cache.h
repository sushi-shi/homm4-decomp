// Keeps for each caravan the state in which it was last written, for the record of the
// events. What adventure_object_memory_cache.h is for the objects, this is for the caravans,
// which are not objects of the map.
//
// Evidence: the names of the classes and their functions are those of homm4-symbols; the layout is
// that of the constructors (0x005b87a0, and inside 0x005b8aa0).
#ifndef CARAVAN_MEMORY_CACHE_H
#define CARAVAN_MEMORY_CACHE_H

#include <map>
#include <streambuf>

#include "counted_object.h"
#include "counted_ptr.h"
#include "memory_buffer.h"

class t_adventure_map;
class t_caravan;

class t_caravan_memory_cache : public t_counted_object
{
public:
	t_caravan_memory_cache();
	virtual ~t_caravan_memory_cache();

	t_counted_ptr<t_memory_buffer_counted> const& get_data_buffer();
	unsigned short                                get_version() const; // in which the state is written
	bool                                          read(std::streambuf& stream);
	bool                                          update_state(t_caravan* caravan);
	bool                                          write(std::streambuf& stream);

private:
	t_counted_ptr<t_memory_buffer_counted> m_data;
	unsigned short                         m_version;
}; // SIZE(t_caravan_memory_cache, 0x10)

class t_caravan_cache_manager : public t_counted_object
{
public:
	t_caravan_cache_manager();
	virtual ~t_caravan_cache_manager();

	bool                    attach_caravans_to_their_cache(t_adventure_map* map);
	t_caravan_memory_cache* get_memory_cache(t_caravan* caravan); // NULL if it has none
	void                    insert(t_caravan* caravan);
	bool                    read(std::streambuf& stream);
	void                    remove(t_caravan* caravan);
	void                    update(t_caravan* caravan);
	bool                    write(std::streambuf& stream);

private:
	typedef std::map<unsigned long, t_counted_ptr<t_caravan_memory_cache> > t_cache_map;

	t_cache_map m_caches; // by the number of the caravan
}; // SIZE(t_caravan_cache_manager, 0x18)

#endif
