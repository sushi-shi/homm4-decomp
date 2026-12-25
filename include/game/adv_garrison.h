// A garrison on the map: an army of its own keeps the way until it is beaten.
//
// Evidence: the whole unit and its vftables.
#ifndef ADV_GARRISON_H
#define ADV_GARRISON_H

#include "ownable_garrisonable_adv_object.h"

class t_adv_garrison : public t_ownable_garrisonable_adv_object
{
public:
	t_adv_garrison(std::string const& model_name) : t_ownable_garrisonable_adv_object(model_name)
	{
	}

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame);
	virtual float                  ai_activation_value_drop(t_creature_array const& army) const;
	virtual float                  ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual bool                   blocks_army(t_creature_array const& army, t_path_search_type search_type) const;
	virtual t_town_image_level     get_castle_level() const;
	virtual t_bitmap_cursor const& get_cursor(t_adventure_map_window const& window, t_army const* army) const;
	virtual int                    get_version() const;
	virtual bool                   is_triggered_by(t_creature_array const& army) const;
	virtual void                   left_double_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual void on_combat_end(t_army* army, t_combat_result result, t_creature_array* losses, t_adventure_frame* frame);
	virtual bool read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual void right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual bool write(std::streambuf& stream) const;

private:
	void visit(t_army* army, t_adventure_frame* frame);
};

#endif
