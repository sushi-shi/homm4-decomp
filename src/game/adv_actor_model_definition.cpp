#include "precompiled.h"

#include "adv_actor_model_definition.h"

#include "enum_operators.h"
#include "resource_traits.h"
#include "screen_point.h"
#include "streambuf_operators.h"
#include "tile_size.h"

namespace
{
	int const k_version_with_offset = 1;
	int const k_version_with_walk_lengths = 2;
	int const k_version_with_flag_offset = 3;
	int const k_version = k_version_with_flag_offset;
}

DATA_AT(0x00971d30)
char const t_resource_traits<t_adv_actor_model_definition>::prefix[] = "adv_actor";
DATA_AT(0x00971d3c)
char const t_resource_traits<t_adv_actor_model_definition>::extension[] = "aac";

// Reads the model of a figure that walks on the adventure map. Version 1 brings the offset of
// the picture, version 2 the lengths of the three parts of a walk (older files get the defaults)
// and version 3 the offset of the flag. An action with a name the game does not know is read
// and left out.
VA(0x0042cfc0, 0x406)
bool read(std::streambuf& stream, t_adv_actor_model_definition& definition)
{
	try
	{
		int version = get<unsigned short>(stream);

		if (version < 0 || version > k_version)
			return false;

		definition.set_footprint_size(get<unsigned char>(stream));
		if (version < k_version_with_walk_lengths)
		{
			definition.set_prewalk_length(t_adv_actor_model_definition::k_default_prewalk_length);
			definition.set_walk_length(t_adv_actor_model_definition::k_default_walk_length);
			definition.set_postwalk_length(t_adv_actor_model_definition::k_default_postwalk_length);
		}
		else
		{
			definition.set_prewalk_length(get<unsigned short>(stream));
			definition.set_walk_length(get<unsigned short>(stream));
			definition.set_postwalk_length(get<unsigned short>(stream));
		}

		std::string action_name;
		int         action_count = get<unsigned short>(stream);

		while (action_count > 0)
		{
			action_count--;
			stream >> action_name;

			int         frames_per_second = get<unsigned char>(stream);
			std::string sequence_names[k_direction_count];
			t_direction direction;

			for (direction = t_direction(0); direction < k_direction_count; enum_incr(direction))
				stream >> sequence_names[direction];

			t_adv_actor_action_id action = get_adv_action(action_name);

			if (action >= k_adv_actor_action_count)
				continue;
			definition.set_frames_per_second(action, frames_per_second);
			for (direction = t_direction(0); direction < k_direction_count; enum_incr(direction))
				definition.set_sequence_name(action, direction, sequence_names[direction]);
		}

		t_screen_point offset(0, 0);

		if (version >= k_version_with_offset)
			stream >> offset;
		definition.set_offset(offset);

		t_screen_point flag_offset(0, 0);

		if (version >= k_version_with_flag_offset)
			stream >> flag_offset;
		definition.set_flag_offset(flag_offset);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

// Dead in retail (never called): the editor that made the files.
bool write(std::streambuf& stream, t_adv_actor_model_definition const& definition)
{
	try
	{
		put<unsigned short>(stream, k_version);
		put<unsigned char>(stream, definition.get_footprint_size());
		put<unsigned short>(stream, definition.get_prewalk_length());
		put<unsigned short>(stream, definition.get_walk_length());
		put<unsigned short>(stream, definition.get_postwalk_length());
		put<unsigned short>(stream, k_adv_actor_action_count);

		t_adv_actor_action_id action;
		t_direction           direction;

		for (action = t_adv_actor_action_id(0); action < k_adv_actor_action_count; enum_incr(action))
		{
			stream << get_adv_action_name(action);
			put<unsigned char>(stream, definition.get_frames_per_second(action));
			for (direction = t_direction(0); direction < k_direction_count; enum_incr(direction))
				stream << definition.get_sequence_name(action, direction);
		}
		stream << definition.get_offset() << definition.get_flag_offset();
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}
