// The layers of some groups of images, found by number or by name.
//
// Evidence: partial. The debug map has the functions, the destructor (0x00550a60) and get (0x00598e70) the members.
#ifndef BITMAP_POOL_H
#define BITMAP_POOL_H

#include <string>
#include <vector>

#include "bitmap_group_cache.h"
#include "bitmap_layer_cache.h"
#include "cached_ptr.h"
#include "string_pair.h"

class t_bitmap_pool
{
public:
	// value of a pair is the number of its group, name the name of the layer in it.
	t_bitmap_pool();
	t_bitmap_pool(t_bitmap_group_cache const* groups, t_char_ptr_pair const* begin, t_char_ptr_pair const* end);
	t_bitmap_pool(t_bitmap_group_cache const* groups, t_string_pair const* begin, t_string_pair const* end);

	int                          find(std::string const& name) const;
	t_cached_ptr<t_bitmap_layer> get(int index) const;

private:
	std::vector<t_bitmap_layer_cache> m_layers;
	std::vector<int>                  m_sorted; // the numbers of the layers in the order of their names
};

#endif
