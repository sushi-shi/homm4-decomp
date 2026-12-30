#include "precompiled.h"

#include "bitmap_layer_cache.h"

#include "bitmap_group.h"

t_bitmap_layer_cache_data::t_bitmap_layer_cache_data(t_abstract_cache<t_bitmap_group> const& group,
                                                     std::string const&                      name)
	: m_group(group), m_name(name)
{
	m_reference_count = 0;
	m_layer = NULL;
	m_index = -1;
}

void t_bitmap_layer_cache_data::add_reference()
{
	m_reference_count++;
}

t_bitmap_layer* t_bitmap_layer_cache_data::do_get(t_progress_handler* handler)
{
	if (m_layer == NULL)
	{
		m_bitmaps = m_group.get(handler);
		if (m_bitmaps == NULL)
			return NULL;
		if (m_index < 0)
		{
			t_bitmap_group::iterator layer = m_bitmaps->find_iterator(m_name);

			if (layer == m_bitmaps->end())
				return NULL;
			m_index = layer - m_bitmaps->begin();
		}
		m_layer = &(*m_bitmaps)[m_index];
	}
	return m_layer;
}

void t_bitmap_layer_cache_data::remove_reference()
{
	if (--m_reference_count == 0)
	{
		m_layer = NULL;
		m_bitmaps = t_cached_ptr<t_bitmap_group>();
	}
}
