// Prints what the game's own readers find in the files of the game.
//
//     parity                     the kinds it can read, one in a line
//     parity KIND LIST FIELDS    reads every resource of a kind in the files that LIST names, and writes its fields
//
// `homm4-oracle fields` writes the same text and the list, from the Rust readers. The program is linked from the
// objects that `homm4 build` compares with heroes4.exe, so an archive is opened, searched and unpacked by the game's
// own code too. Only this file is not the game's.
//
//     @ kind archive/name    before each resource, in the order in which they lie in the archive
//     label 12               a number; some numbers that belong together can share a line
//     label "a\0ab"          a string; bytes outside 0x20-0x7e, " and \ as two hexadecimal digits
//     label #12 crc          a block of bytes: size and CRC-32
//     rest 0                 bytes the reader left, or "refused"
// std::numeric_limits has functions of the names min and max.
#define NOMINMAX
#include <algorithm>
#include <exception>
#include <fstream>
#include <limits>
#include <list>
#include <map>
#include <stdexcept>
#include <stdio.h>
#include <streambuf>
#include <string.h>
#include <string>
#include <utility>
#include <vector>

// Functions that this file defines are linked by names that hold their access.
#include "abstract_resource_cache.h"
#include "external_string.h"
#include "format_string.h"
#include "installed_expansion.h"
#include "keyword_replacer.h"
#include "memory_manager.h"
#include "operating_system_interface.h"
#include "resource_traits.h"
#include "score_computer.h"
#include "simple_dialog.h"
#include "windows_game.h"

// The fields of the readers' results are printed without help from the classes.
#define private public
#define protected public
#include "actor_sequence.h"
#include "adv_actor_model_definition.h"
#include "adv_object_model.h"
#include "adv_object_type_properties.h"
#include "animation.h"
#include "battlefield_preset_map.h"
#include "bitmap_group.h"
#include "bitmap_raw.h"
#include "campaign_file.h"
#include "campaign_file_header.h"
#include "combat_actor_model_definition.h"
#include "combat_castle.h"
#include "combat_header_table.h"
#include "combat_object_model.h"
#include "compressed_filter.h"
#include "convert_16_bit.h"
#include "cross_campaign_carryover.h"
#include "external_resource.h"
#include "font.h"
#include "high_scores.h"
#include "metatile_texture.h"
#include "overlay_adv_object_image.h"
#include "resource_directory.h"
#include "resource_file.h"
#include "resource_file_dir.h"
#include "shared_file.h"
#include "sound.h"
#include "streambuf_operators.h"
#include "string_table.h"
#include "table.h"
#include "transition_mask.h"
#include "underlay_adv_object_image.h"
#undef private
#undef protected

// Its private functions are linked by names that hold their access.
#include "draw_adventure_tile.h"

// high_scores.obj also holds what the game does with the scores, and that needs units without source yet. Only the first
// scores come here, which the constructor writes and the reader replaces. A definition goes as soon as its unit is there:
// the linker then finds it twice.
t_external_string const k_text_open_failure("");

t_external_string::t_external_string(std::string const& name)
	: m_text(name), m_is_loaded(true), m_is_found(false)
{
}

void t_external_string::load_string()
{
	throw std::logic_error("load_string");
}

std::string format_string(char const*, ...)
{
	return "";
}

std::string get_current_folder()
{
	throw std::logic_error("get_current_folder");
}

t_creature_type get_rank_creature(int, int)
{
	return k_creature_none;
}

// campaign_file_header.obj also opens the campaigns that are resources by their names, and holds what a campaign takes
// from those that were won before.
int t_abstract_cache_base::get_load_cost()
{
	throw std::logic_error("get_load_cost");
}

t_abstract_resource_cache_base::t_abstract_resource_cache_base(std::string const& name)
	: m_offset(0), m_name(name), m_data_size(0), m_is_valid(false)
{
}

bool t_abstract_resource_cache_base::create(t_progress_handler*)
{
	throw std::logic_error("create");
}

bool t_abstract_resource_cache_base::find_resource(t_resource_directory const*)
{
	throw std::logic_error("find_resource");
}

int t_abstract_resource_cache_base::get_size()
{
	throw std::logic_error("get_size");
}

// The limit of the caches is made from it when the program starts.
unsigned long get_total_physical_memory()
{
	return 0x10000000;
}

int get_installed_expansion()
{
	throw std::logic_error("get_installed_expansion");
}

char const t_resource_traits<t_cross_campaign_carryover>::prefix[] = "cross_campaign_carryover";

bool add_resource_file(char const*, t_resource_directory&)
{
	throw std::logic_error("add_resource_file");
}

bool t_carryover_data::append(std::streambuf&)
{
	throw std::logic_error("append");
}

t_cross_campaign_carryover::t_cross_campaign_carryover(bool)
{
	throw std::logic_error("t_cross_campaign_carryover");
}

t_cross_campaign_carryover::~t_cross_campaign_carryover()
{
}

bool t_cross_campaign_carryover::read(std::streambuf&)
{
	throw std::logic_error("read");
}

