// The combat that an army begins with an object of the adventure map.
//
// Evidence: the constructor 0x0080EB70 and the size that its callers allocate. The unit is saved_combat.
#ifndef COMBAT_CONTEXT_ADV_OBJECT_H
#define COMBAT_CONTEXT_ADV_OBJECT_H

#include "combat_context.h"

class t_army;

class t_combat_context_adv_object : public t_combat_context
{
public:
	t_combat_context_adv_object(t_army* attacker, t_creature_array* defender, t_adv_map_point const& location, t_town* town,
	                            t_ownable_garrisonable_adv_object const* garrison);
	virtual ~t_combat_context_adv_object();

	virtual t_combat_context_type get_type() const;
	virtual void                  on_combat_end(t_combat_result result);
	virtual bool                  read(std::streambuf& stream, t_adventure_map& map, int version);
	virtual bool                  write(std::streambuf& stream) const;

private:
	char m_unknown_cc[4];
};

#endif
