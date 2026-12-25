// A combat of two armies on the adventure map.
//
// Evidence: t_saved_combat::read (0x0080daf0) gives the size, 0xe8 bytes. The names
// of the members are ours.
#ifndef COMBAT_CONTEXT_ARMY_H
#define COMBAT_CONTEXT_ARMY_H

#include "adv_map_point.h"
#include "army.h"
#include "combat_context_adv_object.h"
#include "counted_ptr.h"

class t_combat_context_army : public t_combat_context_adv_object
{
public:
	t_combat_context_army(); // to be read
	// `origin` is where the defender came from to attack: it goes back there after it has won.
	t_combat_context_army(t_army* attacker, t_army* defender, t_adv_map_point const& origin);

	virtual t_combat_context_type get_type() const;
	virtual void                  on_combat_end(t_combat_result result);
	virtual bool                  read(std::streambuf& stream, t_adventure_map& map, t_saved_combat& saved_combat);
	virtual bool                  write(std::streambuf& stream) const;

private:
	t_counted_ptr<t_army> m_defending_army;
	bool                  m_is_restored; // from a saved game
	t_adv_map_point       m_origin;
}; // SIZE(t_combat_context_army, 0xe8)

#endif
