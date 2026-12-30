// What a combat needs from the place where it began, and what the place learns about its end.
//
// Evidence: the constructor 0x0080e6c0 stores the armies, the garrison, the place and the town, and
// builds the two armies of the losses. The table of virtual functions of t_combat_context_army is
// in the order of the alphabet. allows_auto_arrange and keeps_artifacts are names of homm4-symbols.
#ifndef COMBAT_CONTEXT_H
#define COMBAT_CONTEXT_H

#include <streambuf>

#include "adv_map_point.h"
#include "combat_side.h"
#include "counted_object.h"
#include "creature_array.h"

class t_adventure_frame;
class t_adventure_map;
class t_ownable_garrisonable_adv_object;
class t_saved_combat;
class t_town;

enum t_combat_result;

enum t_combat_context_type
{
	k_combat_context_adv_object,
	k_combat_context_army,
	k_combat_context_unknown_2,
	k_combat_context_remote,
	k_combat_context_script,
	k_combat_context_coliseum
};

class t_combat_context : public t_counted_object
{
public:
	virtual ~t_combat_context();

	t_creature_array*  get_attacker() const
	{
		return m_attacker;
	}
	t_creature_array* get_defender() const
	{
		return m_defender;
	}
	t_ownable_garrisonable_adv_object const* get_garrison() const
	{
		return m_garrison;
	}
	t_town* get_town() const
	{
		return m_town;
	}
	t_adventure_frame* get_adventure_frame() const; // NULL if the combat did not begin on an adventure map
	t_adventure_map*   get_adventure_map() const;
	t_creature_array*  get_losses()
	{
		return m_losses;
	}
	t_adv_map_point const& get_location() const
	{
		return m_location;
	}

	bool was_cursor_visible() const
	{
		return m_was_cursor_visible;
	}
	void set_cursor_visible(bool visible)
	{
		m_was_cursor_visible = visible;
	}

	virtual bool                  allows_auto_arrange(bool is_defender) const;
	virtual bool const*           get_are_real_armies() const; // for the attacker and for the defender
	virtual t_combat_context_type get_type() const = 0;
	virtual bool                  keeps_artifacts() const;
	virtual void                  on_combat_end(t_combat_result result) = 0;
	virtual bool                  read(std::streambuf& stream, t_adventure_map& map, t_saved_combat& saved_combat) = 0;
	virtual bool                  save_allowed() const;
	virtual bool                  write(std::streambuf& stream) const = 0;

protected:
	t_combat_context() // to be read
	{
		m_attacker = NULL;
		m_defender = NULL;
		m_garrison = NULL;
		m_town = NULL;
		m_was_cursor_visible = true;
	}
	t_combat_context(t_creature_array* attacker, t_creature_array* defender, t_adv_map_point const& location, t_town* town,
	                 t_ownable_garrisonable_adv_object const* garrison);

	// What all kinds of combats store. The second reads the version itself.
	bool base_read(std::streambuf& stream, t_adventure_map& map, int version, t_saved_combat& saved_combat);
	bool base_read(std::streambuf& stream, t_adventure_map& map, t_saved_combat& saved_combat);

	t_creature_array*                        m_attacker;
	t_creature_array*                        m_defender;
	t_ownable_garrisonable_adv_object const* m_garrison;
	t_adv_map_point                          m_location;
	t_creature_array                         m_losses[k_combat_side_count];
	t_town*                                  m_town;
	bool                                     m_was_cursor_visible;
}; // SIZE(t_combat_context, 0xcc)

#endif
