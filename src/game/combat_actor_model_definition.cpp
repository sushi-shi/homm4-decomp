#include "precompiled.h"

#include "combat_actor_model_definition.h"

#include "battlefield_size.h"
#include "enum_operators.h"
#include "resource_traits.h"
#include "screen_point.h"
#include "streambuf_operators.h"

namespace
{
	int const k_version_with_footprint_size = 1;
	int const k_version_with_height = 2;
	int const k_version_with_walk_lengths = 3;
	int const k_version_with_offset = 4;
	int const k_version_with_key_frames = 5;
	int const k_version_with_missile_origins = 6;
	int const k_version = k_version_with_missile_origins;
}

DATA_AT(0x00982170)
char const t_resource_traits<t_combat_actor_model_definition>::prefix[] = "combat_actor";
DATA_AT(0x00982180)
char const t_resource_traits<t_combat_actor_model_definition>::extension[] = "cac";

// Gives an action the pictures of another one whose name stands in the names of the sequences.
VA(0x005dee00, 0x1cb)
void copy_action(t_combat_actor_model_definition& definition, t_combat_actor_action_id destination,
                 t_combat_actor_action_id source)
{
	std::string source_name = get_combat_actor_action_name(source);
	std::string destination_name = get_combat_actor_action_name(destination);

	definition.set_frames_per_second(destination, definition.get_frames_per_second(source));
	definition.set_key_frame(destination, 0);

	std::string sequence_names[k_direction_count];
	t_direction direction;

	for (direction = t_direction(0); direction < k_direction_count; enum_incr(direction))
	{
		sequence_names[direction] = definition.get_sequence_name(source, direction);
		if (!sequence_names[direction].empty())
		{
			int position = sequence_names[direction].find(source_name);

			if (position != -1)
				sequence_names[direction].replace(position, source_name.length(), destination_name);
		}
	}
	for (direction = t_direction(0); direction < k_direction_count; enum_incr(direction))
		definition.set_sequence_name(destination, direction, sequence_names[direction]);
}

// Reads the model of a figure for combat. Version 1 brings the size of the footprint (before that
// its byte counts as 0), 2 the height, 3 the lengths of the three parts of a walk, 4 the offset of
// the picture, 5 the key frame of each action, 6 where a missile starts in each direction. Unknown
// actions are left out, "wait and base" is made from "wait" at the end, "full walk" from "walk".
// Retail bug: for older files a missile starts at half of the footprint in cells, where 16ths of a
// cell are counted, so near the upper corner. No figure of the game with such a file shoots.
VA(0x005defd0, 0x552)
bool read(std::streambuf& stream, t_combat_actor_model_definition& definition)
{
	try
	{
		int version = get<unsigned short>(stream);

		if (version < 0 || version > k_version)
			return false;

		int footprint_size = get<unsigned char>(stream);

		if (version < k_version_with_footprint_size)
			footprint_size = 0;
		definition.set_footprint_size(footprint_size);

		int height;

		if (version >= k_version_with_height)
			height = get<unsigned char>(stream);
		else
			height = 0;

		int prewalk_length;
		int walk_length;
		int postwalk_length;

		if (version >= k_version_with_walk_lengths)
		{
			prewalk_length = get<unsigned short>(stream);
			walk_length = get<unsigned short>(stream);
			postwalk_length = get<unsigned short>(stream);
		}
		else
		{
			prewalk_length = t_combat_actor_model_definition::k_default_prewalk_length;
			walk_length = t_combat_actor_model_definition::k_default_walk_length;
			postwalk_length = t_combat_actor_model_definition::k_default_postwalk_length;
		}
		definition.set_height(height);
		definition.set_prewalk_length(prewalk_length);
		definition.set_walk_length(walk_length);
		definition.set_postwalk_length(postwalk_length);

		t_map_point_3d missile_origin;
		t_direction    direction;

		if (version >= k_version_with_missile_origins)
		{
			for (direction = t_direction(0); direction < k_direction_count; enum_incr(direction))
			{
				read(stream, &missile_origin, sizeof(missile_origin));
				definition.set_missile_origin(direction, missile_origin);
			}
		}
		else
		{
			missile_origin.row = footprint_size / 2;
			missile_origin.column = footprint_size / 2;
			missile_origin.height = height / 2;
			for (direction = t_direction(0); direction < k_direction_count; enum_incr(direction))
				definition.set_missile_origin(direction, missile_origin);
		}

		std::string action_name;
		int         action_count = get<unsigned short>(stream);

		while (action_count > 0)
		{
			action_count--;
			stream >> action_name;

			int frames_per_second = get<unsigned char>(stream);
			int key_frame = 0;

			if (version >= k_version_with_key_frames)
				key_frame = get<unsigned char>(stream);

			std::string sequence_names[k_direction_count];

			for (direction = t_direction(0); direction < k_direction_count; enum_incr(direction))
				stream >> sequence_names[direction];

			t_combat_actor_action_id action = get_combat_action(action_name);

			if (action >= k_combat_actor_action_count)
				continue;
			definition.set_frames_per_second(action, frames_per_second);
			definition.set_key_frame(action, key_frame);
			for (direction = t_direction(0); direction < k_direction_count; enum_incr(direction))
				definition.set_sequence_name(action, direction, sequence_names[direction]);
		}
		copy_action(definition, k_combat_actor_action_wait_and_base, k_combat_actor_action_wait);
		copy_action(definition, k_combat_actor_action_full_walk, k_combat_actor_action_walk);

		t_screen_point offset(0, 0);

		if (version >= k_version_with_offset)
			stream >> offset;
		definition.set_offset(offset);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

// The file in its version 6, with the bytes of each part:
//
//     2         1           1        2         2      2          12 for each of 8 directions
//     +---------+-----------+--------+---------+------+----------+-----------------+
//     | version | footprint | height | prewalk | walk | postwalk | missile origins |  ...
//     +---------+-----------+--------+---------+------+----------+-----------------+
//
//          2         for each action: string, 1, 1, 8 strings             8
//          +---------+------+--------------+-----------+----------------+--------+
//     ...  | actions | name | frames / sec | key frame | sequence names | offset |
//          +---------+------+--------------+-----------+----------------+--------+
//
// Dead in retail (never called): the editor that made the files.
bool write(std::streambuf& stream, t_combat_actor_model_definition const& definition)
{
	try
	{
		put<unsigned short>(stream, k_version);
		put<unsigned char>(stream, definition.get_footprint_size());
		put<unsigned char>(stream, definition.get_height());
		put<unsigned short>(stream, definition.get_prewalk_length());
		put<unsigned short>(stream, definition.get_walk_length());
		put<unsigned short>(stream, definition.get_postwalk_length());

		t_direction missile_direction;

		for (missile_direction = t_direction(0); missile_direction < k_direction_count; enum_incr(missile_direction))
			write(stream, &definition.get_missile_origin(missile_direction), sizeof(t_map_point_3d));
		put<unsigned short>(stream, k_combat_actor_action_count);

		t_combat_actor_action_id action;
		t_direction              direction;

		for (action = t_combat_actor_action_id(0); action < k_combat_actor_action_count; enum_incr(action))
		{
			stream << get_combat_actor_action_name(action);
			put<unsigned char>(stream, definition.get_frames_per_second(action));
			put<unsigned char>(stream, definition.get_key_frame(action));
			for (direction = t_direction(0); direction < k_direction_count; enum_incr(direction))
				stream << definition.get_sequence_name(action, direction);
		}
		stream << definition.get_offset();
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}