// sound.obj has the player next to the header of a sound, and mp3_stream.obj has Miles. No sound is played here, and
// neither of the two libraries is linked.
extern "C"
{
	long __stdcall AIL_startup()
	{
		throw std::logic_error("AIL_startup");
	}

	void __stdcall AIL_shutdown()
	{
		throw std::logic_error("AIL_shutdown");
	}

	void* __stdcall RIB_find_files_provider(char const*, char const*, char const*, char const*, char const*)
	{
		throw std::logic_error("RIB_find_files_provider");
	}

	long __stdcall RIB_request_interface(void*, char const*, long, void const*)
	{
		throw std::logic_error("RIB_request_interface");
	}

	int MSS_auto_cleanup()
	{
		throw std::logic_error("MSS_auto_cleanup");
	}

	long __stdcall DirectSoundCreate(void*, void**, void*)
	{
		throw std::logic_error("DirectSoundCreate");
	}

	DWORD __stdcall timeGetTime()
	{
		throw std::logic_error("timeGetTime");
	}
}

HWND t_operating_system_interface::get_game_windows_handle()
{
	throw std::logic_error("get_game_windows_handle");
}

void ok_dialog(std::string const&, bool, std::string const&, bool)
{
	throw std::logic_error("ok_dialog");
}

std::string replace_keywords(std::string const&, std::string const&, std::string const&)
{
	throw std::logic_error("replace_keywords");
}

namespace
{
	FILE* g_fields;

	void number(char const* label, int value)
	{
		fprintf(g_fields, "%s %d\n", label, value);
	}

	void numbers(char const* label, int count, int const* values)
	{
		fprintf(g_fields, "%s", label);
		for (int i = 0; i < count; i++)
			fprintf(g_fields, " %d", values[i]);
		fprintf(g_fields, "\n");
	}

	// The game reads a bool as the byte that the file has and only asks whether it is 0.
	void flag(char const* label, bool const& value)
	{
		number(label, *reinterpret_cast<unsigned char const*>(&value) != 0);
	}

	void text(char const* label, std::string const& value)
	{
		fprintf(g_fields, "%s \"", label);
		for (int i = 0; i < value.length(); i++)
		{
			unsigned char byte = value[i];

			if (byte < 0x20 || byte > 0x7e || byte == '"' || byte == '\\')
				fprintf(g_fields, "\\%02x", byte);
			else
				fputc(byte, g_fields);
		}
		fprintf(g_fields, "\"\n");
	}

	void block(char const* label, void const* data, int size)
	{
		fprintf(g_fields, "%s #%d %08x\n", label, size, crc32(0, (unsigned char const*)data, size));
	}

	// The pixels as the file has them: blue, green, red.
	void show_rows(t_abstract_bitmap<t_pixel_24> const& bitmap)
	{
		t_pixel_24 const* row = bitmap.get_data_ptr();

		for (int y = 0; y < bitmap.get_height(); y++)
		{
			block("row", row, bitmap.get_width() * sizeof(t_pixel_24));
			row = bitmap.advance_line(row);
		}
	}

	// The pixels as the game drew them, with 16 bits.
	void show_rows(char const* label, t_abstract_bitmap<unsigned short> const& bitmap)
	{
		unsigned short const* row = bitmap.get_data_ptr();

		for (int y = 0; y < bitmap.get_height(); y++)
		{
			block(label, row, bitmap.get_width() * sizeof(unsigned short));
			row = bitmap.advance_line(row);
		}
	}

	void show(t_table const& table)
	{
		number("rows", table.size());
		for (int row = 0; row < table.size(); row++)
		{
			t_string_vector const& cells = table[row];

			number("cells", cells.size());
			for (int cell = 0; cell < cells.size(); cell++)
				text("cell", cells[cell]);
		}
	}

	bool read_table(std::streambuf& stream)
	{
		t_table table;

		if (!read(stream, table))
			return false;
		show(table);
		return true;
	}

	bool read_strings(std::streambuf& stream)
	{
		t_string_table table;

		if (!read(stream, table))
			return false;
		show(table.m_table);
		number("order", table.m_index.size());
		for (int i = 0; i < table.m_index.size(); i++)
			number("row", table.m_index[i]);
		return true;
	}

	// The first byte says how the samples are stored. The game takes them from the file while it plays, if they are long.
	bool read_sound(std::streambuf& stream)
	{
		bool           is_mp3 = get<bool>(stream);
		t_sound_header header;

		number("mp3", is_mp3);
		if (!header.read(stream))
			return false;
		number("bits per sample", header.m_bits_per_sample);
		number("channels", header.m_channels);
		number("samples per second", header.m_samples_per_second);
		number("size", header.m_size);
		number("unknown", header.m_unknown_c);

		int         size = header.m_size;
		std::string samples;

		if (is_mp3)
		{
			size = get<int>(stream);
		}
		samples.resize(size);
		block("samples", samples.data(), read(stream, samples.begin(), size));
		return true;
	}

