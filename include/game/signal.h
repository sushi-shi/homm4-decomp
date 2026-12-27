// An event that one thread sets and another waits for.
#ifndef SIGNAL_H
#define SIGNAL_H

#include "fixed_ints.h"
#include "owned_ptr.h"

class t_signal
{
public:
	t_signal();
	~t_signal();

	void set();
	bool wait();
	bool wait(i32 milliseconds);
	bool wait_for_message(i32 milliseconds);

private:
	struct t_data;

	t_owned_ptr<t_data> m_data;
};

#endif
