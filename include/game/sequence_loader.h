// A thread that loads the animations of the actors before they are needed.
#ifndef SEQUENCE_LOADER_H
#define SEQUENCE_LOADER_H

#include <list>

#include "fixed_ints.h"
#include "cached_ptr.h"
#include "data_lock.h"
#include "signal.h"
#include "thread.h"

class t_actor_sequence;

class t_sequence_loader : public t_thread
{
public:
	virtual ~t_sequence_loader();

	virtual u32 run();

	void add(t_abstract_cache<t_actor_sequence> const& cache);
	void clear(); // also forgets what is loaded

private:
	t_data_lock                                     m_queue_lock;
	std::list<t_abstract_cache<t_actor_sequence> >  m_queue;
	t_signal                                        m_signal;
	t_data_lock                                     m_loaded_lock;
	std::list<t_cached_ptr<t_actor_sequence> >      m_loaded; // as long as it is here, it stays in memory
};

#endif
