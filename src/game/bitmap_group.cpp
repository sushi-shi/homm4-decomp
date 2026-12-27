#include "precompiled.h"

#include "bitmap_group.h"

#include <algorithm>
#include <string.h>

#include "progress_handler.h"
#include "resource_traits.h"
#include "streambuf_operators.h"
#include "platform/runtime.h"

char const t_resource_traits<t_bitmap_group_24>::prefix[] = "layers";
char const t_resource_traits<t_bitmap_group_24>::extension[] = "psd";

namespace
{

class t_find_operator
{
public:
	bool operator()(t_shared_ptr<t_bitmap_layer> const& layer, char const* name)
	{
		return platform::stricmp(layer->get_name().c_str(), name) < 0;
	}
};

class t_sort_by_name
{
public:
	bool operator()(t_bitmap_layer_24 const& left, t_bitmap_layer_24 const& right)
	{
		return platform::stricmp(left.get_name().c_str(), right.get_name().c_str()) < 0;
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

// Never called. Layers without a width do not count.
t_screen_rect t_bitmap_group_24::get_rect() const
{
	const_iterator ptr = begin();
	t_screen_rect  result(0, 0, 0, 0);

	while (ptr != end())
	{
		if (result.width() == 0)
			result = ptr->get_rect();
		else if (ptr->get_rect().width() != 0)
			result = get_extent(result, ptr->get_rect());
		ptr++;
	}
	return result;
}

void t_bitmap_group_24::offset(t_screen_point distance)
{
	iterator ptr = begin();

	while (ptr != end())
	{
		ptr->offset(distance);
		ptr++;
	}
}

bool t_bitmap_group_24::read(std::streambuf& stream, t_progress_handler* handler)
{
	iterator ptr;

	resize(get<unsigned short>(stream));
	if (handler != 0)
		handler->increment(2);
	for (ptr = begin(); ptr != end(); ptr++)
	{
		if (!ptr->read(stream, handler))
			return false;
	}
	std::sort(begin(), end(), t_sort_by_name());
	return true;
}

// Never called.
bool t_bitmap_group_24::write(std::streambuf& stream) const
{
	const_iterator ptr;

	put<unsigned short>(stream, size());
	for (ptr = begin(); ptr != end(); ptr++)
	{
		if (!ptr->write(stream))
			return false;
	}
	return true;
}

t_bitmap_group::t_bitmap_group(t_bitmap_group_24 const& group)
{
	t_bitmap_group_24::const_iterator ptr;

	reserve(group.size());
	for (ptr = group.begin(); ptr != group.end(); ptr++)
		push_back(new t_paletted_16_layer(*ptr));
}

t_bitmap_group::~t_bitmap_group()
{
}

t_screen_rect t_bitmap_group::get_rect() const
{
	const_iterator ptr = begin();
	t_screen_rect  result = (*ptr)->get_rect();

	while (ptr != end())
	{
		result = get_extent(result, (*ptr)->get_rect());
		ptr++;
	}
	return result;
}

void t_bitmap_group::offset(t_screen_point distance)
{
	iterator ptr = begin();

	while (ptr != end())
	{
		(*ptr)->offset(distance);
		ptr++;
	}
}

int t_bitmap_group::get_alpha_depth() const
{
	int            result = 0;
	const_iterator ptr = begin();
	t_screen_rect  rect = (*ptr)->get_rect();

	while (ptr != end())
	{
		if (result == 0 && (*ptr)->get_rect() != rect)
			result = 1;
		if ((*ptr)->get_alpha_depth() > result)
		{
			result = (*ptr)->get_alpha_depth();
			if (result == 4)
				return 4;
		}
		ptr++;
	}
	return result;
}

t_bitmap_layer* t_bitmap_group::find(std::string const& name)
{
	iterator ptr = binary_find(begin(), size(), name.c_str(), t_find_operator());

	if (ptr == end())
		return 0;
	if (platform::stricmp((*ptr)->get_name().c_str(), name.c_str()) == 0)
		return ptr->get();
	return 0;
}

t_bitmap_layer const* t_bitmap_group::find(std::string const& name) const
{
	const_iterator ptr = binary_find(begin(), size(), name.c_str(), t_find_operator());

	if (ptr == end())
		return 0;
	if (platform::stricmp((*ptr)->get_name().c_str(), name.c_str()) == 0)
		return ptr->get();
	return 0;
}

t_bitmap_group::iterator t_bitmap_group::find_iterator(std::string const& name)
{
	iterator ptr = binary_find(begin(), size(), name.c_str(), t_find_operator());

	if (ptr == end())
		return ptr;
	if (platform::stricmp((*ptr)->get_name().c_str(), name.c_str()) == 0)
		return ptr;
	return end();
}

// Never called.
t_bitmap_group::const_iterator t_bitmap_group::find_iterator(std::string const& name) const
{
	const_iterator ptr = binary_find(begin(), size(), name.c_str(), t_find_operator());

	if (ptr == end())
		return ptr;
	if (platform::stricmp((*ptr)->get_name().c_str(), name.c_str()) == 0)
		return ptr;
	return end();
}
