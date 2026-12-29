// The gate of a castle: it opens for the defenders and can be broken.
//
// Evidence: the constructor 0x005bf820 gives the layout, the function tables at
// 0x0097ec44 the virtual functions.
#ifndef CASTLE_GATE_H
#define CASTLE_GATE_H

#include "attackable_obstacle.h"
#include "handler.h"
#include "map_point_2d.h"
#include "map_rect_2d.h"
#include "town_image_level.h"
#include "town_type.h"

// What the gate is doing.
//
// Evidence: the names of the values are ours.
enum t_gate_animation
{
	k_gate_animation_none,
	k_gate_animation_open,
	k_gate_animation_close,
	k_gate_animation_destroy
};

class t_castle_gate : public t_attackable_obstacle
{
public:
	t_castle_gate(t_battlefield& battlefield); // for a saved game
	t_castle_gate(t_battlefield& battlefield, t_combat_object_model_cache const& cache, t_town_type town_type);
	virtual ~t_castle_gate();

	virtual void                 apply_damage(t_battlefield& battlefield, bool show);
	virtual bool                 belongs_to(bool defender) const;
	virtual bool                 controlled_by(bool defender) const;
	virtual void                 flinch(t_combat_creature const& attacker, t_combat_action_message const& message);
	virtual std::string          get_object_name() const;
	virtual t_combat_object_type get_object_type() const;
	virtual bool                 is_gate() const;
	virtual void                 on_idle();
	virtual void                 place(t_battlefield& battlefield, t_map_point_2d const& position);
	virtual bool                 read(t_combat_reader& reader);
	virtual void                 remove(t_battlefield& battlefield);
	virtual bool                 write(t_combat_writer& writer) const;

	t_map_point_2d get_position() const
	{
		return m_place_position;
	}
	t_map_rect_2d get_open_rect() const;
	bool          is_open() const;
	void          start_animation(t_battlefield& battlefield, t_gate_animation animation, t_handler handler);

protected:
	void change_model(t_combat_object_model_cache const& cache);

	t_gate_animation   m_animation;
	t_battlefield&     m_battlefield;
	t_town_image_level m_level;
	t_handler          m_handler;       // called at the end of the animation
	t_map_point_2d     m_place_position; // where it was placed
	t_town_type        m_town_type;     // k_town_none for a garrison
}; // SIZE(t_castle_gate, 0xc0)

#endif
