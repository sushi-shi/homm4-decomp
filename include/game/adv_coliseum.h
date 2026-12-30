// The coliseum, where a hero can fight against a creature of its strength.
//
// Evidence: an object of Complete, which the debug map does not have. The type information names
// the class; the name of get_opponent is a proposal of homm4-symbols.
#ifndef ADV_COLISEUM_H
#define ADV_COLISEUM_H

#include "counted_ptr.h"
#include "creature.h"
#include "single_use_object.h"

class t_adv_coliseum : public t_single_use_object
{
public:
	t_adv_coliseum(std::string const& model_name);
	virtual ~t_adv_coliseum();

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame);
	// The creature becomes stronger with the difficulty of the game if a player
	// at the computer fights.
	t_counted_ptr<t_creature> get_opponent(t_creature_stack const& hero, bool is_human) const;

protected:
	virtual void visit(t_hero* hero);
}; // SIZE(t_adv_coliseum, 0x5c)

#endif
