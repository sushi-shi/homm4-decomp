#include "precompiled.h"

#include "sequence_loader.h"

// The original did not stop the thread here. Only the destructor of t_thread did, when the queue, the
// locks and the signal were gone already. There the thread was nearly always asleep and all went well.
// Here it wakes to look at the signal, and a fight that came out of a saved game ended with a crash.
t_sequence_loader::~t_sequence_loader()
{
	stop(true);
}

void t_sequence_loader::add(t_abstract_cache<t_actor_sequence> const& cache)
{
	t_data_locker locker(m_queue_lock);

	m_queue.push_back(cache);
	m_signal.set();
}

void t_sequence_loader::clear()
{
	t_data_locker queue_locker(m_queue_lock);
	t_data_locker loaded_locker(m_loaded_lock);

	m_queue.clear();
	m_loaded.clear();
}

u32 t_sequence_loader::run()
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
