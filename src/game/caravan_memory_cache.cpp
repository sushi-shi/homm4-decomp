#include "precompiled.h"

#include "caravan_memory_cache.h"

#include "adventure_map.h"
#include "caravan.h"
#include "caravan_set.h"
#include "streambuf_operators.h"

static int const k_version = 0;

t_caravan_memory_cache::t_caravan_memory_cache()
{
	m_data = NULL;
}

VA(0x005b8650, 0x57)
t_caravan_memory_cache::~t_caravan_memory_cache()
{
}

VA(0x005b86b0, 0xd5)
bool t_caravan_memory_cache::update_state(t_caravan* caravan)
{
	m_data = new t_memory_buffer_counted(k_caravan_block_size);
	if (!caravan->write(*m_data))
		return false;
	m_data->compact();
	m_version = t_caravan::get_caravan_version();
	return true;
}

// Evidence: folded with t_adventure_object_memory_cache::get_data_buffer.
t_counted_ptr<t_memory_buffer_counted> const& t_caravan_memory_cache::get_data_buffer()
{
	return m_data;
}

VA(0x005b8790, 0x5)
unsigned short t_caravan_memory_cache::get_version() const
{
	return m_version;
}

bool t_caravan_memory_cache::read(std::streambuf& stream)
{
	bool has_data = get<bool>(stream);

	if (has_data)
	{
		m_data = new t_memory_buffer_counted(k_caravan_block_size);
		if (!m_data->read(stream))
			return false;
		m_version = get<unsigned short>(stream);
	}
	else
		m_data = NULL;
	return true;
}

bool t_caravan_memory_cache::write(std::streambuf& stream)
{
	if (m_data == NULL)
		put<bool>(stream, false);
	else
	{
		put<bool>(stream, true);
		if (!m_data->write(stream))
			return false;
		put(stream, m_version);
	}
	return true;
}

VA(0x005b87a0, 0xe0)
t_caravan_cache_manager::t_caravan_cache_manager()
{
}

VA(0x005b88a0, 0x120)
t_caravan_cache_manager::~t_caravan_cache_manager()
{
}

VA(0x005b89c0, 0x68)
bool t_caravan_cache_manager::attach_caravans_to_their_cache(t_adventure_map* map)
{
	t_caravan_set&          caravans = map->get_caravans();
	t_caravan_set::iterator caravan;

	for (caravan = caravans.begin(); caravan != caravans.end(); caravan++)
		insert(*caravan);
	return true;
}

VA(0x005b8a30, 0x6d)
t_caravan_memory_cache* t_caravan_cache_manager::get_memory_cache(t_caravan* caravan)
{
	if (caravan == NULL)
		return NULL;

	t_cache_map::iterator cache = m_caches.find(caravan->get_id());

	if (cache == m_caches.end())
		return NULL;
	return cache->second;
}

VA(0x005b8aa0, 0x163)
void t_caravan_cache_manager::insert(t_caravan* caravan)
{
	unsigned long           id = caravan->get_id();
	t_cache_map::value_type value(id, new t_caravan_memory_cache);
	t_caravan_memory_cache* cache = m_caches.insert(value).first->second;

	cache->update_state(caravan);
}

VA(0x005b8c10, 0x108)
void t_caravan_cache_manager::remove(t_caravan* caravan)
{
	m_caches.erase(caravan->get_id());
}

VA(0x005b8d20, 0x7b)
void t_caravan_cache_manager::update(t_caravan* caravan)
{
	t_caravan_memory_cache* cache = get_memory_cache(caravan);

	if (cache != NULL)
		cache->update_state(caravan);
	else
		insert(caravan);
}

VA(0x005b8da0, 0x2b1)
bool t_caravan_cache_manager::read(std::streambuf& stream)
{
	if (get<unsigned short>(stream) > k_version)
		return false;

	unsigned long count = get<unsigned long>(stream);

	while (count != 0)
	{
		unsigned long                         id = get<unsigned long>(stream);
		t_counted_ptr<t_caravan_memory_cache> cache = new t_caravan_memory_cache;

		if (!cache->read(stream))
			return false;

		t_cache_map::value_type value(id, cache);

		if (!m_caches.insert(value).second)
			return false;
		count--;
	}
	return true;
}

VA(0x005b9060, 0x195)
bool t_caravan_cache_manager::write(std::streambuf& stream)
{
	put<unsigned short>(stream, k_version);
	put<unsigned long>(stream, m_caches.size());
	for (t_cache_map::const_iterator cache = m_caches.begin(); cache != m_caches.end(); cache++)
	{
		put(stream, cache->first);
		if (!cache->second->write(stream))
			return false;
	}
	return true;
}
