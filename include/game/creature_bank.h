// A place where creatures guard a treasure. Both grow with the time until an army takes them.
//
// Evidence: the debug map has the class.
#ifndef CREATURE_BANK_H
#define CREATURE_BANK_H

#include <streambuf>
#include <string>
#include <vector>

#include "artifact.h"
#include "creature_array.h"
#include "creature_bank_type.h"
#include "creature_type.h"
#include "material_array.h"
#include "stationary_adventure_object.h"

struct t_creature_pair
{
	t_creature_pair()
	{
	}
	t_creature_pair(t_creature_type new_type, int new_amount)
		: type(new_type), amount(new_amount)
	{
	}

	t_creature_type type;
	int             amount;
};

class t_creature_bank : public t_stationary_adventure_object, public t_creature_array
{
public:
	t_creature_bank(t_stationary_adventure_object const& other);

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                               t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual float           ai_activation_value_drop(t_creature_array const& army) const;
	virtual t_skill_mastery get_anti_stealth_level() const;
	virtual int             get_version() const;
	virtual void            initialize(t_adventure_map& map);
	virtual void            on_combat_end(t_army* army, t_combat_result result, t_creature_array* losses,
	                                      t_adventure_frame* frame);
	virtual void            on_event_record_start();
	virtual bool            preplacement(t_adventure_map& map, int pass);
	virtual void            process_new_day();
	virtual bool            read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual void            read_postplacement(t_adventure_map& map);
	virtual void            update_state();
	virtual void            right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual bool            write(std::streambuf& stream) const;

protected:
	void add_value(int days, t_adventure_map& map); // what comes to it in that time
	int  create_artifacts(int value);               // returns the value of those that it made
	void create_artifacts(int* counts);             // so many of each t_reward_artifact_type
	void reset();
	void set_reward();

private:
	t_artifact_list              m_artifacts;
	std::vector<t_creature_pair> m_growth; // in 256ths of a creature
	t_material_array             m_materials;
	int                          m_empty_days; // so long it does not grow after a defeat
	int                          m_value;      // of the whole reward, in gold
	t_creature_bank_type         m_type;
	std::vector<bool>            m_visited; // by the players, who then know the creatures
};

#endif
