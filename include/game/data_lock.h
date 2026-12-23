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
};

#endif
