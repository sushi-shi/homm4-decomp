// What a random object of the editor's map is tied to: the game takes its alignment from a player
// or from a town with a name. A random town itself can only follow a player.
//
// Evidence: the type information has both classes and the error of the texts. The names of the
// members are ours.
#ifndef EDITOR_LINKED_OBJECT_H
#define EDITOR_LINKED_OBJECT_H

#include <iosfwd>
#include <streambuf>
#include <string>

#include "link_type.h"
#include "player_color.h"

class t_editor_linked_object_no_town
{
public:
	t_editor_linked_object_no_town();
	virtual ~t_editor_linked_object_no_town()
	{
	}

	t_random_object_link_type get_link_type() const
	{
		return m_link_type;
	}
	t_player_color get_linked_player() const
	{
		return m_linked_player;
	}
	virtual std::string get_linked_object_name() const = 0; // of the object that has the link
	bool                read(std::streambuf& stream);
	void                reset();
	void                set_link_type(t_random_object_link_type type)
	{
		m_link_type = type;
	}
	void set_linked_player(t_player_color player)
	{
		m_link_type = k_link_player;
		m_linked_player = player;
	}
	bool write(std::streambuf& stream) const;

protected:
	bool read_link(std::streambuf& stream, int version);
	bool write_link(std::streambuf& stream) const;

private:
	t_random_object_link_type m_link_type;
	t_player_color            m_linked_player; // the gray one without a link to a player
}; // SIZE(t_editor_linked_object_no_town, 0xc)

class t_editor_linked_object : public t_editor_linked_object_no_town
{
public:
	t_editor_linked_object()
	{
	}

	void               export_text(std::ostream& stream) const;
	std::string        get_linked_town_name() const
	{
		return m_linked_town_name;
	}
	bool has_text() const;
	void import_text(std::istream& stream);
	bool read(std::streambuf& stream);
	void reset()
	{
		m_linked_town_name.erase();
		t_editor_linked_object_no_town::reset();
	}
	void set_linked_town_name(std::string const& name)
	{
		set_link_type(k_link_town);
		m_linked_town_name = name;
	}
	bool write(std::streambuf& stream) const;

private:
	std::string m_linked_town_name;
}; // SIZE(t_editor_linked_object, 0x1c)

#endif
