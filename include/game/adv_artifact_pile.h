// A pile of artifacts on the adventure map. This header has only what the scripts of a
// map and the combats use.
#ifndef ADV_ARTIFACT_PILE_H
#define ADV_ARTIFACT_PILE_H

#include <streambuf>
#include <string>

#include "adv_map_point.h"
#include "artifact.h"
#include "bool_array.h"
#include "counted_ptr.h"
#include "owned_adv_object.h"

class t_adventure_map;
class t_adventure_object;
class t_creature_array;
class t_player;

class t_adv_artifact_pile : public t_stationary_adventure_object
{
public:
	t_adv_artifact_pile(bool at_sea);
	t_adv_artifact_pile(std::string const& model_name);

	// Leaves there what the army carries, for example when it is lost. Without a map or
	// a place nothing happens.
	static void drop_graveyard_artifacts(t_creature_array& army, t_player* player);
	// `pile` becomes the one that lies there already, 0 if there is none.
	static bool is_good_creation_point(t_adv_map_point point, t_counted_ptr<t_adv_artifact_pile>& pile, t_adventure_map* map);
	// Finds a cell next to the object, best one with a pile.
	static bool scan_for_good_creation_point(t_adventure_object const& object, t_creature_array const& army,
	                                         t_adv_map_point& point, t_counted_ptr<t_adv_artifact_pile>& pile);

	void add_artifacts(t_artifact_list const& artifacts, t_player* player, t_player* enemy);

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                              t_adventure_frame* frame);
	virtual bool can_be_hidden() const;
	virtual int  get_version() const;
	virtual bool is_deleted_by_deletion_marker() const;
	virtual bool is_visible_to(int team) const;
	virtual bool read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool write(std::streambuf& stream) const;

private:
	void add_player(t_player* player);

	t_artifact_list m_artifacts;
	t_bool_array    m_visible_to; // by team
}; // SIZE(t_adv_artifact_pile, 0x78)

#endif
