#include "precompiled.h"

#include "battlefield_preset_map.h"

#include "resource_traits.h"
#include "streambuf_operators.h"
#include "va.h"

DATA(0x0097d068)
char const t_resource_traits<t_battlefield_preset_map>::prefix[] = "battlefield_preset_map";
DATA(0x0097d080)
char const t_resource_traits<t_battlefield_preset_map>::extension[] = "bpm";

namespace
{
	// Dead in retail (never read): bitmap_raw.cpp has it, too, and uses it.
	DATA(0x00a5a784)
	unsigned short k_bitmap_24_version = 1;
	// Dead in retail (never read): write() has it.
	//
	// Evidence: Complete has this 1 behind the extension, and the debug build has room for it. The
	// compiler keeps a constant only where its address is needed, as in put(). The name is ours.
	DATA(0x0097d084)
	int const k_version = 1;
}

VA(0x00584790, 0xa2)
t_battlefield_preset_map::t_battlefield_preset_map()
{
	m_passability_map = new t_battlefield_passablity_map;
}

VA(0x00584860, 0x8a)
t_battlefield_preset_map::~t_battlefield_preset_map()
{
}

// Dead in retail (never called).
void t_battlefield_preset_map::initialize_backdrop(t_bitmap_layer_24 const& layer)
{
	m_bitmap_group.resize(0);
	m_bitmap_group.push_back(layer);
}

VA(0x00584930, 0x59)
bool t_battlefield_preset_map::read(std::streambuf& stream)
{
	int version = get<int>(stream);

	m_passability_map->read(stream, version);
	m_bitmap_group.read(stream);
	return true;
}

// Dead in retail (never called).
bool t_battlefield_preset_map::write(std::streambuf& stream) const
{
	put(stream, k_version);
	m_passability_map->write(stream, 0);
	m_bitmap_group.write(stream);
	return true;
}
