#include "precompiled.h"

#include "battlefield_preset_map.h"

#include "resource_traits.h"
#include "streambuf_operators.h"

char const t_resource_traits<t_battlefield_preset_map>::prefix[] = "battlefield_preset_map";
char const t_resource_traits<t_battlefield_preset_map>::extension[] = "bpm";

namespace
{
	// Never read: bitmap_raw.cpp has it, too, and uses it.
	unsigned short k_bitmap_24_version = 1;
	// Never read: write() has it.
	int const k_version = 1;
}

t_battlefield_preset_map::t_battlefield_preset_map()
{
	m_passability_map = new t_battlefield_passablity_map;
}

t_battlefield_preset_map::~t_battlefield_preset_map()
{
}

// Never called.
void t_battlefield_preset_map::initialize_backdrop(t_bitmap_layer_24 const& layer)
{
	m_bitmap_group.resize(0);
	m_bitmap_group.push_back(layer);
}

bool t_battlefield_preset_map::read(std::streambuf& stream)
{
	int version = get<int>(stream);

	m_passability_map->read(stream, version);
	m_bitmap_group.read(stream);
	return true;
}

// Never called.
bool t_battlefield_preset_map::write(std::streambuf& stream) const
{
	put(stream, k_version);
	m_passability_map->write(stream, 0);
	m_bitmap_group.write(stream);
	return true;
}
