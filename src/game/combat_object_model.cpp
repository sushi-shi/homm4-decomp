#include "precompiled.h"

#include "combat_object_model.h"

#include <string.h>

#include "resource_traits.h"
#include "streambuf_operators.h"

namespace
{
	int const k_version_with_type = 1;
	int const k_version_with_columns = 2; // before, the footprint is a square
	int const k_version = k_version_with_columns;
}

bool t_combat_object_model_root::m_combat_has_changed;

// Never read.
char const t_resource_traits<t_combat_object_model_base>::prefix[] = "combat_object";
char const t_resource_traits<t_combat_object_model_24>::prefix[] = "combat_object";
char const t_resource_traits<t_combat_object_model_24>::extension[] = "psd";

t_combat_object_model_root::~t_combat_object_model_root()
{
}

bool t_combat_object_model_base::read(std::streambuf& stream)
{
	int  rows;
	int  columns;
	int  height;
	int  frames_per_second;
	bool is_underlay;

	try
	{
		int version = get<unsigned short>(stream);

		if (version < 0 || version > k_version)
			return false;

		if (version < k_version_with_columns)
		{
			rows = get<unsigned char>(stream);
			columns = rows;
		}
		else
		{
			rows = get<unsigned char>(stream);
			columns = get<unsigned char>(stream);
		}

		height = get<unsigned char>(stream);
		frames_per_second = get<unsigned char>(stream);
		is_underlay = get<unsigned char>(stream) != 0;

		if (version < k_version_with_type)
		{
			m_blocks_movement = false;
			m_can_be_destroyed = false;
			m_can_be_summoned = false;
			m_hinders_movement = false;
			m_obscures_vision = false;
			m_type = k_obstacle_special;
		}
		else
		{
			std::string keyword;

			m_blocks_movement = get<bool>(stream);
			m_can_be_destroyed = get<bool>(stream);
			m_can_be_summoned = get<bool>(stream);
			m_hinders_movement = get<bool>(stream);
			m_obscures_vision = get<bool>(stream);
			m_type = t_obstacle_type(get<short>(stream));
			if (m_type < 0 || m_type >= k_obstacle_type_count)
				m_type = k_obstacle_special;

			// The number alone would be wrong after a change of the enumeration.
			read_string16(stream, keyword);
			if (stricmp(get_obstacle_keyword(m_type).c_str(), keyword.c_str()) != 0)
			{
				t_obstacle_type type = get_obstacle_type(keyword);

				if (type != k_obstacle_none)
					m_type = type;
			}
		}
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}

	set_footprint_rows(rows);
	set_footprint_columns(columns);
	set_height(height);
	set_frames_per_second(frames_per_second);
	set_is_underlay(is_underlay);
	return true;
}

// Never called.
bool t_combat_object_model_base::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
		put<unsigned char>(stream, m_footprint_size.row);
		put<unsigned char>(stream, m_footprint_size.column);
		put<unsigned char>(stream, get_height());
		put<unsigned char>(stream, get_frames_per_second());
		put<unsigned char>(stream, is_underlay());
		put<bool>(stream, m_blocks_movement);
		put<bool>(stream, m_can_be_destroyed);
		put<bool>(stream, m_can_be_summoned);
		put<bool>(stream, m_hinders_movement);
		put<bool>(stream, m_obscures_vision);
		put<short>(stream, m_type);
		write_string16(stream, get_obstacle_keyword(m_type));
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

bool t_combat_object_model_24::read(std::streambuf& stream)
{
	if (!t_combat_object_model_base::read(stream))
		return false;
	if (!t_image_sequence_24::read(stream))
		return false;
	return true;
}

// Never called.
bool t_combat_object_model_24::write(std::streambuf& stream) const
{
	if (!t_combat_object_model_base::write(stream))
		return false;
	return t_image_sequence_24::write(stream);
}
