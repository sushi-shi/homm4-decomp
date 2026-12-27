// Goes through every sound, piece of music and film of an installed game, decodes each the way the game does, and
// says what does not open or decode. No sound comes out and no window opens.
//
//     homm4_sound_files <the folder of the installed game>
//
//     archive  "H4R" version | offset of the directory | members ... | directory
//     sound    kind | version | bits | channels | rate | size | ? |  samples, or the length of MP3 data and the data
//     film     a Bink file as it is
//
// The status is 1 if anything failed, and the last lines count the failures of each kind. The two hashes are for
// comparing one system's decoders with another's.
#include "platform/movie.h"
#include "platform/runtime.h"
#include "platform/sound.h"

#include "film.h"
#include "host.h"

// The game's own zlib.
#include "zlib.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace
{
	namespace fs = std::filesystem;

	std::map<std::string, int> g_failures;

	void fail(std::string const& member, char const* kind, std::string const& details)
	{
		std::printf("FAILED %s: %s: %s\n", member.c_str(), kind, details.c_str());
		g_failures[kind]++;
	}

	// The hash FNV-1a of 64 bits, carried on from one piece of data to the next.
	struct t_hash
	{
		std::uint64_t value = 14695981039346656037u;

		void add(void const* data, std::size_t size)
		{
			unsigned char const* bytes = static_cast<unsigned char const*>(data);

			for (std::size_t i = 0; i < size; i++)
				value = (value ^ bytes[i]) * 1099511628211u;
		}
	};

	// Numbers of the files, which have the low byte first.
	struct t_reader
	{
		std::vector<unsigned char> const& bytes;
		std::size_t                       at = 0;

		std::uint32_t number(int size)
		{
			std::uint32_t value = 0;

			for (int i = 0; i < size; i++)
				value |= static_cast<std::uint32_t>(bytes.at(at++)) << 8 * i;
			return value;
		}
		std::string text()
		{
			std::size_t length = number(2);
			std::string result(bytes.begin() + at, bytes.begin() + at + length);

			at += length;
			return result;
		}
	};

	struct t_member
	{
		std::string   name;
		std::uint32_t offset;
		std::uint32_t size;
		bool          is_packed;
		bool          is_alias;
	};

	std::vector<unsigned char> read_bytes(FILE* file, long offset, std::size_t size)
	{
		std::vector<unsigned char> bytes(size);

		fseek(file, offset, SEEK_SET);
		bytes.resize(fread(bytes.data(), 1, size, file));
		return bytes;
	}

	// The directory of an archive. Each version of the format adds a field to a record:
	//
	//     2  offset size          time name source
	//     3  offset size          time name source alias
	//     4  offset size unpacked time name source alias
	//     5  offset size unpacked time name source alias method
	std::vector<t_member> read_directory(FILE* file)
	{
		std::vector<unsigned char> header = read_bytes(file, 0, 8);
		std::vector<t_member>      members;

		if (header.size() != 8 || memcmp(header.data(), "H4R", 3) != 0)
			return members;

		int const k_stored = 1;
		int       version = header[3];

		fseek(file, 0, SEEK_END);

		std::vector<unsigned char> directory = read_bytes(file, t_reader{ header, 4 }.number(4), ftell(file));
		t_reader                   reader{ directory };

		for (std::uint32_t left = reader.number(4); left > 0; left--)
		{
			t_member member;

			member.offset = reader.number(4);
			member.size = reader.number(4);
			if (version >= 4)
				reader.number(4);
			reader.number(4);
			member.name = reader.text();
			reader.text();
			member.is_alias = version >= 3 && !reader.text().empty();
			member.is_packed = version < 5 || reader.number(4) != k_stored;
			members.push_back(member);
		}
		return members;
	}

	// A packed member is a gzip file as the game's tools write them: ten bytes without a name or a time, the
	// deflated data, a checksum and the size.
	std::vector<unsigned char> unpack(std::vector<unsigned char> const& packed)
	{
		int const                  k_gzip_header_size = 10;
		t_reader                   size{ packed, packed.size() - 4 };
		std::vector<unsigned char> data(size.number(4));
		z_stream                   stream = {};

		stream.next_in = const_cast<Bytef*>(packed.data()) + k_gzip_header_size;
		stream.avail_in = packed.size() - k_gzip_header_size;
		stream.next_out = data.data();
		stream.avail_out = data.size();
		// Without zlib's own header.
		inflateInit2(&stream, -MAX_WBITS);
		if (inflate(&stream, Z_FINISH) != Z_STREAM_END)
			data.clear();
		inflateEnd(&stream);
		return data;
	}

	bool is_silent(void const* samples, std::size_t size, int bytes_per_sample)
	{
		unsigned char const* bytes = static_cast<unsigned char const*>(samples);

		for (std::size_t i = bytes_per_sample; i < size; i++)
			if (bytes[i] != bytes[i - bytes_per_sample])
				return false;
		return true;
	}

	struct t_mp3_data
	{
		unsigned char const* bytes;
		std::size_t          left;
	};

	int read_mp3_data(void* user, void* data, int size)
	{
		t_mp3_data& mp3 = *static_cast<t_mp3_data*>(user);
		std::size_t count = std::min<std::size_t>(size, mp3.left);

		memcpy(data, mp3.bytes, count);
		mp3.bytes += count;
		mp3.left -= count;
		return count;
	}

	struct t_totals
	{
		int          sounds = 0;
		int          music = 0;
		int          films = 0;
		int          film_sounds = 0;
		int          silent_film_sounds = 0;
		std::int64_t sound_bytes = 0;
		std::int64_t pictures = 0;
		t_hash       sound_hash;
		t_hash       picture_hash;
		// How many MP3 sounds decode to this many bytes more than their header says.
		std::map<std::int64_t, int> longer;
	};

	// The header of a sound as t_sound_header::read takes it, after the byte that says whether MP3 data follow.
	void check_sound(std::string const& name, std::vector<unsigned char> const& member, t_totals& totals)
	{
		std::size_t const k_header_size = 15;
		t_reader          reader{ member };

		if (member.size() < k_header_size)
		{
			fail(name, "sound header", "the member has " + std::to_string(member.size()) + " bytes");
			return;
		}

		bool          is_mp3 = reader.number(1) != 0;
		int           version = reader.number(2);
		int           bits = reader.number(1);
		int           channels = reader.number(1);
		int           rate = reader.number(4);
		std::uint32_t size = reader.number(4);

		if (version != 0 || (bits != 8 && bits != 16) || (channels != 1 && channels != 2) || rate <= 0)
		{
			fail(name, "sound header", "version " + std::to_string(version) + ", " + std::to_string(bits) + " bits, "
			                               + std::to_string(channels) + " channels, " + std::to_string(rate) + " Hz");
			return;
		}
		if (!is_mp3)
		{
			unsigned char const* samples = member.data() + k_header_size;
			std::size_t          stored = member.size() - k_header_size;

			totals.sounds++;
			if (stored != size || size % (channels * bits / 8) != 0)
				fail(name, "sound size", std::to_string(stored) + " bytes of samples, the header says " + std::to_string(size));
			else if (is_silent(samples, size, bits / 8))
				fail(name, "silent sound", std::to_string(size) + " bytes");
			totals.sound_bytes += stored;
			totals.sound_hash.add(samples, stored);
			return;
		}

		// The game gives the decoder the data up to the end of the member, whatever the length in front of it says.
		t_mp3_data               data = { member.data() + k_header_size + 4, member.size() - k_header_size - 4 };
		platform::t_mp3_decoder* decoder = platform::open_mp3_decoder(read_mp3_data, &data);
		std::vector<char>        piece(1 << 16);
		std::int64_t             decoded = 0;
		bool                     silent = true;

		totals.music++;
		if (decoder == nullptr)
		{
			fail(name, "MP3 decoder", "does not open");
			return;
		}
		for (;;)
		{
			int count = platform::decode_mp3(decoder, piece.data(), piece.size());

			silent = silent && is_silent(piece.data(), count, sizeof(std::int16_t));
			totals.sound_hash.add(piece.data(), count);
			decoded += count;
			if (count < static_cast<int>(piece.size()))
				break;
		}
		platform::close_mp3_decoder(decoder);
		totals.sound_bytes += decoded;
		totals.longer[decoded - size]++;
		// The headers of the game's sounds are up to three frames of 4608 bytes short of what the data hold.
		if (decoded < size || decoded - size > 3 * 4608)
			fail(name, "MP3 length", "decodes to " + std::to_string(decoded) + " bytes, the header says " + std::to_string(size));
		else if (silent)
			fail(name, "silent sound", std::to_string(decoded) + " bytes");
	}

	// The game hands the archive over, standing at the film.
	void check_film(std::string const& name, FILE* archive, long offset, t_totals& totals)
	{
		fseek(archive, offset, SEEK_SET);

		platform::t_movie* movie = platform::open_movie(archive, false, 0);

		totals.films++;
		if (movie == nullptr)
		{
			fail(name, "film", "does not open");
			return;
		}

		int                        width = platform::movie_width(movie);
		int                        height = platform::movie_height(movie);
		int                        frames = platform::movie_frame_count(movie);
		std::vector<std::uint16_t> pixels(width * height);

		for (int frame = 1; frame <= frames; frame++)
		{
			if (platform::movie_frame_number(movie) != frame)
				fail(name, "film picture", "picture " + std::to_string(frame) + " has the number "
				                               + std::to_string(platform::movie_frame_number(movie)));
			platform::decode_movie_frame(movie);
			if (platform::movie_changed_rect_count(movie) != 1)
				fail(name, "film picture", "picture " + std::to_string(frame) + " of " + std::to_string(frames)
				                               + " does not decode");
			platform::copy_movie_frame(movie, pixels.data(), width * sizeof(std::uint16_t), height);
			totals.picture_hash.add(pixels.data(), pixels.size() * sizeof(std::uint16_t));
			platform::next_movie_frame(movie);
		}
		totals.pictures += frames;
		platform::close_movie(movie);

		// The sound track, from the decoder itself: it is as long as the pictures.
		fseek(archive, offset, SEEK_SET);

		std::unique_ptr<platform::film::t_decoder> decoder = platform::film::t_decoder::open(archive, std::nullopt);
		platform::film::t_format const&            format = decoder->format();
		std::vector<std::int16_t>                  samples;

		if (format.sound_channels == 0)
			return;
		for (int frame = 0; frame < frames; frame++)
			decoder->decode_picture(samples);

		double sound_seconds = static_cast<double>(samples.size() / format.sound_channels) / format.samples_per_second;
		double picture_seconds = static_cast<double>(frames) * format.rate_divisor / format.rate;

		totals.film_sounds++;
		totals.sound_bytes += samples.size() * sizeof(std::int16_t);
		// The sound of a film is decoded with the processor's own arithmetic and may differ in the last bit from
		// system to system, so it is not hashed. It lasts a few hundredths of a second longer than the pictures.
		if (sound_seconds < picture_seconds || sound_seconds > picture_seconds + 0.1)
			fail(name, "film sound", std::to_string(sound_seconds) + " s of sound for " + std::to_string(picture_seconds)
			                             + " s of pictures");
		// One film of the game has a track of silence: bink.win_battle_loop.
		if (is_silent(samples.data(), samples.size() * sizeof(std::int16_t), sizeof(std::int16_t)))
			totals.silent_film_sounds++;
	}

	bool begins_with(std::string const& name, char const* kind)
	{
		return platform::strnicmp(name.c_str(), kind, strlen(kind)) == 0;
	}

	void check_archive(fs::path const& path, t_totals& totals)
	{
		FILE*       file = fopen(path.c_str(), "rb");
		std::string archive = path.filename().string();

		for (t_member const& member : read_directory(file))
		{
			std::string name = archive + " " + member.name;

			if (member.is_alias)
				continue;
			if (begins_with(member.name, "sound."))
			{
				std::vector<unsigned char> bytes = read_bytes(file, member.offset, member.size);

				if (member.is_packed)
					bytes = unpack(bytes);
				check_sound(name, bytes, totals);
			}
			else if (begins_with(member.name, "bink."))
			{
				if (member.is_packed)
					fail(name, "film", "it is packed, and the game plays a film from its archive");
				else
					check_film(name, file, member.offset, totals);
			}
		}
		fclose(file);
	}
}

