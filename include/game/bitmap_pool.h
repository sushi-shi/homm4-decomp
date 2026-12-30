// The layers of some groups of images, found by number or by name.
#ifndef BITMAP_POOL_H
#define BITMAP_POOL_H

#include <string>
#include <vector>

#include "fixed_ints.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_cache.h"
#include "cached_ptr.h"
#include "string_pair.h"

class t_bitmap_pool
{
public:
	t_bitmap_pool();
	// The value of a pair is the number of its group, its name that of the layer.
	t_bitmap_pool(t_bitmap_group_cache const* groups, t_char_ptr_pair const* begin, t_char_ptr_pair const* end);
	t_bitmap_pool(t_bitmap_group_cache const* groups, t_string_pair const* begin, t_string_pair const* end);

	i32                          find(std::string const& name) const; // -1 if there is no such layer
	t_cached_ptr<t_bitmap_layer> get(i32 index) const;                // NULL for a negative index
	t_bitmap_layer_cache         get_cache(i32 index) const
	{
		return m_layers[index];
	}

private:
	std::vector<t_bitmap_layer_cache> m_layers;
	std::vector<i32>                  m_sorted; // the numbers of the layers in the order of their names
};

#endif
