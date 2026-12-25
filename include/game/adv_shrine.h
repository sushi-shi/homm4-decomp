// A shrine teaches a spell to the heroes that have the skill for it.
//
// Evidence: the debug map has the classes and get_alignment, get_spell_level, get_skill_type and
// get_skill_level; the constructor, read and read_from_map have the members.
#ifndef ADV_SHRINE_H
#define ADV_SHRINE_H

#include <bitset>
#include <string>

#include "bool_array.h"
#include "linkage_data.h"
#include "owned_adv_object.h"
#include "skill_type.h"
#include "spell.h"
#include "town_type.h"

class t_adv_shrine : public t_stationary_adventure_object
{
public:
	t_adv_shrine(t_town_type alignment, int level, t_spell spell);
	t_adv_shrine(std::string const& model_name, t_qualified_adv_object_type const& type);

	t_town_type get_alignment() const
	{
		return static_cast<t_town_type>(get_minor_subtype());
	}
	t_skill_mastery get_skill_level() const
	{
		return static_cast<t_skill_mastery>(get_major_subtype());
	}
	t_skill_type get_skill_type() const;
	int          get_spell_level() const
	{
		return get_major_subtype() + 1;
	}

	virtual void        activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                                     t_adventure_frame* frame);
	virtual float       ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual std::string get_balloon_help() const;
	virtual int         get_version() const;
	virtual void        initialize(t_adventure_map& map);
	virtual bool        read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool        read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual void        right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual bool        write(std::streambuf& stream) const;

private:
	std::string replace_text(std::string text) const;

	t_spell                    m_spell;
	std::bitset<k_spell_count> m_allowed_spells;
	t_bool_array               m_visited; // by the players, who then know the spell
}; // SIZE(t_adv_shrine, 0x84)

// Becomes a shrine when the game starts.
class t_random_adv_shrine : public t_stationary_adventure_object
{
public:
	t_random_adv_shrine(std::string const& model_name);

	int get_spell_level() const
	{
		return get_major_subtype() + 1;
	}

	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool preplacement(t_adventure_map& map, int pass);
	virtual bool read_from_map(std::streambuf& stream, t_progress_handler* handler);

private:
	t_town_type                m_alignment;
	t_linkage_data             m_linkage_data;
	std::bitset<k_spell_count> m_allowed_spells;
}; // SIZE(t_random_adv_shrine, 0x90)

#endif