int main(int argument_count, char** arguments)
{
	if (argument_count != 2)
	{
		std::fprintf(stderr, "usage: %s <the folder of the installed game>\n", arguments[0]);
		return 2;
	}

	t_totals              totals;
	std::vector<fs::path> archives;

	// The archives are in the folder Data, whatever the case of the names.
	for (fs::directory_entry const& folder : fs::directory_iterator(arguments[1]))
	{
		if (!folder.is_directory() || platform::stricmp(folder.path().filename().c_str(), "data") != 0)
			continue;
		for (fs::directory_entry const& entry : fs::directory_iterator(folder.path()))
			if (platform::stricmp(entry.path().extension().c_str(), ".h4r") == 0)
				archives.push_back(entry.path());
	}
	std::sort(archives.begin(), archives.end());
	for (fs::path const& archive : archives)
		check_archive(archive, totals);

	std::printf("%d sounds, %d of MP3 data, %d films with %lld pictures in %zu archives\n", totals.sounds, totals.music,
	            totals.films, static_cast<long long>(totals.pictures), archives.size());
	std::printf("%d films have sound, %d of them only silence\n", totals.film_sounds, totals.silent_film_sounds);
	if (totals.film_sounds != 0 && totals.silent_film_sounds == totals.film_sounds)
		fail("films", "silent film", "the sound of every film is silent");
	std::printf("%lld bytes of samples, hash %016llx; pictures, hash %016llx\n", static_cast<long long>(totals.sound_bytes),
	            static_cast<unsigned long long>(totals.sound_hash.value),
	            static_cast<unsigned long long>(totals.picture_hash.value));
	for (auto const& [bytes, count] : totals.longer)
		std::printf("%d MP3 sounds decode to %lld bytes more than their header says\n", count, static_cast<long long>(bytes));
	if (platform::host::reported())
	{
		std::printf("FAILED: the platform reported what it cannot do, see the lines with NOT SUPPORTED\n");
		g_failures["report"]++;
	}
	for (auto const& [kind, count] : g_failures)
		std::printf("%d failures: %s\n", count, kind.c_str());
	if (totals.sounds + totals.music + totals.films == 0)
	{
		std::printf("FAILED: no archives with sounds or films in %s\n", arguments[1]);
		return 1;
	}
	return g_failures.empty() ? 0 : 1;
}
