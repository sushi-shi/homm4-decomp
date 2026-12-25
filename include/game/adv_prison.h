// A prison with a hero who joins the army that frees them.
//
// Evidence: the constructor, read and read_postplacement have both members.
#ifndef ADV_PRISON_H
#define ADV_PRISON_H

#include <string>

#include "counted_ptr.h"
#include "owned_adv_object.h"

class t_hero;

class t_adv_prison : public t_stationary_adventure_object
{
public:
	t_adv_prison(std::string const& model_name);

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                               t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual int   get_version() const;
	virtual bool  preplacement(t_adventure_map& map, int pass);
	virtual void  process_new_day();
	virtual bool  read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool  read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual void  read_postplacement(t_adventure_map& map);
	virtual void  right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual bool  write(std::streambuf& stream) const;

private:
	t_counted_ptr<t_hero> m_hero;
	bool                  m_is_hero_missing; // in a game saved before the prison had a hero of its own
}; // SIZE(t_adv_prison, 0x60)

#endif
