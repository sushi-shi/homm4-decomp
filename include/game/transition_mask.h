// The shapes in which one kind of ground runs into another, and those of the roads.
//
// A mask covers a tile, a diamond of 64 by 32 pixels. It keeps only the pixels inside of
// the diamond, column after column, with one bit or four bits for each pixel. Every
// column starts at a new byte.
#ifndef TRANSITION_MASK_H
#define TRANSITION_MASK_H

#include <streambuf>
#include <string>
#include <vector>

#include "resource_traits.h"
#include "tile_size.h"

class t_transition_mask
{
public:
	// The first row of each column, and the row behind its last one. The diamond has 31 rows:
	//
	//      column  0               32             63
	//      row  0                 ##
	//           7          ################
	//          15  ################################
	//          16   ##############################
	//          23          ################
	//          30                 ##
	static int const k_column_start[];
	static int const k_column_stop[];

	t_transition_mask();
	t_transition_mask(t_transition_mask const& other);
	~t_transition_mask();
	t_transition_mask& operator=(t_transition_mask const& other);

	void create(int bits);
	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;

	// Which sides and corners of the tile the mask is made for.
	int get_code() const
	{
		return m_code;
	}
	// The bits of a pixel, 1 or 4.
	int get_bits() const
	{
		return m_bits;
	}
	unsigned char const* get_column(int column) const
	{
		return m_data + k_offsets[m_bits == 4][column];
	}
	// The pixels of a column, one bit for each; the lowest is the topmost pixel. Only a
	// mask of one bit has them.
	unsigned long get_column_mask(int column) const
	{
		// The last columns have only a byte each, and nothing stands behind them.
		if (column > 60)
			return *get_column(column);
		return *reinterpret_cast<unsigned long const*>(get_column(column));
	}

protected:
	void copy(t_transition_mask const& other);
	int  get_data_size() const
	{
		return k_offsets[m_bits == 4][k_adventure_tile_width - 1] + 1;
	}

	// Where each column starts in the data, for one bit and for four bits.
	//
	// Each column begins with a new byte, and its upper pixels have the lower bits:
	//
	//    columns         0..7   8..15   16..23     24..39     40..47   48..55   56..63
	//    pixels          1..7   9..15   17..23   25..31..25   23..17   15..9     7..1
	//    bytes, 1 bit     1       2        3          4          3        2        1     160 in all
	//    bytes, 4 bits   1..4   5..8     9..12   13..16..13   12..9     8..5     4..1    544 in all
	static int const k_offsets[][k_adventure_tile_width];

	int            m_code;
	unsigned char  m_bits;
	unsigned char* m_data;
}; // SIZE(t_transition_mask, 0xc)

// The masks of one kind, for example "road 1".
class t_transition_set : public std::vector<t_transition_mask>
{
public:
	std::string get_name() const
	{
		return m_name;
	}
	// Dead in retail (never called).
	//
	// Evidence: insert() and erase() of the vector of sets (0x008c54c0, 0x008c57b0) are those of
	// the game only if an inline function of the class copies a string or a whole set. That it is
	// this one, and its name, are ours.
	void set_name(std::string const& name)
	{
		m_name = name;
	}
	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;

protected:
	std::string m_name;
}; // SIZE(t_transition_set, 0x20)

class t_transition_set_array : public std::vector<t_transition_set>
{
};

template <>
class t_resource_traits<t_transition_set_array>
{
public:
	static char const prefix[];
	static char const extension[];
};

bool read(std::streambuf& stream, t_transition_set_array& array);
bool write(std::streambuf& stream, t_transition_set_array const& array);

#endif