	// The game drops two more numbers of the header: the first one, a version, and the size of the pixels in bytes, which
	// it trusts.
	bool read_bitmap_raw(std::streambuf& stream)
	{
		t_bitmap_raw_24 bitmap;

		if (!bitmap.read(stream, NULL))
			return false;
		number("height", bitmap.get_height());
		number("width", bitmap.get_width());
		show_rows(bitmap);
		return true;
	}

	// The rows as the file has them: two numbers of 16 bits, left and right, and one of 32 bits, the offset. A layer
	// without rows has none of the blocks; one with less than 4 bits of transparency only the first two. The game may keep
	// one more byte of the last one, which it neither uses nor always sets.
	void show(t_bitmap_layer_24 const& layer)
	{
		int height = layer.get_height();
		int size = layer.get_data_size();

		number("colors", layer.m_palette.size());
		block("palette", layer.m_palette.begin(), layer.m_palette.size() * sizeof(t_pixel_24));
		text("name", layer.m_name);
		number("alpha depth", layer.m_alpha_depth);
		numbers("rectangle", 4, &layer.m_rect.left);
		if (height <= 0)
			return;
		block("rows", layer.m_rows.get(), height * sizeof(t_bitmap_row));
		block("pixels", layer.m_data.get(), size);
		if (layer.m_alpha_depth < 4)
			return;
		block("alpha", layer.m_alpha_mask.get(), (size + 1) >> 1);
		block("block alpha", layer.m_block_alpha.get(), (size + 0x7f) >> 7);
	}

	// In the order of the game, which sorts the layers by name.
	void show(t_bitmap_group_24 const& group)
	{
		number("layers", group.size());
		for (int i = 0; i < group.size(); i++)
			show(group[i]);
	}

	bool read_layers(std::streambuf& stream)
	{
		t_bitmap_group_24 group;

		if (!group.read(stream))
			return false;
		show(group);
		return true;
	}

	// Without version the file has only the delay behind the layers, and the game loses it. The rest is what the game
	// sets for it. The same goes for the place in version 1.
	bool read_animation(std::streambuf& stream)
	{
		t_animation_24 animation;

		if (!animation.read(stream))
			return false;
		show(animation);
		number("frame delay", animation.m_frame_delay);
		number("frames", animation.m_frame_order.size());
		numbers("order", animation.m_frame_order.size(), animation.m_frame_order.begin());
		flag("base x is valid", animation.m_x_is_valid);
		if (animation.m_x_is_valid)
			number("base x", animation.m_base_point.x);
		flag("base y is valid", animation.m_y_is_valid);
		if (animation.m_y_is_valid)
			number("base y", animation.m_base_point.y);
		return true;
	}

	// The numbers in front of the layers are lost: the game finds them out again from the names of the layers. A frame
	// has the place of its layer among the layers that are left, or -1.
	void show(t_image_sequence_24 const& sequence)
	{
		number("sequence type", sequence.m_sequence_type);
		number("base frame", sequence.m_base_frame);
		number("base shadow", sequence.m_base_shadow);
		show(sequence.m_frames);
		numbers("offset", 2, &sequence.m_offset.x);
		number("frames", sequence.m_frame_info.size());
		for (int i = 0; i < sequence.m_frame_info.size(); i++)
		{
			number("frame", sequence.m_frame_info[i].frame);
			number("shadow", sequence.m_frame_info[i].shadow);
		}
		numbers("frame extent", 4, &sequence.m_frame_extent.left);
		numbers("shadow extent", 4, &sequence.m_shadow_extent.left);
	}

	// The owners come in the order of the game.
	bool read_actor_sequence(std::streambuf& stream)
	{
		t_actor_sequence_24 sequence;

		if (!sequence.read(stream))
			return false;
		show(sequence);

		t_actor_sequence_24::t_owner_map const& owners = sequence.m_impl.get_const()->m_owners;

		number("owners", owners.size());
		for (t_actor_sequence_24::t_owner_map::const_iterator owner = owners.begin(); owner != owners.end(); ++owner)
		{
			text("owner", (*owner).first);
			number("uses", (*owner).second);
		}
		return true;
	}

	// As the file has them: eight in a byte, the first in the lowest bit.
	void flags(char const* label, std::vector<bool> const& values)
	{
		std::vector<unsigned char> bytes((values.size() + 7) >> 3, 0);

		for (int i = 0; i < values.size(); i++)
			if (values[i])
				bytes[i >> 3] |= 1 << (i & 7);
		block(label, bytes.begin(), bytes.size());
	}

