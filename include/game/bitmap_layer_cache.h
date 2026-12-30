// One layer of a group of images, taken from the group when it is needed.
//
// Evidence: the debug map has the constructor and the functions, the pool of images (0x00598870)
// the size. The names of the members are ours.
#ifndef BITMAP_LAYER_CACHE_H
#define BITMAP_LAYER_CACHE_H

#include <string>

#include "cached_ptr.h"

class t_bitmap_group;
class t_bitmap_layer;

class t_bitmap_layer_cache_data : public t_abstract_cache_data<t_bitmap_layer>
{
public:
	t_bitmap_layer_cache_data(t_abstract_cache<t_bitmap_group> const& group, std::string const& name);

	std::string get_name() const
	{
		return m_name;
	}

protected:
	virtual void            add_reference();
	virtual t_bitmap_layer* do_get(t_progress_handler* handler);
	virtual void            remove_reference();

	t_abstract_cache<t_bitmap_group> m_group;
	std::string                      m_name;
	t_cached_ptr<t_bitmap_group>     m_bitmaps; // only while the layer is in use
	int                              m_index;   // of the layer in the group, -1 until it is known
	int                              m_reference_count;
	t_bitmap_layer*                  m_layer;
}; // SIZE(t_bitmap_layer_cache_data, 0x38)

class t_bitmap_layer_cache : public t_abstract_cache<t_bitmap_layer>
{
public:
	t_bitmap_layer_cache(t_abstract_cache<t_bitmap_group> const& group, std::string const& name)
		: t_abstract_cache<t_bitmap_layer>(NULL)
	{
		m_layer_data = new t_bitmap_layer_cache_data(group, name);
		set(m_layer_data);
	}

	std::string get_name() const
	{
		return m_layer_data->get_name();
	}

private:
	t_bitmap_layer_cache_data* m_layer_data; // the same object as in the base class
}; // SIZE(t_bitmap_layer_cache, 0xc)

#endif
