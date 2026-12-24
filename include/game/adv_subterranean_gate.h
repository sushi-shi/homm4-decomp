// The gates between the ground and the underground.
//
// Evidence: only what the units matched so far need is described. The debug map has the names.
#ifndef ADV_SUBTERRANEAN_GATE_H
#define ADV_SUBTERRANEAN_GATE_H

class t_adventure_map;

class t_adv_subterranean_gate
{
public:
	static void calculate_pairs(t_adventure_map* map); // each gate leads to the nearest one on the other level
};

#endif