	// What an old version does not have is as the game sets it. The type is what the game makes of the numbers and the
	// names in the file. Only an overlay has columns.
	bool read_adv_object(std::streambuf& stream)
	{
		t_adv_object_model_24 model;

		if (!model.read(stream))
			return false;
		number("frames per second", model.m_frames_per_second);
		number("rows", model.m_size.row);
		number("columns", model.m_size.column);
		flags("impassable cells", model.m_cells_impassable);
		flags("left edge triggers", model.m_left_edge_triggers);
		flags("right edge triggers", model.m_right_edge_triggers);
		flags("blocked left edges", model.m_left_edges_blocked);
		flags("blocked right edges", model.m_right_edges_blocked);
		block("vertex heights", model.m_vertex_heights.begin(), model.m_vertex_heights.size());

		// The files have numbers and names, and the game goes by the names that it knows. So the names are shown.
		t_adv_object_type_properties const& type = get_adv_object_type_properties(model.m_type.get());

		text("type", type.get_keyword());
		if (type.has_subtypes())
		{
			t_adv_object_major_subtype_properties const& major = type.get_subtype_properties(model.m_type.major_subtype());

			text("major subtype", major.get_keyword());
			if (major.has_subtypes())
				text("minor subtype", major.get_subtype_properties(model.m_type.minor_subtype()).get_keyword());
		}
		number("flatness", model.m_flatness);
		flag("has flag", model.m_has_flag);
		if (model.m_has_flag)
			numbers("flag offset", 2, &model.m_flag_offset.x);

		t_adv_object_image_24 const* image = model.m_image_ptr.get();
		t_overlay_adv_object_image_24 const* overlay = dynamic_cast<t_overlay_adv_object_image_24 const*>(image);

		flag("is underlay", overlay == 0);
		show(dynamic_cast<t_simple_adv_object_image_24 const&>(*image).m_sequence);
		if (overlay != 0)
		{
			std::vector<int> depths(overlay->m_column_depth_offsets.size());

			std::copy(overlay->m_column_depth_offsets.begin(), overlay->m_column_depth_offsets.end(), depths.begin());
			number("image columns", depths.size());
			numbers("depth offsets", depths.size(), depths.begin());
		}
		return true;
	}

	bool read_castle(std::streambuf& stream)
	{
		t_combat_castle castle;

		if (!castle.read(stream))
			return false;
		number("items", castle.m_items.size());
		for (int i = 0; i < castle.m_items.size(); i++)
		{
			t_combat_castle_item const& item = castle.m_items[i];

			text("model", item.model_name);
			numbers("position", 2, &item.position.row);
		}
		return true;
	}

	void show(t_actor_action_definition const& action)
	{
		number("frames per second", action.m_frames_per_second);
		for (int direction = 0; direction < k_direction_count; direction++)
			text("sequence", action.m_sequence_names[direction]);
	}

	// The game keeps the actions in its own order, not in that of the file. It drops those whose name it does not know,
	// and leaves the others at 10 frames without sequences.
	bool read_adv_actor(std::streambuf& stream)
	{
		t_adv_actor_model_definition definition;

		if (!read(stream, definition))
			return false;
		number("footprint", definition.m_footprint_size);
		number("prewalk length", definition.m_prewalk_length);
		number("walk length", definition.m_walk_length);
		number("postwalk length", definition.m_postwalk_length);
		for (int i = 0; i < k_adv_actor_action_count; i++)
		{
			text("action", get_adv_action_name(t_adv_actor_action_id(i)));
			show(definition.m_actions[i]);
		}
		numbers("offset", 2, &definition.m_offset.x);
		numbers("flag offset", 2, &definition.m_flag_offset.x);
		return true;
	}

	// As above. After the file is read, two actions become copies of others: wait_and_base of wait, full_walk of walk.
	bool read_combat_actor(std::streambuf& stream)
	{
		t_combat_actor_model_definition definition;

		if (!read(stream, definition))
			return false;
		number("footprint", definition.m_footprint_size);
		number("height", definition.m_height);
		number("prewalk length", definition.m_prewalk_length);
		number("walk length", definition.m_walk_length);
		number("postwalk length", definition.m_postwalk_length);
		for (int direction = 0; direction < k_direction_count; direction++)
			numbers("missile origin", 3, &definition.m_missile_origins[direction].row);
		for (int i = 0; i < k_combat_actor_action_count; i++)
		{
			text("action", get_combat_actor_action_name(t_combat_actor_action_id(i)));
			number("key frame", definition.m_key_frames[i]);
			show(definition.m_actions[i]);
		}
		numbers("offset", 2, &definition.m_offset.x);
		return true;
	}

	// The rows as the file has them, from the last to the first, a byte for each cell. The game drops the two numbers in
	// front of them. It takes the map without its picture if the layers cannot be read.
	bool read_battlefield_preset_map(std::streambuf& stream)
	{
		t_battlefield_preset_map map;

		if (!map.read(stream))
			return false;

		t_battlefield_passablity_map const& cells = *map.m_passability_map;
		t_map_point_2d                      point;

		number("size", cells.m_size);
		number("tile height", cells.m_tile_height);
		numbers("view size", 2, &cells.m_view_size.x);
		for (point.row = cells.get_size() - 1; point.row >= 0; point.row--)
		{
			point.column = cells.get_row_start(point.row);
			number("row start", point.column);
			block("row", &cells.get(point), cells.get_row_size(point.row));
		}
		show(map.m_bitmap_group);
		return true;
	}

