#include "precompiled.h"

#include "adjusted_bitmap_cache.h"

#include "bitmap_layer.h"
#include "format_string.h"
#include "profile.h"
#include "va.h"

VA(0x00422b80, 0x7b)
t_adjusted_bitmap_cache_data::t_adjusted_bitmap_cache_data(t_abstract_cache<t_bitmap_group> const& source, int brightness)
	: m_source(source)
{
	m_brightness = brightness;
	m_reference_count = 0;
	m_data = 0;
}

VA(0x00422c40, 0x8d)
t_adjusted_bitmap_cache_data::~t_adjusted_bitmap_cache_data()
{
	if (m_data != 0)
	{
		delete m_data;
		m_reference_count = 0;
	}
}

VA(0x00422cd0, 0x4)
void t_adjusted_bitmap_cache_data::add_reference()
{
	m_reference_count++;
}

VA(0x00422ce0, 0x2d1)
t_bitmap_group* t_adjusted_bitmap_cache_data::do_get(t_progress_handler* handler)
{
	if (m_data == 0)
	{
		t_cached_ptr<t_bitmap_group> source = m_source.get();

		if (source != 0)
		{
#line 67
			PROFILE_BLOCK("Adjust bitmap brightness");

			t_bitmap_group::const_iterator layer = source->begin();

			m_data = new t_bitmap_group;
			m_data->reserve(source->size());
			while (layer != source->end())
			{
				m_data->push_back((*layer)->adjust_brightness(m_brightness));
				layer++;
			}
		}
	}
	return m_data;
}

VA(0x00422fd0, 0x22)
void t_adjusted_bitmap_cache_data::remove_reference()
{
	if (--m_reference_count == 0)
	{
		delete m_data;
		m_data = 0;
	}
}
