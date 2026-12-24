// A combat of two armies on the adventure map.
//
// Evidence: partial. t_saved_combat::read (0x0080DAF0) gives the size, 0xe8 bytes; the unit is combat_context_army.
#ifndef COMBAT_CONTEXT_ARMY_H
#define COMBAT_CONTEXT_ARMY_H

#include "combat_context.h"

class t_army;

class t_combat_context_army : public t_combat_context
{
public:
	t_combat_context_army(); // to be read
	t_combat_context_army(t_army* attacker, t_army* defender, t_adv_map_point const& location);
	virtual ~t_combat_context_army();

	virtual t_combat_context_type get_type() const;
	virtual void                  on_combat_end(t_combat_result result);
	virtual bool                  read(std::streambuf& stream, t_adventure_map& map, t_saved_combat& saved_combat);
	virtual bool                  write(std::streambuf& stream) const;

private:
	char m_unknown_cc[0xe8 - 0xcc];
};

#endif