	// The game drops the version.
	void show(t_combat_object_model_base const& model)
	{
		numbers("footprint", 2, &model.m_footprint_size.row);
		number("height", model.m_height);
		number("frames per second", model.m_frames_per_second);
		flag("underlay", model.m_is_underlay);
		flag("blocks movement", model.m_blocks_movement);
		flag("can be destroyed", model.m_can_be_destroyed);
		flag("can be summoned", model.m_can_be_summoned);
		flag("hinders movement", model.m_hinders_movement);
		flag("obscures vision", model.m_obscures_vision);
	}

	// The game prefers the keyword to the number of the type if they do not fit, so the keyword of the type is shown.
	bool read_combat_object(std::streambuf& stream)
	{
		t_combat_object_model_24 model;

		if (!model.read(stream))
			return false;
		show(static_cast<t_combat_object_model_base const&>(model));
		text("type", get_obstacle_keyword(model.t_combat_object_model_base::m_type));
		show(static_cast<t_image_sequence_24 const&>(model));
		return true;
	}

	bool read_combat_header_table(std::streambuf& stream)
	{
		t_combat_header_table table;

		if (!table.read(stream))
			return false;

		int const made[] = { table.m_month, table.m_day, table.m_year, table.m_hour, table.m_minute };

		numbers("made", 5, made);
		number("obstacles", table.m_obstacles.size());
		for (int i = 0; i < table.m_obstacles.size(); i++)
		{
			text("name", table.m_obstacles[i].name);
			show(table.m_obstacles[i].model);
			number("type", table.m_obstacles[i].model.m_type);
			text("keyword", get_obstacle_keyword(table.m_obstacles[i].model.m_type));
		}
		return true;
	}

	void show(t_high_score_entry const& entry)
	{
		number("creature", entry.m_portrait_type);
		text("days", entry.m_days);
		text("points", entry.m_score);
		text("player", entry.m_player_name);
		text("title", entry.m_map_name);
	}

	bool read_high_scores(std::streambuf& stream)
	{
		t_high_scores scores;
		int           i;

		if (!scores.read(stream))
			return false;
		for (i = 0; i < t_high_scores::k_entry_count; i++)
			show(scores.m_standard_entries[i]);
		for (i = 0; i < t_high_scores::k_entry_count; i++)
			show(scores.m_campaign_entries[i]);
		return true;
	}

	// The pixels as the game keeps them: the opacity of the character in the upper four bits, that of its shadow in the
	// lower four. The oldest version of the file has other numbers for them.
	bool read_font(std::streambuf& stream)
	{
		t_font font;

		if (!font.read(stream))
			return false;
		number("first character", font.m_first_character);
		number("height", font.m_height);
		number("unknown 10", font.m_unknown_10);
		number("base line", font.m_base_line);
		number("characters", font.m_character_count);
		for (int i = 0; i < font.m_character_count; i++)
		{
			t_font_bitmap const& character = font.m_characters[i];

			number("width", character.get_width());
			number("height", character.get_height());
			number("leading space", character.m_leading_space);
			number("trailing space", character.m_trailing_space);
			block("pixels", character.m_data.begin(), character.m_data.size());
		}
		return true;
	}

	// The pixels as the file has them: the columns of the tile, each from a new byte on, with 1 or 4 bits for a pixel.
	bool read_transitions(std::streambuf& stream)
	{
		t_transition_set_array sets;

		if (!read(stream, sets))
			return false;
		number("sets", sets.size());
		for (int i = 0; i < sets.size(); i++)
		{
			t_transition_set const& set = sets[i];

			text("name", set.m_name);
			number("masks", set.size());
			for (int mask = 0; mask < set.size(); mask++)
			{
				number("code", set[mask].m_code);
				number("bits", set[mask].m_bits);
				block("pixels", set[mask].m_data, set[mask].m_bits == 4 ? 0x220 : 0xa0);
			}
		}
		return true;
	}

	// The tiles row by row. The runs of a tile are bytes: a length, and behind every second length that many pixels.
	bool read_terrain(std::streambuf& stream)
	{
		t_metatile_texture_24 texture;
		int const             tile_count = sizeof(texture.m_tiles) / sizeof(texture.m_tiles[0]);

		if (!texture.read(stream))
			return false;
		number("tiles", tile_count);
		for (int i = 0; i < tile_count; i++)
		{
			t_adventure_tile_texture const& tile = texture.m_tiles[i];

			number("size", tile.m_data.size());
			block("runs", tile.m_data.begin(), tile.m_data.size());
			numbers("columns", k_adventure_tile_width, tile.m_offsets);
		}
		number("colors", texture.m_palette.size());
		block("palette", texture.m_palette.begin(), texture.m_palette.size() * sizeof(t_pixel_24));
		return true;
	}

	t_transition_set_array g_masks;
	int                    g_drawn_count = 0;

	// The rows of a tile as the game drew it, in a bitmap of 64 by 32 pixels that had the color k_ground before.
	unsigned short const k_ground = 0x2d14;

