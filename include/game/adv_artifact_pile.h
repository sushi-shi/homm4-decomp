// A pile of artifacts on the adventure map. This header has only what the scripts of a map and the combats use.
#ifndef ADV_ARTIFACT_PILE_H
#define ADV_ARTIFACT_PILE_H

#include "artifact.h"
#include "counted_ptr.h"
#include "owned_adv_object.h"

class t_adventure_map;
class t_adventure_object;
class t_artifact_list;
class t_creature_array;
class t_player;

class t_adv_artifact_pile : public t_stationary_adventure_object
{
public:
	t_adv_artifact_pile(bool at_sea);

	static void drop_graveyard_artifacts(t_creature_array& army, t_player* player);
	// `pile` becomes the one that lies there already, 0 if there is none.
	static bool is_good_creation_point(t_adv_map_point point, t_counted_ptr<t_adv_artifact_pile>& pile, t_adventure_map* map);
	// The same for the cells around an object, then for those around the army that visits it.
	static bool scan_for_good_creation_point(t_adventure_object const& object, t_creature_array const& army,
	                                         t_adv_map_point& point, t_counted_ptr<t_adv_artifact_pile>& pile);

	void add_artifacts(t_artifact_list const& artifacts, t_player* player, t_player* unknown);

private:
	unsigned char m_unknown_048[0x20]; // the on_combat_end of the coliseum (0x005EA0E0) allocates 0x78 bytes
};

#endif
