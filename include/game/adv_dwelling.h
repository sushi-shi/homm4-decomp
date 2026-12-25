// A dwelling of creatures on the adventure map. Creatures guard it until a player takes it.
//
// Evidence: only what the players and the dialog for the caravans use is described.
#ifndef ADV_DWELLING_H
#define ADV_DWELLING_H

#include <streambuf>
#include <string>

#include "bool_array.h"
#include "creature_array.h"
#include "creature_type.h"
#include "linkage_data.h"
#include "owned_scriptable_adv_object.h"

class t_adventure_frame;
class t_window;

class t_adv_dwelling : public t_owned_scriptable_adv_object, public t_creature_array
{
public:
	t_adv_dwelling(t_creature_type type, t_player_color color);
	t_adv_dwelling(std::string const& model_name, t_qualified_adv_object_type const& type);

	enum
	{
		k_population_unit = 14 // so a day adds growth / 14 creatures, half of what a dwelling in a town gets
	};

	t_creature_type get_creature_type() const
	{
		return static_cast<t_creature_type>(get_major_subtype());
	}
	int get_fractional_population() const
	{
		return m_population;
	}
	int get_population() const // of whole creatures
	{
		return m_population / k_population_unit;
	}
	void set_fractional_population(int population)
	{
		m_population = population;
	}
	void run_recruit_dialog(t_window* parent, t_adventure_frame* frame, t_creature_array& army);

	virtual void            activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                                         t_adventure_frame* frame);
	virtual float           ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual float           ai_activation_value_drop(t_creature_array const& army) const;
	virtual void            destroy();
	virtual t_skill_mastery get_anti_stealth_level() const;
	virtual int             get_version() const;
	virtual void            initialize(t_adventure_map& map);
	virtual bool            is_triggered_by(t_creature_array const& army) const;
	virtual void            on_combat_end(t_army* army, t_combat_result result, t_creature_array* losses,
	                                      t_adventure_frame* frame);
	virtual void            on_event_record_start();
	virtual void            place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool            preplacement(t_adventure_map& map, int pass);
	virtual void            process_new_day();
	virtual bool            read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool            read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual void            read_postplacement(t_adventure_map& map);
	virtual void            right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual void            set_owner(int player_number);
	virtual void            update_state();
	virtual bool            write(std::streambuf& stream) const;

protected:
	void grow(int population);
	void set_initial_values(t_creature_type type);
	void visit(t_army* army, t_adventure_frame* frame);

private:
	int          m_population;
	t_bool_array m_visited; // the players who know the creatures: after a visit, or a right click with enough scouting
}; // SIZE(t_adv_dwelling, 0xd0)

// Becomes a dwelling of the wanted level when the map starts.
class t_random_adv_dwelling : public t_owned_scriptable_adv_object
{
public:
	t_random_adv_dwelling(std::string const& model_name);

	int get_creature_level() const
	{
		return get_major_subtype() + 1;
	}

	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool preplacement(t_adventure_map& map, int pass);
	virtual bool read_from_map(std::streambuf& stream, t_progress_handler* handler);

private:
	t_creature_type m_creature_type;
	t_linkage_data  m_linkage_data;
}; // SIZE(t_random_adv_dwelling, 0x94)

#endif
