#include "precompiled.h"

#include "null_grail_data_source.h"
#include "va.h"

VA(0x007c5f10, 0x33)
t_null_grail_data_source& t_null_grail_data_source::get()
{
	DATA(0x00ac08a8)
	static t_null_grail_data_source s_null_grail_data_source;

	return s_null_grail_data_source;
}
