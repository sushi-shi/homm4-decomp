// The combat that an army begins with an object of the adventure map.
//
// Evidence: the constructor 0x0080eb70 and the size that its callers allocate.
// The unit is saved_combat.
#ifndef COMBAT_CONTEXT_ADV_OBJECT_H
#define COMBAT_CONTEXT_ADV_OBJECT_H

#include "army.h"
#include "combat_context.h"
#include "counted_ptr.h"

class t_combat_context_adv_object : public t_combat_context
{
public:
	t_combat_context_adv_object(); // to be read
	t_combat_context_adv_object(t_army* attacker, t_creature_array* defender, t_adv_map_point const& location, t_town* town,
	                            t_ownable_garrisonable_adv_object const* garrison);

	virtual t_combat_context_type get_type() const;
	virtual void                  on_combat_end(t_combat_result result);
	virtual bool                  read(std::streambuf& stream, t_adventure_map& map, t_saved_combat& saved_combat);
	virtual bool                  save_allowed() const;
	virtual bool                  write(std::streambuf& stream) const;

private:
	t_counted_ptr<t_army> m_army; // the attacker
}; // SIZE(t_combat_context_adv_object, 0xd0)

#endif
