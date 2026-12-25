// The images of one movement of an actor, together with the actors that use them.
#ifndef ACTOR_SEQUENCE_H
#define ACTOR_SEQUENCE_H

#include "copy_on_write_ptr.h"
#include "image_sequence.h"
#include "resource_traits.h"
#include "string_insensitive_compare.h"

#include <map>
#include <streambuf>
#include <string>
#include <vector>

// As it stands in the resource files. The owners are for the editor that made the files.
class t_actor_sequence_24 : public t_image_sequence_24
{
public:
	t_actor_sequence_24();
	t_actor_sequence_24(t_actor_sequence_24 const& other);
	virtual ~t_actor_sequence_24();

	t_actor_sequence_24& operator=(t_actor_sequence_24 const& other);

	void add_owner_name(std::string const& name);
	void clear_owner_names();
	int  get_owner_name_count() const;
	void get_owner_names(std::vector<std::string>& names) const;
	bool read(std::streambuf& stream);
	void remove_owner_name(std::string const& name);
	// Gives the sequence the offset of all actors as well.
	bool set_frames(t_bitmap_group_24 const& frames);
	bool write(std::streambuf& stream) const;

private:
	// How often each owner uses the sequence.
	typedef std::map<std::string, int, t_string_insensitive_less> t_owner_map;

	class t_impl
	{
	public:
		t_owner_map m_owners;
	};

	t_copy_on_write_ptr<t_impl> m_impl;
};

template <>
class t_resource_traits<t_actor_sequence_24>
{
public:
	static char const prefix[];
	static char const extension[];
};

inline bool read(std::streambuf& stream, t_actor_sequence_24& sequence)
{
	return sequence.read(stream);
}

// In the colors of the screen.
class t_actor_sequence : public t_image_sequence
{
public:
	t_actor_sequence(t_actor_sequence_24 const& sequence, t_screen_point const& offset = t_screen_point(0, 0))
		: t_image_sequence(sequence, offset)
	{
	}
	t_actor_sequence(t_actor_sequence_24 const& sequence, double scale, t_screen_point const& offset)
		: t_image_sequence(sequence, scale, offset)
	{
	}
}; // SIZE(t_actor_sequence, 0x68)

#endif
