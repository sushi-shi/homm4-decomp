// A windmill gives some material of chance to its owner each week.
//
// Evidence: the constructor, read and process_new_day have all members.
#ifndef ADV_WINDMILL_H
#define ADV_WINDMILL_H

#include <string>

#include "material_amount.h"
#include "owned_scriptable_adv_object.h"

class t_adv_windmill : public t_owned_scriptable_adv_object
{
public:
	t_adv_windmill(std::string const& model_name);

	t_material get_material() const;
	int        get_production();

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                               t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual int   get_version() const;
	virtual void  place(t_adventure_map& map, t_adv_map_point const& point);
	virtual void  process_new_day();
	virtual bool  read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool  read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual bool  write(std::streambuf& stream) const;

protected:
	void reset();

private:
	void randomize_production();

	t_material_amount m_production; // of this week
	int               m_days_left;  // 0 if the material is ready
};

#endif
