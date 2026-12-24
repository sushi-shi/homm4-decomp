// The gate of a castle: it opens for the defenders and can be broken.
//
// Evidence: partial. The constructor 0x005BF820 gives the layout, the function tables at 0x0097EC44 the virtual functions.
#ifndef CASTLE_GATE_H
#define CASTLE_GATE_H

#include <string>
#include <vector>

#include "attackable_obstacle.h"
#include "handler.h"
#include "map_rect_2d.h"

class t_town;

enum t_gate_animation;

class t_castle_gate : public t_attackable_obstacle
{
public:
	t_castle_gate(t_battlefield& battlefield); // for a saved game
	t_castle_gate(t_battlefield& battlefield, t_combat_object_model_cache const& cache, t_town const* town);

	virtual void                 apply_damage(t_battlefield& battlefield, bool show);
	virtual bool                 belongs_to(bool defender) const;
	virtual void                 flinch(t_combat_creature const& attacker, t_combat_action_message const& message);
	virtual std::string          get_object_name() const;
	virtual t_combat_object_type get_object_type() const;
	virtual void                 on_idle();
	virtual void                 place(t_battlefield& battlefield, t_map_point_2d const& position);
	virtual bool                 read(t_combat_reader& reader);
	virtual void                 remove(t_battlefield& battlefield);
	virtual bool                 write(t_combat_writer& writer) const;

	t_map_rect_2d get_open_rect() const;
	bool          is_open() const;
	void          start_animation(t_battlefield& battlefield, t_gate_animation animation, t_handler handler);

protected:
	void change_model(t_combat_object_model_cache const& cache);

	t_town const*    m_town;
	t_battlefield&   m_battlefield;
	std::vector<int> m_unknown_98; // the type of the elements is not known yet
	int              m_animation;  // t_gate_animation, -1 while it stands still
};

#endif
