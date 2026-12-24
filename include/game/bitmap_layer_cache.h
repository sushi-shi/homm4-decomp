// One layer of a group of images, taken from the group when it is needed.
//
// Evidence: partial. The debug map has the constructor and the functions, the pool of images (0x00598870) the size.
#ifndef BITMAP_LAYER_CACHE_H
#define BITMAP_LAYER_CACHE_H

#include <string>

#include "abstract_cache.h"
#include "bitmap_group.h"
#include "bitmap_layer.h"

class t_bitmap_layer_cache_data;

class t_bitmap_layer_cache : public t_abstract_cache<t_bitmap_layer>
{
public:
	t_bitmap_layer_cache(t_abstract_cache<t_bitmap_group> const& group, std::string const& name);

	std::string get_name() const;

private:
	t_bitmap_layer_cache_data* m_layer_data; // the same object as in the base class
};

#endif
