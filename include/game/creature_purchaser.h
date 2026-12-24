// What the computer hires with the funds of a player.
//
// Evidence: the debug map has the class. Only what the dwellings use is described; the frames of t_adv_dwelling have the size.
#ifndef CREATURE_PURCHASER_H
#define CREATURE_PURCHASER_H

#include "adventure_ai.h"

class t_adv_dwelling;
class t_adventure_ai;
class t_creature_array;

class t_creature_purchaser
{
public:
	t_creature_purchaser(t_adv_dwelling const& dwelling, t_creature_array const& army);
	virtual ~t_creature_purchaser();

	void  go_shopping(t_adv_dwelling& dwelling, t_creature_array& army);
	float query_shopping_value(); // what the best purchases are worth

private:
	char m_unknown_4[0xa8];
};

#endif
