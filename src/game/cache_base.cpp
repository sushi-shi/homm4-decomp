#include "precompiled.h"

#include "cache_base.h"

#include "data_lock.h"
#include "memory_manager.h"
#include "va.h"

#include <assert.h>

namespace
{

unsigned long const k_minimum_free_list_size = 2000 * 1024;

// How many bytes the unused objects may keep.
DATA(0x00aa5ac0)
static unsigned long g_maximum_size = get_total_physical_memory() / 8 < k_minimum_free_list_size
	? k_minimum_free_list_size
	: get_total_physical_memory() / 8;

DATA(0x00aa5ac4)
unsigned int g_free_list_cache_size = 0;

DATA(0x00aa5ac8)
bool g_list_destroyed = false;

} // namespace

class t_cache_base_list : public std::list<t_cache_base*>
{
public:
	t_cache_base_list()
	{
	}
	~t_cache_base_list();

	void lock()
	{
		m_lock.lock();
	}
	void unlock()
	{
		m_lock.unlock();
	}

private:
	t_data_lock m_lock;
};

VA(0x005a7ea0, 0xb3)
t_cache_base_list::~t_cache_base_list()
{
	iterator position = begin();

	while (position != end())
	{
		(*position)->m_position = 0;
		(*position)->release_memory();
		position++;
	}
	g_list_destroyed = true;
}

namespace
{

inline t_cache_base_list& get_free_list()
{
	DATA(0x00ad4010)
	static t_cache_base_list g_free_list;

	return g_free_list;
}

} // namespace

VA(0x005a7f60, 0x17)
t_cache_base::t_cache_base()
{
	m_reference_count = 0;
	m_is_destroyed = false;
	m_position = 0;
	m_size = 0;
}

VA(0x005a80b0, 0x9f)
t_cache_base::~t_cache_base()
{
	remove_from_free_list();
	m_is_destroyed = true;
}

VA(0x005a8150, 0xcc)
void t_cache_base::check_memory()
{
	if (g_free_list_cache_size < g_maximum_size)
		return;

	t_cache_base_list& free_list = get_free_list();

	free_list.lock();
	while (!free_list.empty() && g_free_list_cache_size > g_maximum_size)
	{
		t_cache_base* object = free_list.back();

		free_list.pop_back();
		object->m_position = 0;
		g_free_list_cache_size -= object->get_size();
		object->release_memory();
	}
	free_list.unlock();
}

VA(0x005a8220, 0xce)
void t_cache_base::add_to_free_list()
{
	assert(m_position == 0);

	if (g_list_destroyed)
		return;

	t_cache_base_list& free_list = get_free_list();

	free_list.lock();
	free_list.push_front(this);
	m_position = free_list.begin();
	m_size = get_size();
	g_free_list_cache_size += m_size;
	free_list.unlock();
}

VA(0x005a82f0, 0x97)
void t_cache_base::remove_from_free_list()
{
	if (g_list_destroyed)
		return;

	t_cache_base_list& free_list = get_free_list();

	free_list.lock();
	if (m_position != 0)
	{
		free_list.erase(m_position);
		m_position = 0;
		g_free_list_cache_size -= m_size;
	}
	free_list.unlock();
}
