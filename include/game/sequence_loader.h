// A thread that loads the animations of the actors before they are needed.
//
// Evidence: partial. The constructor of t_battlefield (0x00560150) builds one in place and shows the layout; the names of the
// members are guesses.
#ifndef SEQUENCE_LOADER_H
#define SEQUENCE_LOADER_H

#include <list>

#include "cached_ptr.h"
#include "data_lock.h"
#include "signal.h"
#include "thread.h"

class t_actor_sequence;

class t_sequence_loader : public t_thread
{
public:
	t_sequence_loader()
	{
	}
	virtual ~t_sequence_loader();

	virtual unsigned long run();

	void add(t_abstract_cache<t_actor_sequence> const& cache);
	void clear();

private:
	t_data_lock                                     m_queue_lock;
	std::list<t_abstract_cache<t_actor_sequence> >  m_queue;
	t_signal                                        m_signal;
	t_data_lock                                     m_loaded_lock;
	std::list<t_cached_ptr<t_actor_sequence> >      m_loaded;
};

#endif
