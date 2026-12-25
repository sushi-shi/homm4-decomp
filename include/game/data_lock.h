// Keeps two threads from using the same data at once.
#ifndef DATA_LOCK_H
#define DATA_LOCK_H

#include "owned_ptr.h"

class t_data_lock
{
public:
	t_data_lock();
	~t_data_lock();

	void lock();
	void unlock();

private:
	struct t_data;

	t_owned_ptr<t_data> m_data;
}; // SIZE(t_data_lock, 0x4)

// Holds a lock as long as it lives.
class t_data_locker
{
public:
	t_data_locker(t_data_lock& lock)
		: m_lock(lock)
	{
		m_lock.lock();
	}
	~t_data_locker()
	{
		m_lock.unlock();
	}

private:
	t_data_lock& m_lock;
};

#endif
