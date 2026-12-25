// The action that lets an army fight against creatures that the author of the map chose.
#ifndef SCRIPT_COMBAT_H
#define SCRIPT_COMBAT_H

#include "adv_map_point.h"
#include "script_branch_action.h"
#include "script_target_type.h"
#include "shared_ptr.h"

class t_adventure_map;
class t_creature_array;
class t_player;

class t_script_combat : public t_script_branch_action
{
public:
	t_script_combat();
	t_script_combat(t_script_combat const& other);
	virtual ~t_script_combat();

	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	t_script_combat& operator=(t_script_combat const& other);

	t_creature_array const& get_opponents() const
	{
		return *m_opponents;
	}
	t_script_army_target get_target() const
	{
		return m_target;
	}

protected:
	virtual bool choose_branch(t_script_context_hero const& context) const;
	virtual bool choose_branch(t_script_context_town const& context) const;
	virtual bool choose_branch(t_script_context_object const& context) const;
	virtual bool choose_branch(t_script_context_army const& context) const;
	virtual bool choose_branch(t_script_context_global const& context) const;

private:
	bool do_action(t_adventure_map* map, t_creature_array* army, t_player* player, t_adv_map_point const& point) const;

	t_script_army_target           m_target;
	t_shared_ptr<t_creature_array> m_opponents;
}; // SIZE(t_script_combat, 0x20)

template <>
class t_script_action<k_script_combat> : public t_script_action_base<k_script_combat, t_script_combat>
{
};

#endif
