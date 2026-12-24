// A film that the Bink library plays into a bitmap.
//
// Partial: the functions that other units call and the size. The members are those that the constructor (0x0058d540),
// next_frame (0x0058d970) and cleanup (0x0058de30) use; what nobody has read yet has a neutral name.
#ifndef BINK_WRAPPER_H
#define BINK_WRAPPER_H

#include <string>

#include "counted_ptr.h"
#include "abstract_bitmap.h"
#include "owned_ptr.h"

struct BINK;

class t_bink_wrapper
{
public:
	t_bink_wrapper();
	virtual ~t_bink_wrapper();

	unsigned int get_total_time(); // in milliseconds
	void         pause();

protected:
	BINK*                                      m_bink;
	std::string                                m_unknown_08;
	int                                        m_unknown_18;
	std::string                                m_unknown_1c;
	t_owned_ptr<t_memory_bitmap<unsigned short> > m_bitmap;
	std::string                                m_unknown_30;
	t_counted_ptr<t_counted_object>            m_unknown_40;
	bool                                       m_is_finished;
	bool                                       m_is_new_frame;
	bool                                       m_unknown_46;
	t_counted_ptr<t_counted_object>            m_unknown_48;
	int                                        m_unknown_4c;
	int                                        m_unknown_50;
	bool                                       m_unknown_54;
};

#endif
