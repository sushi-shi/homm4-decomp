// An image as it stands in the resource files, with colors of 24 bits.
#ifndef BITMAP_GROUP_24_H
#define BITMAP_GROUP_24_H

#include "bitmap_layer.h"
#include "screen_point.h"
#include "screen_rect.h"

#include <streambuf>
#include <vector>

class t_progress_handler;

class t_bitmap_group_24 : public std::vector<t_bitmap_layer_24>
{
public:
	t_screen_rect get_rect() const;
	void          offset(t_screen_point distance);
	bool          read(std::streambuf& stream, t_progress_handler* handler = 0);
	bool          write(std::streambuf& stream) const;
};

inline bool read(std::streambuf& stream, t_bitmap_group_24& group)
{
	return group.read(stream);
}

#endif