	void clear(t_composite_tile_texture& tile)
	{
		for (int column = 0; column < k_adventure_tile_width; column++)
		{
			std::fill_n(tile.get_column_ptr(column),
			            t_transition_mask::k_column_stop[column] - t_transition_mask::k_column_start[column], k_ground);
		}
	}

	void show_tile(char const* label, t_composite_tile_texture const& tile)
	{
		t_memory_bitmap<unsigned short> bitmap(k_adventure_tile_width, 32);

		fill(bitmap, bitmap.get_rect(), k_ground);
		for (int column = 0; column < k_adventure_tile_width; column++)
		{
			unsigned short const* source = tile.get_column_ptr(column);
			unsigned short*       dest
				= bitmap.advance_line(bitmap.get_data_ptr(), t_transition_mask::k_column_start[column]) + column;

			for (int y = t_transition_mask::k_column_start[column]; y < t_transition_mask::k_column_stop[column]; y++)
			{
				*dest = *source++;
				dest = bitmap.advance_line(dest);
			}
		}
		show_rows(label, bitmap);
	}

	// Every tile, drawn by the game: whole, and through one of the masks. The game draws into a tile that keeps its columns
	// one after the other, and only the step from there to the rows of a bitmap is made here.
	bool read_drawn_terrain(std::streambuf& stream)
	{
		t_metatile_texture_24 texture_24;
		int const             tile_count = sizeof(texture_24.m_tiles) / sizeof(texture_24.m_tiles[0]);
		int const             mask_count = g_masks.size() * g_masks[0].size();

		if (!texture_24.read(stream))
			return false;
		set_pixel_masks(0xf800, 0x07e0, 0x001f);

		t_metatile_texture texture(texture_24);

		number("tiles", tile_count);
		for (int i = 0; i < tile_count; i++)
		{
			t_adventure_tile_texture const& tile = texture.m_tiles[i];
			t_composite_tile_texture        whole;
			t_composite_tile_texture        masked;
			// The next mask for each tile of the archive, so that all of them have their turn.
			int                             index = g_drawn_count++ % mask_count;
			t_transition_mask const&        mask = g_masks[index / g_masks[0].size()][index % g_masks[0].size()];

			clear(whole);
			clear(masked);
			draw_adventure_tile(tile, texture.get_palette(), whole, 0, k_adventure_tile_width);
			show_tile("row", whole);
			number("mask", index);
			number("bits", mask.get_bits());
			draw_adventure_tile(tile, texture.get_palette(), masked, 0, k_adventure_tile_width, mask);
			show_tile("masked row", masked);
		}
		return true;
	}

	// A layer alone in a bitmap of its size, which had the color k_ground before.
	void show_layer(char const* label, t_bitmap_layer const& layer, int opacity)
	{
		t_memory_bitmap<unsigned short> bitmap(layer.get_width(), layer.get_height());

		fill(bitmap, bitmap.get_rect(), k_ground);
		layer.draw_to(bitmap, -layer.get_rect().top_left(), opacity);
		show_rows(label, bitmap);
	}

	// Every layer, drawn by the game: covering the ground, and with an opacity of 7 of 15. The constructor of the group
	// makes a t_paletted_16_layer of each.
	bool read_drawn_layers(std::streambuf& stream)
	{
		t_bitmap_group_24 group_24;

		if (!group_24.read(stream))
			return false;
		set_pixel_masks(0xf800, 0x07e0, 0x001f);

		t_bitmap_group group(group_24);

		number("layers", group.size());
		for (int i = 0; i < group.size(); i++)
		{
			t_bitmap_layer const& layer = group[i];
			int const             size[] = { layer.get_width(), layer.get_height() };

			if (dynamic_cast<t_paletted_16_layer const*>(&layer) == NULL)
				throw std::logic_error("a layer of another class");
			text("name", layer.get_name());
			numbers("size", 2, size);
			if (size[0] <= 0 || size[1] <= 0)
				continue;
			show_layer("row", layer, 15);
			show_layer("faint row", layer, 7);
		}
		return true;
	}

	void show(t_scenario_cut_scene_info const& scene)
	{
		text("text", scene.text);
		text("picture", get_keyword(scene.image_id));
		text("voice", get_keyword(scene.voice_over_id));
	}

	void show(t_map_header const& header)
	{
		text("map name", header.name);
		text("map description", header.description);
		number("map version", header.version);
		number("expansion", header.expansion);
		number("size", header.size);
		number("levels", header.level_count);
		number("terrain seed", header.terrain_random_seed);
		number("players", header.player_count);
		number("human players", header.human_player_count);
		number("human teams", header.human_team_count);
		number("difficulty", header.difficulty);
		text("victory condition", header.victory_condition);
		text("loss condition", header.loss_condition);
		flag("standard victory", header.standard_victory_condition);
		for (int color = 0; color < k_player_color_count; color++)
		{
			number("color", color);
			flag("present", header.is_present[color]);
			flag("can be human", header.can_be_human[color]);
			number("alignments", header.alignments[color].to_ulong());
			number("team", header.team[color]);
		}
		show(header.prologue);
		show(header.epilogue);
		text("carryover description", header.carryover_description);
		flag("multiplayer", header.is_multiplayer);
	}

