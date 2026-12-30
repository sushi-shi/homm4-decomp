#include "precompiled.h"

#include "bitmap_group.h"

#include <algorithm>
#include <string.h>

#include "progress_handler.h"
#include "resource_traits.h"
#include "streambuf_operators.h"

DATA_AT(0x0097d640)
char const t_resource_traits<t_bitmap_group_24>::prefix[] = "layers";
DATA_AT(0x0097d648)
char const t_resource_traits<t_bitmap_group_24>::extension[] = "psd";

namespace
{

class t_find_operator
{
public:
	bool operator()(t_shared_ptr<t_bitmap_layer> const& layer, char const* name)
	{
		return stricmp(layer->get_name().c_str(), name) < 0;
	}
};

class t_sort_by_name
{
public:
	bool operator()(t_bitmap_layer_24 const& left, t_bitmap_layer_24 const& right)
	{
		return stricmp(left.get_name().c_str(), right.get_name().c_str()) < 0;
	}
};

}

// The first element that is not less than the key.
template <class t_iterator, class t_key, class t_compare>
t_iterator binary_find(t_iterator first, int count, t_key key, t_compare is_less)
{
	int high = count;
	int low = 0;

	while (true)
	{
		int middle = (low + high) >> 1;

		if (high <= low)
			return first + middle;
		if (is_less(first[middle], key))
			low = middle + 1;
		else
			high = middle;
	}
}

// Dead in retail (never called). Layers without a width do not count.
//
// Evidence: the debug build has these calls at these distances; width() could also be height().
t_screen_rect t_bitmap_group_24::get_rect() const
{
	const_iterator layer = begin();
	t_screen_rect  result(0, 0, 0, 0);

	while (layer != end())
	{
		if (result.width() == 0)
			result = layer->get_rect();
		else if (layer->get_rect().width() != 0)
			result = get_extent(result, layer->get_rect());
		layer++;
	}
	return result;
}

VA(0x0058e290, 0x49)
void t_bitmap_group_24::offset(t_screen_point distance)
{
	iterator layer = begin();

	while (layer != end())
	{
		layer->offset(distance);
		layer++;
	}
}

VA(0x0058e2e0, 0x223)
bool t_bitmap_group_24::read(std::streambuf& stream, t_progress_handler* handler)
{
	iterator layer;

	resize(get<unsigned short>(stream));
	if (handler != NULL)
		handler->increment(2);
	for (layer = begin(); layer != end(); layer++)
	{
		if (!layer->read(stream, handler))
			return false;
	}
	std::sort(begin(), end(), t_sort_by_name());
	return true;
}

// Dead in retail (never called).
bool t_bitmap_group_24::write(std::streambuf& stream) const
{
	const_iterator layer;

	put<unsigned short>(stream, size());
	for (layer = begin(); layer != end(); layer++)
	{
		if (!layer->write(stream))
			return false;
	}
	return true;
}

VA(0x0058e510, 0x1e5)
t_bitmap_group::t_bitmap_group(t_bitmap_group_24 const& group)
{
	t_bitmap_group_24::const_iterator layer;

	reserve(group.size());
	for (layer = group.begin(); layer != group.end(); layer++)
		push_back(new t_paletted_16_layer(*layer));
}

VA(0x0058e760, 0x6e)
t_bitmap_group::~t_bitmap_group()
{
}

VA(0x0058e7d0, 0x87)
t_screen_rect t_bitmap_group::get_rect() const
{
	const_iterator layer = begin();
	t_screen_rect  result = (*layer)->get_rect();

	while (layer != end())
	{
		result = get_extent(result, (*layer)->get_rect());
		layer++;
	}
	return result;
}

VA(0x0058e860, 0x49)
void t_bitmap_group::offset(t_screen_point distance)
{
	iterator layer = begin();

	while (layer != end())
	{
		(*layer)->offset(distance);
		layer++;
	}
}

VA(0x0058e8b0, 0x93)
int t_bitmap_group::get_alpha_depth() const
{
	int            result = 0;
	const_iterator layer = begin();
	t_screen_rect  rect = (*layer)->get_rect();

	while (layer != end())
	{
		if (result == 0 && (*layer)->get_rect() != rect)
			result = 1;
		if ((*layer)->get_alpha_depth() > result)
		{
			result = (*layer)->get_alpha_depth();
			if (result == k_alpha_bits)
				return k_alpha_bits;
		}
		layer++;
	}
	return result;
}

VA(0x0058e950, 0xdb)
t_bitmap_layer* t_bitmap_group::find(std::string const& name)
{
	iterator layer = binary_find(begin(), size(), name.c_str(), t_find_operator());

	if (layer == end())
		return NULL;
	if (stricmp((*layer)->get_name().c_str(), name.c_str()) == 0)
		return layer->get();
	return NULL;
}

// Evidence: folded with the one above.
t_bitmap_layer const* t_bitmap_group::find(std::string const& name) const
{
	const_iterator layer = binary_find(begin(), size(), name.c_str(), t_find_operator());

	if (layer == end())
		return NULL;
	if (stricmp((*layer)->get_name().c_str(), name.c_str()) == 0)
		return layer->get();
	return NULL;
}

VA(0x0058ea30, 0xdc)
t_bitmap_group::iterator t_bitmap_group::find_iterator(std::string const& name)
{
	iterator layer = binary_find(begin(), size(), name.c_str(), t_find_operator());

	if (layer == end())
		return layer;
	if (stricmp((*layer)->get_name().c_str(), name.c_str()) == 0)
		return layer;
	return end();
}

// Dead in retail (never called).
t_bitmap_group::const_iterator t_bitmap_group::find_iterator(std::string const& name) const
{
	const_iterator layer = binary_find(begin(), size(), name.c_str(), t_find_operator());

	if (layer == end())
		return layer;
	if (stricmp((*layer)->get_name().c_str(), name.c_str()) == 0)
		return layer;
	return end();
}
