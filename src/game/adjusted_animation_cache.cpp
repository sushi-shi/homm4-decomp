#include "precompiled.h"

#include "adjusted_animation_cache.h"

#include "bitmap_layer.h"
#include "format_string.h"
#include "profile.h"
#include "va.h"

VA(0x004220c0, 0x7b)
t_adjusted_animation_cache_data::t_adjusted_animation_cache_data(t_abstract_cache<t_animation> const& source, int brightness)
	: m_source(source)
{
	m_brightness = brightness;
	m_reference_count = 0;
	m_data = 0;
}

VA(0x00422160, 0x8d)
t_adjusted_animation_cache_data::~t_adjusted_animation_cache_data()
{
	if (m_data != 0)
	{
		delete m_data;
		m_reference_count = 0;
	}
}

void t_adjusted_animation_cache_data::add_reference()
{
	m_reference_count++;
}

VA(0x004221f0, 0x302)
t_animation* t_adjusted_animation_cache_data::do_get(t_progress_handler* handler)
{
	if (m_data == 0)
	{
		t_cached_ptr<t_animation> source = m_source.get();

		if (source != 0)
		{
#line 67
			PROFILE_BLOCK("Adjust animation brightness");

			t_animation::const_iterator layer = source->begin();

			m_data = new t_animation;
			m_data->set_frame_delay(source->get_frame_delay());
			m_data->set_frame_order(source->get_frame_order());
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

void t_adjusted_animation_cache_data::remove_reference()
{
	if (--m_reference_count == 0)
	{
		delete m_data;
		m_data = 0;
	}
}
