#include "precompiled.h"

#include "adv_actor_model_definition.h"

#include "enum_operators.h"
#include "resource_traits.h"
#include "screen_point.h"
#include "streambuf_operators.h"
#include "tile_size.h"

namespace
{
	i32 const k_version_with_offset = 1;
	i32 const k_version_with_walk_lengths = 2;
	i32 const k_version_with_flag_offset = 3;
	i32 const k_version = k_version_with_flag_offset;
}

char const t_resource_traits<t_adv_actor_model_definition>::prefix[] = "adv_actor";
char const t_resource_traits<t_adv_actor_model_definition>::extension[] = "aac";

// Reads the model of a figure that walks on the adventure map. Version 1 brings the offset of
// the picture, version 2 the lengths of the three parts of a walk (older files get the defaults)
// and version 3 the offset of the flag. An action with a name the game does not know is read
// and left out.
bool read(std::streambuf& stream, t_adv_actor_model_definition& definition)
{
	try
	{
		i32 version = get<u16>(stream);

		if (version < 0 || version > k_version)
			return false;

		definition.set_footprint_size(get<u8>(stream));
		if (version < k_version_with_walk_lengths)
		{
			definition.set_prewalk_length(t_adv_actor_model_definition::k_default_prewalk_length);
			definition.set_walk_length(t_adv_actor_model_definition::k_default_walk_length);
			definition.set_postwalk_length(t_adv_actor_model_definition::k_default_postwalk_length);
		}
		else
		{
			definition.set_prewalk_length(get<u16>(stream));
			definition.set_walk_length(get<u16>(stream));
			definition.set_postwalk_length(get<u16>(stream));
		}

		std::string action_name;
		i32         action_count = get<u16>(stream);

		while (action_count > 0)
		{
			action_count--;
			stream >> action_name;

			i32         frames_per_second = get<u8>(stream);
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

// Never called: the editor that made the files.
bool write(std::streambuf& stream, t_adv_actor_model_definition const& definition)
{
	try
	{
		put<u16>(stream, k_version);
		put<u8>(stream, definition.get_footprint_size());
		put<u16>(stream, definition.get_prewalk_length());
		put<u16>(stream, definition.get_walk_length());
		put<u16>(stream, definition.get_postwalk_length());
		put<u16>(stream, k_adv_actor_action_count);

		t_adv_actor_action_id action;
		t_direction           direction;

		for (action = t_adv_actor_action_id(0); action < k_adv_actor_action_count; enum_incr(action))
		{
			stream << get_adv_action_name(action);
			put<u8>(stream, definition.get_frames_per_second(action));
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
