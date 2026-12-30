// An image: a number of layers with names, sorted by name.
#ifndef BITMAP_GROUP_H
#define BITMAP_GROUP_H

#include "bitmap_layer.h"
#include "resource_traits.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "shared_ptr.h"

#include <streambuf>
#include <string>
#include <vector>

class t_progress_handler;

// An image as it stands in the resource files, with colors of 24 bits.
class t_bitmap_group_24 : public std::vector<t_bitmap_layer_24>
{
public:
	t_screen_rect get_rect() const;
	void          offset(t_screen_point distance);
	bool          read(std::streambuf& stream, t_progress_handler* handler = NULL);
	bool          write(std::streambuf& stream) const;
};

inline bool read(std::streambuf& stream, t_bitmap_group_24& group)
{
	return group.read(stream);
}

class t_bitmap_group_base : public std::vector<t_shared_ptr<t_bitmap_layer> >
{
};

class t_bitmap_group : public t_bitmap_group_base
{
public:
	t_bitmap_group()
	{
	}
	t_bitmap_group(t_bitmap_group_24 const& group);
	virtual ~t_bitmap_group();

	// The layer with that name, without regard to case, or NULL.
	t_bitmap_layer*       find(std::string const& name);
	t_bitmap_layer const* find(std::string const& name) const;
	// The same, or end().
	iterator              find_iterator(std::string const& name);
	const_iterator        find_iterator(std::string const& name) const;
	// The greatest of the layers. An image whose layers do not all have the same
	// rectangle has at least 1.
	int                   get_alpha_depth() const;
	t_screen_rect         get_rect() const;
	void                  offset(t_screen_point distance);
	void                  push_back(t_bitmap_layer* layer)
	{
		t_bitmap_group_base::push_back(layer);
	}

	t_bitmap_layer& operator[](int index)
	{
		return *begin()[index];
	}
	t_bitmap_layer const& operator[](int index) const
	{
		return *begin()[index];
	}
}; // SIZE(t_bitmap_group, 0x14)

template <>
class t_resource_traits<t_bitmap_group_24>
{
public:
	static char const prefix[];
	static char const extension[];
};

#endif