	void show(t_campaign_position_choice const& choice)
	{
		flag("choice of a position", choice.is_enabled());
		if (!choice.is_enabled())
			return;
		text("question", choice.get_text());
		number("positions to choose", choice.get_maximum_count());
		for (int i = 0; i < k_player_color_count; i++)
		{
			t_player_color color = t_player_color(i);

			flag("can be chosen", choice.is_enabled(color));
			if (!choice.is_enabled(color))
				continue;
			number("portrait", choice.get_portrait(color));
			flag("own text", choice.has_custom_text(color));
			text("biography", choice.get_biography(color));
			text("hero name", choice.get_name(color));
		}
	}

	// create_campaign_file_header reads the first bytes and opens the file by its name.
	bool read_campaign_header(std::streambuf& stream)
	{
		char signature[10];

		if (stream.sgetn(signature, sizeof(signature)) != sizeof(signature)
		    || memcmp(signature, "H4CAMPAIGN", sizeof(signature)) != 0)
			return false;

		int version = get<int>(stream);

		if (version < 21 || version > 22)
			return false;

		bool is_multi_scenario = get<unsigned char>(stream) != 0;

		flag("campaign", is_multi_scenario);
		if (!is_multi_scenario)
		{
			t_single_scenario_campaign_file_header header;

			if (!header.read(stream, NULL))
				return false;
			show(header.get_map_header(0));
			return true;
		}

		t_multi_scenario_campaign_file_header header;

		if (!header.read(stream, NULL))
			return false;
		text("name", header.m_name);
		text("description", header.m_description);
		flag("takes from campaigns", header.m_has_carry_in);
		number("campaigns", header.m_carry_in_campaigns.size());
		for (int i = 0; i < header.m_carry_in_campaigns.size(); i++)
			text("campaign name", header.m_carry_in_campaigns[i]);
		flag("gives to campaigns", header.m_can_carry_out);
		show(header.m_position_choice);
		number("maps", header.get_map_count());
		for (int map = 0; map < header.get_map_count(); map++)
		{
			number("length", header.get_map_data_end(map) - header.get_map_data_start(map));
			show(header.get_map_header(map));
		}
		return true;
	}

	// In an archive a campaign has a version of its own in front.
	bool read_campaign_resource(std::streambuf& stream)
	{
		t_campaign_file file;

		if (!file.read(stream))
			return false;

		t_counted_ptr<t_memory_buffer_counted> data = file.get_data_buffer();

		data->merge_buffers_for_read();
		return read_campaign_header(*data);
	}

	struct t_reader
	{
		char const* kind;
		bool (*read)(std::streambuf& stream);
		// The first word of the names, when it is not the kind.
		char const* prefix;
		// The maps are packed, and what unpacks them reads ahead. How much it leaves says nothing.
		bool        reads_ahead;
	};

	t_reader const k_readers[] = {
		{ "actor_sequence", read_actor_sequence },
		{ "adv_actor", read_adv_actor },
		{ "adv_object", read_adv_object },
		{ "animation", read_animation },
		{ "battlefield_preset_map", read_battlefield_preset_map },
		{ "bitmap_raw", read_bitmap_raw },
		{ "castle", read_castle },
		{ "combat_actor", read_combat_actor },
		{ "combat_header_table_cache", read_combat_header_table },
		{ "combat_object", read_combat_object },
		{ "font", read_font },
		{ "game_maps", read_campaign_resource, NULL, true },
		{ "h4c", read_campaign_header, NULL, true },
		{ "high_scores", read_high_scores },
		{ "layers", read_layers },
		{ "layers_drawn", read_drawn_layers, "layers" },
		{ "sound", read_sound },
		{ "strings", read_strings },
		{ "table", read_table },
		{ "terrain", read_terrain },
		{ "terrain_drawn", read_drawn_terrain, "terrain" },
		{ "transition", read_transitions },
	};
	int const k_reader_count = sizeof(k_readers) / sizeof(k_readers[0]);

	t_reader const* find_reader(std::string const& kind)
	{
		for (int i = 0; i < k_reader_count; i++)
		{
			if (kind == k_readers[i].kind)
				return &k_readers[i];
		}
		return NULL;
	}

	int skip_rest(std::streambuf& stream)
	{
		char bytes[0x4000];
		int  size;
		int  result = 0;

		while ((size = stream.sgetn(bytes, sizeof(bytes))) > 0)
			result += size;
		return result;
	}

	void show_resource(t_reader const& reader, std::string const& name, t_abstract_resource_file& file, int offset)
	{
		fprintf(g_fields, "@ %s %s\n", reader.kind, name.c_str());
		try
		{
			t_shared_ptr<std::streambuf> stream = file.get_stream(offset);

			if (!reader.read(*stream))
				fprintf(g_fields, "refused\n");
			else if (!reader.reads_ahead)
				number("rest", skip_rest(*stream));
		}
		catch (std::exception const&)
		{
			fprintf(g_fields, "refused\n");
		}
	}

