// Read and write the objects of a saved combat. An object that several others
// point to is stored once.
// The first time it comes with its data, later only with its number:
//
//     4            2        its data
//     +------------+--------+----------+
//     |     n      |  type  |  ......  |     n one more than there have been objects: a new one
//     +------------+--------+----------+
//     |     n      |                         n less than that: the object with this number again
//     +------------+
//     |     0      |                         no object
//     +------------+
//
// Evidence: t_combat_creature::read (0x005f97a0) and write (0x005fa430) show the battlefield and
// the stream, the debug map names get_battlefield and get_stream.
#ifndef COMBAT_READER_H
#define COMBAT_READER_H

#include <map>
#include <streambuf>
#include <vector>

#include "combat_saveable_object.h"
#include "counted_ptr.h"

class t_abstract_combat_object;
class t_attackable_obstacle;
class t_battlefield;
class t_castle_gate;
class t_combat_creature;
class t_combat_label;
class t_compound_object;
class t_object_segment;
class t_stationary_combat_object;

class t_combat_reader
{
public:
	t_combat_reader(t_battlefield& battlefield, std::streambuf& stream, unsigned short version)
		: m_version(version), m_battlefield(battlefield), m_stream(stream)
	{
	}

	t_battlefield& get_battlefield()
	{
		return m_battlefield;
	}
	std::streambuf& get_stream()
	{
		return m_stream;
	}
	unsigned short get_version() const
	{
		return m_version;
	}
	t_abstract_combat_object*   read_abstract_object();
	t_attackable_obstacle*      read_attackable_obstacle();
	t_compound_object*          read_compound_object();
	t_combat_creature*          read_creature();
	t_castle_gate*              read_gate();
	t_combat_label*             read_label();
	t_object_segment*           read_segment();
	t_stationary_combat_object* read_stationary_object();

private:
	t_combat_saveable_object* read_object();

	unsigned short                                        m_version; // of the saved combat
	t_battlefield&                                        m_battlefield;
	std::vector<t_counted_ptr<t_combat_saveable_object> > m_objects; // that were read already, the first has the number 1
	std::streambuf&                                       m_stream;
};

class t_combat_writer
{
public:
	t_combat_writer(t_battlefield const& battlefield, std::streambuf& stream)
		: m_battlefield(battlefield), m_stream(stream)
	{
	}

	t_battlefield const& get_battlefield()
	{
		return m_battlefield;
	}
	std::streambuf& get_stream()
	{
		return m_stream;
	}
	bool write(t_combat_saveable_object const* object);

private:
	t_battlefield const&                                         m_battlefield;
	std::map<t_counted_const_ptr<t_combat_saveable_object>, int> m_objects; // that are stored already, and their numbers
	std::streambuf&                                              m_stream;
};

#endif
