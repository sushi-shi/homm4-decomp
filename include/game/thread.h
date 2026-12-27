// A thread of the game. The derived class says what it does.
#ifndef THREAD_H
#define THREAD_H

#include "fixed_ints.h"
#include "owned_ptr.h"

class t_thread
{
public:
	t_thread();
	virtual ~t_thread();

	virtual u32 run() = 0;

	u32           get_exit_code() const;
	bool          is_running() const;
	void          start();
	void          stop(bool wait);
	void          wait_to_end();

protected:
	bool stop_requested() const;

private:
	struct t_data;

	t_owned_ptr<t_data> m_data;
};

#endif
