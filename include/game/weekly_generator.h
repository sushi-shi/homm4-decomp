// The buildings that give some material to their owner each week.
//
// Evidence: the constructors, activate_trigger and process_new_day have all members.
#ifndef WEEKLY_GENERATOR_H
#define WEEKLY_GENERATOR_H

#include <string>

#include "material_amount.h"
#include "owned_scriptable_adv_object.h"

// Its major subtype is the material.
class t_weekly_generator : public t_owned_scriptable_adv_object
{
public:
	t_weekly_generator(t_material material, t_player_color color);
	t_weekly_generator(std::string const& model_name, t_qualified_adv_object_type const& type);

	t_material get_material() const
	{
		return static_cast<t_material>(get_major_subtype());
	}
	int get_production() const // of the material that it gives this week
	{
		return get_production(m_production.material);
	}
	static int get_production(t_material material); // in a week

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                               t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual int   get_version() const;
	virtual void  place(t_adventure_map& map, t_adv_map_point const& point);
	virtual void  process_new_day();
	virtual bool  read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool  read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual void  right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual void  set_owner(int player_number);
	virtual bool  write(std::streambuf& stream) const;

protected:
	void reset(t_material material);

private:
	t_material_amount m_production; // of this week, which may be gold instead
	int               m_days_left;  // 0 if the material is ready
};

// Becomes a generator of any material but gold.
class t_random_weekly_generator : public t_owned_scriptable_adv_object
{
public:
	t_random_weekly_generator(std::string const& model_name);

	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool read_from_map(std::streambuf& stream, t_progress_handler* handler);
};

#endif
