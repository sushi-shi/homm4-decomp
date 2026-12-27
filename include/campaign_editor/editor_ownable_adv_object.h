// What an object of the editor's map that somebody owns has beside the map's own class. Armies,
// towns, garrisons and dwellings can also be the start of a player.
//
// Evidence: the three classes are in the type information, and their tables have the order of the
// functions. The names of the members are ours.
#ifndef EDITOR_OWNABLE_ADV_OBJECT_H
#define EDITOR_OWNABLE_ADV_OBJECT_H

#include <bitset>

#include "player_color.h"
#include "town_type.h"

class t_editor_adv_object;

class t_editor_ownable_adv_object
{
public:
	t_editor_ownable_adv_object(t_player_color owner = k_player_gray)
		: m_owner(owner)
	{
	}
	virtual ~t_editor_ownable_adv_object() = 0;

	virtual t_editor_adv_object&       get_object() = 0;
	virtual t_editor_adv_object const& get_object() const = 0;
	t_player_color                     get_owner() const
	{
		return m_owner;
	}
	virtual void set_owner(t_player_color owner);

private:
	t_player_color m_owner;
}; // SIZE(t_editor_ownable_adv_object, 0x8)

// Something that keeps the player who owns it in the game.
class t_editor_abstract_playable_adv_object
{
public:
	typedef std::bitset<k_town_type_count> t_alignment_set;

	virtual void                       get_alignments(t_alignment_set& result) const = 0; // of what is in it, or its own
	virtual t_editor_adv_object&       get_object() = 0;
	virtual t_editor_adv_object const& get_object() const = 0;
	virtual t_player_color             get_owner() const = 0;
	virtual bool                       is_playable() const
	{
		return true;
	}
	virtual void set_owner(t_player_color owner) = 0;

protected:
	~t_editor_abstract_playable_adv_object()
	{
	}
}; // SIZE(t_editor_abstract_playable_adv_object, 0x4)

class t_editor_playable_adv_object : public t_editor_ownable_adv_object, public t_editor_abstract_playable_adv_object
{
public:
	virtual ~t_editor_playable_adv_object() = 0;

	virtual t_editor_adv_object&       get_object() = 0;
	virtual t_editor_adv_object const& get_object() const = 0;
	virtual t_player_color             get_owner() const;
	virtual void                       set_owner(t_player_color owner);
}; // SIZE(t_editor_playable_adv_object, 0xc)

#endif