	// The masks stand in the archive that has the terrains.
	void read_masks(t_resource_file_dir& directory, t_abstract_resource_file& file)
	{
		for (int i = 0; i < directory.get_size(); i++)
		{
			if (_stricmp(directory[i].m_name.c_str(), "transition.Transitions.h4d") == 0)
			{
				t_shared_ptr<std::streambuf> stream = file.get_stream(directory[i].m_offset);

				if (!read(*stream, g_masks))
					throw std::runtime_error("the game does not take the masks of the transitions");
				return;
			}
		}
		throw std::runtime_error("no masks of transitions in an archive with terrains");
	}

	void show_directory(t_resource_file_dir const& directory)
	{
		number("version", directory.m_version);
		number("directory", directory.m_offset);
		number("entries", directory.m_entries.size());
		for (int i = 0; i < directory.m_entries.size(); i++)
		{
			t_resource_dir_entry const& entry = directory.m_entries[i];

			text("name", entry.m_name);
			text("source", entry.m_directory);
			number("date", entry.m_date);
			text("alias", entry.m_alias);
			if (!entry.m_alias.empty())
				continue;
			number("offset", entry.m_offset);
			number("length", entry.get_length());
			number("unpacked", entry.get_uncompressed_size());
			number("compression", entry.m_compression);
		}
	}

	std::string get_name(std::string const& path)
	{
		return path.substr(path.rfind('\\') + 1);
	}

	// Shows the resources of a kind, the first word of their names; or the directory itself, as the kind "archive".
	void show_archive(std::string const& path, std::string const& kind, t_reader const* reader)
	{
		t_counted_ptr<t_shared_file>      file(new t_shared_file(path, "rb", k_os_file_system));
		t_shared_file_buffer              stream(file.get());
		t_resource_file_dir               directory;
		t_resource_file                   resources(file);
		std::vector<std::pair<int, int> > places;
		std::string                       start = (reader != NULL && reader->prefix != NULL ? reader->prefix : kind) + '.';

		if (!directory.read(stream))
			throw std::runtime_error(path + ": the game does not take this archive");
		if (reader == NULL)
		{
			fprintf(g_fields, "@ archive %s\n", get_name(path).c_str());
			show_directory(directory);
			return;
		}
		for (int i = 0; i < directory.get_size(); i++)
		{
			t_resource_dir_entry const& entry = directory[i];

			if (entry.m_alias.empty() && _strnicmp(entry.m_name.c_str(), start.c_str(), start.length()) == 0)
				places.push_back(std::make_pair(entry.m_offset, i));
		}
		std::sort(places.begin(), places.end());
		if (reader->read == read_drawn_terrain && !places.empty())
			read_masks(directory, resources);
		for (int place = 0; place < places.size(); place++)
			show_resource(*reader, get_name(path) + '/' + directory[places[place].second].m_name, resources,
			              places[place].first);
	}

	void show_file(std::string const& path, std::string const& kind, t_reader const* reader)
	{
		int length = path.length();

		if (length > 4 && _stricmp(path.c_str() + length - 4, ".h4r") == 0)
		{
			show_archive(path, kind, reader);
		}
		else
		{
			std::string         name = get_name(path);
			t_external_resource file(path.substr(0, length - name.length() - 1).c_str(), name.c_str());

			show_resource(*reader, name, file, 0);
		}
	}

	std::vector<std::string> get_lines(char const* path)
	{
		std::vector<std::string> result;
		char                     line[0x400];
		FILE*                    file = fopen(path, "rt");

		if (file == NULL)
			throw std::runtime_error(std::string(path) + " cannot be read");
		while (fgets(line, sizeof(line), file) != NULL)
			result.push_back(std::string(line, strcspn(line, "\n")));
		fclose(file);
		return result;
	}
}

int main(int count, char** arguments)
{
	if (count == 1)
	{
		printf("archive\n");
		for (int i = 0; i < k_reader_count; i++)
			printf("%s\n", k_readers[i].kind);
		return 0;
	}
	if (count != 4)
	{
		printf("usage: parity [KIND LIST FIELDS]\n");
		return 2;
	}
	try
	{
		std::string              kind = arguments[1];
		std::vector<std::string> paths = get_lines(arguments[2]);
		t_reader const*          reader = find_reader(kind);

		if (reader == NULL && kind != "archive")
			throw std::runtime_error("no reader for the kind " + kind);
		g_fields = fopen(arguments[3], "wb");
		if (g_fields == NULL)
			throw std::runtime_error(std::string(arguments[3]) + " cannot be written");
		for (int i = 0; i < paths.size(); i++)
			show_file(paths[i], kind, reader);
		if (fclose(g_fields) != 0)
			throw std::runtime_error(std::string(arguments[3]) + " is not complete");
	}
	catch (std::exception const& failure)
	{
		printf("%s\n", failure.what());
		return 1;
	}
	return 0;
}
