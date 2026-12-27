// Which cells of a preset battlefield can be walked on.
#ifndef BATTLEFIELD_PASSABLITY_MAP_H
#define BATTLEFIELD_PASSABLITY_MAP_H

#include <streambuf>

#include "fixed_ints.h"
#include "counted_object.h"
#include "isometric_map.h"

class t_progress_handler;

class t_battlefield_passablity_map : public t_isometric_map<i8>, public t_counted_object
{
public:
	t_battlefield_passablity_map();
	t_battlefield_passablity_map(i32 size, i32 tile_height, t_screen_point const& view_size, i8 const& value);
	virtual ~t_battlefield_passablity_map();

	void read(std::streambuf& stream, i32 version);
	void write(std::streambuf& stream, t_progress_handler* handler);
};

#endif
