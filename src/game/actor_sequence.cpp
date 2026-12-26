#include "precompiled.h"

// FLAGGED FOR CLEANUP (accepted for 100%): the classes are named here in the order in which the
// original has their adjustors and type information. Nothing else in this file asks for it.
class t_bitmap_layer;
class t_paletted_layer;
class t_actor_sequence_24;
class t_image_sequence_24;

#include "actor_sequence.h"

#include "resource_traits.h"
#include "streambuf_operators.h"
#include "string_insensitive_compare.h"

#include <assert.h>
#include <map>
#include <utility>

// How often each owner uses the sequence.
typedef std::map<std::string, int, t_string_insensitive_less> t_owner_map;

class t_actor_sequence_24::t_impl
{
public:
	t_owner_map m_owners;
};

DATA_AT(0x009716f8)
char const t_resource_traits<t_actor_sequence_24>::prefix[] = "actor_sequence";
DATA_AT(0x00971708)
char const t_resource_traits<t_actor_sequence_24>::extension[] = "psd";

VA(0x0041bbc0, 0x18a)
t_actor_sequence_24::t_actor_sequence_24()
{
}

// Dead in retail (never called).
t_actor_sequence_24::t_actor_sequence_24(t_actor_sequence_24 const& other)
	: t_image_sequence_24(other), m_impl(other.m_impl)
{
}

VA(0x0041be40, 0x133)
t_actor_sequence_24::~t_actor_sequence_24()
{
}

// Dead in retail (never called).
void t_actor_sequence_24::add_owner_name(std::string const& name)
{
	assert(!name.empty());

	t_owner_map&          owners = m_impl->m_owners;
	t_owner_map::iterator owner = owners.find(name);

	if (owner != owners.end())
		owner->second++;
	else
		owners.insert(std::make_pair(name, 1));
}

// Dead in retail (never called).
void t_actor_sequence_24::clear_owner_names()
{
	m_impl->m_owners.clear();
}

// Dead in retail (never called).
int t_actor_sequence_24::get_owner_name_count() const
{
	return m_impl->m_owners.size();
}

// Dead in retail (never called).
void t_actor_sequence_24::get_owner_names(std::vector<std::string>& names) const
{
	t_owner_map const&       owners = m_impl->m_owners;
	std::vector<std::string> result;

	result.reserve(owners.size());
	for (t_owner_map::const_iterator owner = owners.begin(); owner != owners.end(); ++owner)
		result.push_back(owner->first);
	names.swap(result);
}

// Version 1 has the name of one owner behind the offset, version 2 all of them with
// the number of their uses.
VA(0x0041bf80, 0x3af)
bool t_actor_sequence_24::read(std::streambuf& stream)
{
	t_owner_map owners;

	try
	{
		int version = get<unsigned short>(stream);

		if (version < 2)
		{
			std::string name;

			if (!read_version(stream, version, &name))
				return false;
			if (!name.empty())
				owners.insert(std::make_pair(name, 1));
		}
		else if (!t_image_sequence_24::read(stream))
			return false;
		else
		{
			int count = get<unsigned short>(stream);

			while (count > 0)
			{
				std::string name;

				stream >> name;
				if (name.empty())
					return false;

				int uses = get<unsigned short>(stream);

				if (uses <= 0)
					return false;
				owners.insert(std::make_pair(name, uses));
				count--;
			}
		}
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	if (!owners.empty() || !m_impl.get_const()->m_owners.empty())
		owners.swap(m_impl->m_owners);
	return true;
}

// Dead in retail (never called).
void t_actor_sequence_24::remove_owner_name(std::string const& name)
{
	assert(!name.empty());

	t_owner_map&          owners = m_impl->m_owners;
	t_owner_map::iterator owner = owners.find(name);

	if (owner != owners.end() && --owner->second == 0)
		owners.erase(owner);
}

// Dead in retail (never called). The offset moves the place where the actor stands to (0, 0).
//
// Evidence: 344 of 345 sampled sequences in heroes4.h4r have this offset.
bool t_actor_sequence_24::set_frames(t_bitmap_group_24 const& frames)
{
	if (!t_image_sequence_24::set_frames(frames))
		return false;
	set_offset(t_screen_point(-361, -347));
	return true;
}

// Dead in retail (never called).
bool t_actor_sequence_24::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, 2);
		if (!t_image_sequence_24::write(stream))
			return false;

		t_owner_map const& owners = m_impl->m_owners;

		put<unsigned short>(stream, owners.size());
		for (t_owner_map::const_iterator owner = owners.begin(); owner != owners.end(); ++owner)
		{
			stream << owner->first;
			put<unsigned short>(stream, owner->second);
		}
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

// Dead in retail (never called).
t_actor_sequence_24& t_actor_sequence_24::operator=(t_actor_sequence_24 const& other)
{
	t_image_sequence_24::operator=(other);
	m_impl = other.m_impl;
	return *this;
}
