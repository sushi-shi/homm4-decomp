// What a creature or hero looks like on the battlefield, at one scale.
#ifndef COMBAT_ACTOR_MODEL_H
#define COMBAT_ACTOR_MODEL_H

#include "actor_model.h"
#include "combat_actor_model_definition.h"

class t_combat_actor_model : public t_actor_model<t_combat_actor_model_definition>
{
public:
	t_combat_actor_model(t_combat_actor_model const& other);
	t_combat_actor_model(t_cached_ptr<t_combat_actor_model_definition> definition, double scale);
	virtual ~t_combat_actor_model();

	int get_height() const
	{
		return get_definition().get_height();
	}
	int get_key_frame(t_combat_actor_action_id action) const
	{
		return get_definition().get_key_frame(action);
	}
	t_map_point_3d const& get_missile_offset(t_direction direction) const
	{
		return get_definition().get_missile_origin(direction);
	}
	int get_postwalk_distance() const
	{
		return get_definition().get_postwalk_length();
	}
	int get_prewalk_distance() const
	{
		return get_definition().get_prewalk_length();
	}
	virtual t_cached_ptr<t_actor_sequence> get_sequence_ptr(t_combat_actor_action_id action, t_direction direction) const;
	int                                    get_walk_distance() const
	{
		return get_definition().get_walk_length();
	}

protected:
	virtual t_abstract_cache<t_actor_sequence> get_cache(std::string const& name, t_screen_point const& offset) const;

private:
	mutable t_cached_ptr<t_actor_sequence> m_sequence; // the last one that was used, so it stays in memory
	double                                 m_scale;
}; // SIZE(t_combat_actor_model, 0x420)

#endif
