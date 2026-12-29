// An obstacle that can be broken: the gate of a castle or a summoned rock.
//
// Evidence: the constructor 0x00556240 gives the layout, read (0x00556720) the last two members;
// the names of the functions are those of the debug build.
#ifndef ATTACKABLE_OBSTACLE_H
#define ATTACKABLE_OBSTACLE_H

#include "abstract_combat_object.h"
#include "attackable_object.h"
#include "combat_object_list.h"
#include "compound_object.h"

class t_stationary_combat_object;

class t_attackable_obstacle : public t_attackable_object, public t_compound_object
{
public:
	t_attackable_obstacle()
	{
		m_center_segment = NULL;
		m_hit_points = 0;
	}
	t_attackable_obstacle(t_combat_object_model_cache const& cache, int hit_points);

	virtual void                            apply_damage(t_battlefield& battlefield, bool show);
	virtual t_abstract_combat_object const* get_const_object() const;
	virtual float                           get_defense_basic(bool ranged) const;
	virtual float                           get_defense_bonus(bool ranged) const;
	virtual std::string                     get_object_name() const;
	virtual t_combat_object_list            get_objects() const;
	virtual int                             get_total_hits(bool permanent = false, t_spell ignored_spell = k_spell_none) const;
	virtual bool                            is_alive() const;
	virtual void                            place(t_battlefield& battlefield, t_map_point_2d const& position);
	virtual bool                            read(t_combat_reader& reader);
	virtual void                            remove(t_battlefield& battlefield);
	virtual bool                            write(t_combat_writer& writer) const;

	void fade_in(t_battlefield& battlefield, int alpha, t_combat_action_message const& message);

protected:
	t_stationary_combat_object* m_center_segment; // that the creatures aim at
	int                         m_hit_points;
}; // SIZE(t_attackable_obstacle, 0xa0)

#endif
