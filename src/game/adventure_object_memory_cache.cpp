#include "precompiled.h"

#include "adventure_object_memory_cache.h"

#include "adventure_event_functions.h"
#include "adventure_map.h"
#include "adventure_object.h"
#include "adventure_object_global_id.h"
#include "streambuf_operators.h"

#include <assert.h>

static int const k_block_size = 200; // by which the buffer grows

t_adventure_object_memory_cache::t_adventure_object_memory_cache()
{
	m_data = NULL;
	m_unused_flag = false;
	m_use_count = 0;
}

VA(0x004fb730, 0x79)
t_adventure_object_memory_cache::~t_adventure_object_memory_cache()
{
	m_data = NULL;
}

t_counted_ptr<t_memory_buffer_counted> const& t_adventure_object_memory_cache::get_data_buffer()
{
	return m_data;
}

VA(0x004fb7b0, 0xae)
bool t_adventure_object_memory_cache::update_state(t_adventure_object* object)
{
	assert(object != NULL);
	m_data = NULL;
	m_data = t_adventure_event_functions::create_state_cahce_buffer(object);
	return true;
}

int t_adventure_object_memory_cache::increment()
{
	return ++m_use_count;
}

int t_adventure_object_memory_cache::decrement()
{
	return --m_use_count;
}

VA(0x004fb860, 0x124)
bool t_adventure_object_memory_cache::read(std::streambuf& stream)
{
	int size = get<unsigned long>(stream);

	if (size != 0)
	{
		if (m_data == NULL)
			m_data = new t_memory_buffer_counted(k_block_size);
		m_data->read(stream);
	}
	m_unused_flag = get<bool>(stream);
	return true;
}

VA(0x004fb990, 0xcb)
bool t_adventure_object_memory_cache::write(std::streambuf& stream)
{
	if (m_data.get() != NULL)
	{
		put<unsigned long>(stream, 1);
		m_data->write(stream);
	}
	else
		put<unsigned long>(stream, 0);
	put<bool>(stream, m_unused_flag);
	return true;
}

VA(0x004fba60, 0x7d)
t_adventure_object_memory_cache_refrence::t_adventure_object_memory_cache_refrence()
{
	m_cache = NULL;
	m_cache_manager = NULL;
	m_global_id_for_cache = k_no_global_id;
}

VA(0x004fbae0, 0x16f)
t_adventure_object_memory_cache_refrence::~t_adventure_object_memory_cache_refrence()
{
	if (m_cache != NULL && m_cache_manager != NULL)
	{
		if (m_cache->decrement() <= 0)
			m_cache_manager->remove(m_global_id_for_cache);
	}
	m_cache = NULL;
	m_cache_manager = NULL;
	m_global_id_for_cache = k_no_global_id;
}

VA(0x004fbc50, 0x34)
void t_adventure_object_memory_cache_refrence::set_adventure_manager_for_memory_cache(t_adventure_map* map)
{
	assert(map != NULL);
	m_cache_manager = map->get_cache_manager();
}

VA(0x004fbc90, 0x40)
void t_adventure_object_memory_cache_refrence::set_cache_for_memory_cache(t_adventure_object_memory_cache* cache)
{
	if (m_cache != NULL)
		m_cache->decrement();
	m_cache = cache;
	if (m_cache != NULL)
		m_cache->increment();
}

void t_adventure_object_memory_cache_refrence::set_global_id_for_memory_cache(unsigned int global_id)
{
	m_global_id_for_cache = global_id;
}

VA(0x004fbcd0, 0xe0)
t_adventure_object_cache_manager::t_adventure_object_cache_manager()
{
}

VA(0x004fbdd0, 0x120)
t_adventure_object_cache_manager::~t_adventure_object_cache_manager()
{
	unsigned int count = m_caches.size(); // Dead in retail (never read)
}

VA(0x004fbef0, 0xad)
bool t_adventure_object_cache_manager::attach_adv_objects_to_their_cache(t_adventure_map* map)
{
	assert(map != NULL);

	t_cache_map::const_iterator cache;

	for (cache = m_caches.begin(); cache != m_caches.end(); cache++)
	{
		t_adventure_object* object = map->get_adventure_object_with_gid(cache->first);

		if (object == NULL)
			continue;
		object->set_global_id_for_memory_cache(object->get_global_id());
		object->set_cache_for_memory_cache(cache->second);
		object->set_adventure_manager_for_memory_cache(map);
	}
	return true;
}

VA(0x004fbfa0, 0x52)
bool t_adventure_object_cache_manager::is_empty(unsigned int const& global_id)
{
	if (m_caches.find(global_id) == m_caches.end())
		return true;
	return false;
}

VA(0x004fc000, 0x2a3)
void t_adventure_object_cache_manager::insert(t_adventure_object* object)
{
	unsigned int global_id = object->get_global_id();

	if (is_empty(global_id) == true)
	{
		t_counted_ptr<t_adventure_object_memory_cache> cache = new t_adventure_object_memory_cache;

		m_caches[global_id] = cache;
		object->set_global_id_for_memory_cache(global_id);
		object->set_cache_for_memory_cache(cache);
		object->set_adventure_manager_for_memory_cache(object->get_map());
		cache->update_state(object);
	}
	else
	{
		t_counted_ptr<t_adventure_object_memory_cache> cache = m_caches[global_id];

		object->set_global_id_for_memory_cache(global_id);
		object->set_cache_for_memory_cache(cache);
		object->set_adventure_manager_for_memory_cache(object->get_map());
	}
}

void t_adventure_object_cache_manager::remove(t_adventure_object* object)
{
	unsigned int global_id = object->get_global_id();

	remove(global_id);
}

void t_adventure_object_cache_manager::remove(unsigned int global_id)
{
	if (is_empty(global_id) == true)
		return;
	m_caches[global_id] = NULL;
	m_caches.erase(global_id);
}

VA(0x004fc2b0, 0x6c)
void t_adventure_object_cache_manager::update(t_adventure_object* object)
{
	unsigned int global_id = object->get_global_id();

	if (is_empty(global_id) == true)
		return;
	m_caches[global_id]->update_state(object);
}

VA(0x004fc320, 0x6c)
t_adventure_object_memory_cache* t_adventure_object_cache_manager::get_memory_cache(t_adventure_object* object)
{
	unsigned int global_id = object->get_global_id();

	if (is_empty(global_id) == true)
		return NULL;
	return m_caches[global_id];
}

VA(0x004fc390, 0x1ca)
bool t_adventure_object_cache_manager::read(std::streambuf& stream)
{
	m_caches.clear();

	int count = get<unsigned long>(stream);
	int i;

	for (i = 0; i < count; i++)
	{
		t_counted_ptr<t_adventure_object_memory_cache> cache = new t_adventure_object_memory_cache;
		unsigned int                                   global_id = k_no_global_id;

		global_id = read_adventure_global_id(stream);

		if (!cache->read(stream))
			return false;
		m_caches[global_id] = cache;
	}
	return true;
}

VA(0x004fc560, 0xad)
bool t_adventure_object_cache_manager::write(std::streambuf& stream)
{
	unsigned int count = m_caches.size();

	put<unsigned long>(stream, count);

	t_cache_map::const_iterator cache;

	for (cache = m_caches.begin(); cache != m_caches.end(); cache++)
	{
		write_adventure_global_id(stream, cache->first);
		if (!cache->second->write(stream))
			return false;
	}
	return true;
}
