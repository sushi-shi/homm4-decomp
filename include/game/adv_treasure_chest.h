// A treasure chest holds gold, which the player can turn into experience, or an artifact.
#ifndef ADV_TREASURE_CHEST_H
#define ADV_TREASURE_CHEST_H

#include "fixed_ints.h"
#include "artifact_type.h"
#include "owned_adv_object.h"

class t_player;

i32 const k_gold_minus_experience = 500; // a hero gets so much less experience than the chest has gold

class t_adv_treasure_chest : public t_stationary_adventure_object
{
public:
	t_adv_treasure_chest(std::string const& model_name);

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, i32 move_cost) const;

	i32 get_gold()
	{
		return m_gold;
	}

protected:
	virtual void initialize(t_adventure_map& map);
	virtual bool read(std::streambuf& stream, t_qualified_adv_object_type const& type, i32 version);
	virtual bool write(std::streambuf& stream) const;

	void give_artifact(t_army* army, t_level_map_point_2d point, t_direction direction, t_adventure_frame* frame);
	void give_gold(t_player* player, t_level_map_point_2d point);

private:
	i32             m_gold; // 0 if it holds an artifact
	t_artifact_type m_artifact;
};

#endif
