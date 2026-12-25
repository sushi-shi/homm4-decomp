#include "precompiled.h"

#include "sequence_loader.h"

#include "va.h"

// Retail bug: nobody stops the thread before. Only the destructor of t_thread does, when the queue,
// the locks and the signal are gone already and the thread may still use them. It is nearly always
// asleep in the signal then, so it goes well.
VA(0x00840db0, 0x101)
t_sequence_loader::~t_sequence_loader()
{
}

VA(0x00840ec0, 0xc3)
void t_sequence_loader::add(t_abstract_cache<t_actor_sequence> const& cache)
{
	t_data_locker locker(m_queue_lock);

	m_queue.push_back(cache);
	m_signal.set();
}

VA(0x00840f90, 0xb7)
void t_sequence_loader::clear()
{
	t_data_locker queue_locker(m_queue_lock);
	t_data_locker loaded_locker(m_loaded_lock);

	m_queue.clear();
	m_loaded.clear();
}

VA(0x00841050, 0x1c2)
unsigned long t_sequence_loader::run()
{
	while (!stop_requested())
	{
		// Ten times a second it looks whether it should stop.
		if (m_signal.wait(100))
		{
			while (true)
			{
				t_abstract_cache<t_actor_sequence> cache;

				m_queue_lock.lock();
				if (m_queue.empty())
				{
					m_queue_lock.unlock();
					break;
				}
				cache = m_queue.front();
				m_queue.pop_front();
				m_queue_lock.unlock();

				t_cached_ptr<t_actor_sequence> loaded;

				loaded = cache.get();
				m_loaded_lock.lock();
				m_loaded.push_back(loaded);
				m_loaded_lock.unlock();
			}
		}
	}
	return 0;
}
