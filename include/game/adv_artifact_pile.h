// A pile of artifacts on the adventure map. This header has only what the scripts of a map use.
#ifndef ADV_ARTIFACT_PILE_H
#define ADV_ARTIFACT_PILE_H

#include "owned_adv_object.h"

class t_creature_array;
class t_player;

class t_adv_artifact_pile : public t_stationary_adventure_object
{
public:
	static void drop_graveyard_artifacts(t_creature_array& army, t_player* player);
};

#endif
