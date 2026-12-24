// The coliseum, where a hero can fight against a creature of its strength.
//
// Evidence: partial. An object of Complete, which the debug map does not have; the names are those of homm4-symbols. Only what
// the combat uses is described.
#ifndef ADV_COLISEUM_H
#define ADV_COLISEUM_H

#include "counted_ptr.h"
#include "creature.h"
#include "single_use_object.h"

class t_adv_coliseum : public t_single_use_object
{
public:
	// The creature becomes stronger with the difficulty of the game if a player at the computer fights.
	t_counted_ptr<t_creature> get_opponent(t_creature_stack const& hero, bool is_human) const;
};

#endif
