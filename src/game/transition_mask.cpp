#include "precompiled.h"

#include "transition_mask.h"

#include <memory.h>

#include "streambuf_operators.h"

DATA_AT(0x009977c0)
char const t_resource_traits<t_transition_set_array>::prefix[] = "transition";
DATA_AT(0x009977cc)
char const t_resource_traits<t_transition_set_array>::extension[] = "psd";

DATA_AT(0x009977d0)
int const t_transition_mask::k_offsets[][k_adventure_tile_width] = {
	{
		0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 14, 16, 18, 20, 22, 24, 27, 30, 33, 36, 39, 42, 45, 48, 52, 56, 60, 64, 68, 72, 76, 80, 84, 88, 92,
		96, 100, 104, 108, 112, 115, 118, 121, 124, 127, 130, 133, 136, 138, 140, 142, 144, 146, 148, 150, 152, 153, 154, 155, 156,
		157, 158, 159,
	},
	{
		0, 1, 2, 4, 6, 9, 12, 16, 20, 25, 30, 36, 42, 49, 56, 64, 72, 81, 90, 100, 110, 121, 132, 144, 156, 169, 182, 196, 210, 225, 240,
		256, 272, 288, 304, 319, 334, 348, 362, 375, 388, 400, 412, 423, 434, 444, 454, 463, 472, 480, 488, 495, 502, 508, 514, 519,
		524, 528, 532, 535, 538, 540, 542, 543,
	},
};

DATA_AT(0x009979d0)
int const t_transition_mask::k_column_start[] = {
	15, 15, 14, 14, 13, 13, 12, 12, 11, 11, 10, 10, 9, 9, 8, 8, 7, 7, 6, 6, 5, 5, 4, 4, 3, 3, 2, 2, 1, 1, 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5,
	6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 15,
};

DATA_AT(0x00997ad0)
int const t_transition_mask::k_column_stop[] = {
	16, 16, 17, 17, 18, 18, 19, 19, 20, 20, 21, 21, 22, 22, 23, 23, 24, 24, 25, 25, 26, 26, 27, 27, 28, 28, 29, 29, 30, 30, 31, 31, 31,
	31, 30, 30, 29, 29, 28, 28, 27, 27, 26, 26, 25, 25, 24, 24, 23, 23, 22, 22, 21, 21, 20, 20, 19, 19, 18, 18, 17, 17, 16, 16,
};

t_transition_mask::t_transition_mask()
{
	m_data = NULL;
	m_bits = 0;
	m_code = 0;
}

t_transition_mask::t_transition_mask(t_transition_mask const& other)
{
	copy(other);
}

VA(0x008c4d80, 0x78)
t_transition_mask& t_transition_mask::operator=(t_transition_mask const& other)
{
	if (m_data != NULL)
		delete[] m_data;
	copy(other);
	return *this;
}

VA(0x008c4e00, 0x5f)
void t_transition_mask::copy(t_transition_mask const& other)
{
	m_bits = other.m_bits;
	m_code = other.m_code;
	m_data = NULL;
	if (other.m_data != NULL)
	{
		int size = get_data_size();

		m_data = new unsigned char[size];
		memcpy(m_data, other.m_data, size);
	}
}

VA(0x008c4e60, 0xf)
t_transition_mask::~t_transition_mask()
{
	if (m_data != NULL)
		delete[] m_data;
}

// Dead in retail (never called): only a tool that makes masks needs it.
void t_transition_mask::create(int bits)
{
	// Chosen for the match, not proven: the debug build has 4 bytes in its frame here that nothing
	// reads; the name is ours.
	int size;

	if (m_bits == bits && m_data != NULL)
		return;
	m_bits = bits;
	if (m_data != NULL)
		delete[] m_data;
	m_data = new unsigned char[get_data_size()];
}

// Retail bug: nothing checks that the file still has the pixels.
VA(0x008c4e70, 0xac)
bool t_transition_mask::read(std::streambuf& stream)
{
	unsigned char old_bits = m_bits;
	int           size;

	stream >> m_code >> m_bits;
	size = get_data_size();
	if (m_bits != old_bits)
	{
		if (m_data != NULL)
			delete[] m_data;
		m_data = new unsigned char[size];
	}
	::read(stream, m_data, size);
	return true;
}

// Dead in retail (never called).
bool t_transition_mask::write(std::streambuf& stream) const
{
	stream << m_code << m_bits;
	if (m_data != NULL)
		::write(stream, m_data, get_data_size());
	return true;
}

bool t_transition_set::read(std::streambuf& stream)
{
	int      count;
	iterator mask;

	if (!read_string16(stream, m_name))
		return false;
	stream >> count;
	if (count < 0 || count > 1000)
		return false;
	resize(count);
	for (mask = begin(); mask != end(); mask++)
	{
		if (!mask->read(stream))
			return false;
	}
	return true;
}

// Dead in retail (never called).
bool t_transition_set::write(std::streambuf& stream) const
{
	const_iterator mask;

	if (!write_string16(stream, m_name))
		return false;
	stream << size();
	for (mask = begin(); mask != end(); mask++)
	{
		if (!mask->write(stream))
			return false;
	}
	return true;
}

// One byte with the number of sets, and then each set. What stands behind the double line comes
// once for each mask of the set:
//
//      +--------+------+-------++------+------+------------+
//      | length | name | count || code | bits |   pixels   |
//      +--------+------+-------++------+------+------------+
//           2    length    4        4      1    160 or 544   bytes
VA(0x008c4f20, 0x24e)
bool read(std::streambuf& stream, t_transition_set_array& array)
{
	int count = stream.sbumpc();

	array.resize(count);
	for (int i = 0; i < count; i++)
	{
		if (!array[i].read(stream))
			return false;
	}
	return true;
}

// Dead in retail (never called).
bool write(std::streambuf& stream, t_transition_set_array const& array)
{
	stream.sputc(array.size());
	for (int i = 0; i < array.size(); i++)
	{
		if (!array[i].write(stream))
			return false;
	}
	return true;
}
