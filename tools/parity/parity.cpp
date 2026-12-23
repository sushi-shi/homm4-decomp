// Prints what the game's own readers find in the files of the game.
//
//     parity                    the kinds it can read, one in a line
//     parity MEMBERS FIELDS     reads the members of a pack and writes their fields
//
// MEMBERS is made by `homm4-oracle pack`, and `homm4-oracle fields` writes the same text from the Rust readers.
// The program is linked from the objects that `homm4 build` compares with heroes4.exe. Only this file is not the
// game's.
//
//     pack      member...
//     member    size(2) kind  size(2) name  size(4) bytes
//     fields    @ kind name    before each member
//               label 12       a number
//               label "a\0ab"  a string; bytes outside 0x20-0x7e, " and \ as two hexadecimal digits
//               label #12 crc  a block of bytes: size and CRC-32
//               rest 0         bytes the reader left, or "refused"
#include <exception>
#include <sstream>
#include <stdexcept>
#include <stdio.h>
#include <string>
#include <vector>

// The fields of the readers' results are printed without help from the classes.
#define private public
#define protected public
#include "memory_buffer.h"
#include "resource_file_dir.h"
#include "combat_castle.h"
#include "sound.h"
#include "streambuf_operators.h"
#include "string_table.h"
#include "table.h"
#undef private
#undef protected

namespace
{
	FILE* g_fields;

	void number(char const* label, int value)
	{
		fprintf(g_fields, "%s %d\n", label, value);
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
		unsigned char const* bytes = (unsigned char const*)data;
		unsigned int         crc = 0xffffffff;

		for (int i = 0; i < size; i++)
		{
			crc ^= bytes[i];
			for (int bit = 0; bit < 8; bit++)
				crc = crc >> 1 ^ (crc & 1 ? 0xedb88320 : 0);
		}
		fprintf(g_fields, "%s #%d %08x\n", label, size, ~crc);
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

	// A whole archive; its rest is what stands behind the directory. The reader asks for the position without saying
	// that it means the one for reading, which std::stringbuf refuses and the game's own streams do not.
	bool read_archive(std::streambuf& stream)
	{
		t_resource_file_dir directory;
		t_memory_buffer     file;
		char                bytes[0x4000];
		int                 size;

		while ((size = stream.sgetn(bytes, sizeof(bytes))) != 0)
			file.sputn(bytes, size);
		file.merge_buffers_for_read();
		if (!directory.read(file))
			return false;
		stream.pubseekpos(directory.m_offset + directory.m_length, std::ios_base::in);
		number("version", directory.m_version);
		number("offset", directory.m_offset);
		number("length", directory.m_length);
		number("entries", directory.m_entries.size());
		for (int i = 0; i < directory.m_entries.size(); i++)
		{
			t_resource_dir_entry const& entry = directory.m_entries[i];

			number("offset", entry.m_offset);
			number("length", entry.m_length);
			number("uncompressed_size", entry.m_uncompressed_size);
			number("date", entry.m_date);
			text("name", entry.m_name);
			text("directory", entry.m_directory);
			text("alias", entry.m_alias);
			number("compression", entry.m_compression);
		}
		return true;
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
		number("bits_per_sample", header.m_bits_per_sample);
		number("channels", header.m_channels);
		number("samples_per_second", header.m_samples_per_second);
		number("size", header.m_size);
		number("unknown_c", header.m_unknown_c);

		int         size = header.m_size;
		std::string samples;

		if (is_mp3)
		{
			size = get<int>(stream);
			number("compressed_size", size);
		}
		samples.resize(size);
		block("samples", samples.data(), read(stream, samples.begin(), size));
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
			text("model_name", castle.m_items[i].model_name);
			number("column", castle.m_items[i].position.column);
			number("row", castle.m_items[i].position.row);
		}
		return true;
	}

	struct t_reader
	{
		char const* kind;
		bool (*read)(std::streambuf& stream);
	};

	t_reader const k_readers[] = {
		{ "archive", read_archive },
		{ "castle", read_castle },
		{ "sound", read_sound },
		{ "strings", read_strings },
		{ "table", read_table },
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

	std::string get_bytes(FILE* members, int size)
	{
		std::string result(size, '\0');

		if (size != 0 && fread(&result[0], 1, size, members) != size)
			throw std::runtime_error("the pack ends inside a member");
		return result;
	}

	bool read_member(FILE* members)
	{
		unsigned short kind_size;
		unsigned short name_size;
		int            size;

		if (fread(&kind_size, 1, sizeof(kind_size), members) != sizeof(kind_size))
			return false;

		std::string     kind = get_bytes(members, kind_size);
		t_reader const* reader = find_reader(kind);

		if (reader == NULL)
			throw std::runtime_error("no reader for the kind " + kind);
		name_size = *(unsigned short const*)get_bytes(members, sizeof(name_size)).data();

		std::string name = get_bytes(members, name_size);

		size = *(int const*)get_bytes(members, sizeof(size)).data();

		std::stringbuf stream(get_bytes(members, size), std::ios_base::in | std::ios_base::binary);
		bool           accepted;

		fprintf(g_fields, "@ %s %s\n", kind.c_str(), name.c_str());
		try
		{
			accepted = reader->read(stream);
		}
		catch (std::exception const&)
		{
			accepted = false;
		}
		if (accepted)
			number("rest", size - (int)stream.pubseekoff(0, std::ios_base::cur, std::ios_base::in));
		else
			fprintf(g_fields, "refused\n");
		return true;
	}
}

int main(int count, char** arguments)
{
	if (count == 1)
	{
		for (int i = 0; i < k_reader_count; i++)
			printf("%s\n", k_readers[i].kind);
		return 0;
	}

	FILE* members = count == 3 ? fopen(arguments[1], "rb") : NULL;

	g_fields = members != NULL ? fopen(arguments[2], "wb") : NULL;
	if (g_fields == NULL)
	{
		printf("usage: parity [MEMBERS FIELDS]\n");
		return 2;
	}
	try
	{
		while (read_member(members))
			;
	}
	catch (std::exception const& failure)
	{
		printf("%s\n", failure.what());
		return 1;
	}
	return fclose(g_fields) == 0 ? 0 : 1;
}
