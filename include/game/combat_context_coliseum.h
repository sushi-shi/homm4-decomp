// A combat in the coliseum of the adventure map.
//
// Evidence: a class of Complete; the names of the classes are those of homm4-symbols, the names of
// the members are ours. t_saved_combat::read (0x0080daf0) gives the size, 0xe4 bytes.
#ifndef COMBAT_CONTEXT_COLISEUM_H
#define COMBAT_CONTEXT_COLISEUM_H

#include "adv_coliseum.h"
#include "army.h"
#include "combat_context.h"
#include "counted_ptr.h"
#include "creature.h"
#include "creature_array_wrapper.h"

class t_hero;

class t_combat_context_coliseum : public t_combat_context
{
public:
	t_combat_context_coliseum(); // to be read
	t_combat_context_coliseum(t_army* army, t_hero* hero, t_adv_coliseum* coliseum);
	virtual ~t_combat_context_coliseum();

	virtual bool                  allows_auto_arrange(bool is_defender) const;
	virtual bool const*           get_are_real_armies() const;
	virtual t_combat_context_type get_type() const;
	virtual bool                  keeps_artifacts() const;
	virtual void                  on_combat_end(t_combat_result result);
	virtual bool                  read(std::streambuf& stream, t_adventure_map& map, t_saved_combat& saved_combat);
	virtual bool                  save_allowed() const;
	virtual bool                  write(std::streambuf& stream) const;

private:
	t_counted_ptr<t_adv_coliseum>           m_coliseum;
	t_counted_ptr<t_creature_array_wrapper> m_defenders;
	t_counted_ptr<t_creature_array_wrapper> m_attackers;  // the hero alone
	int                                     m_hero_index; // in the army and among the attackers
	t_counted_ptr<t_army>                   m_army;       // has a copy of the hero until the combat ends
	t_counted_ptr<t_creature>               m_opponent;
}; // SIZE(t_combat_context_coliseum, 0xe4)

#endif
