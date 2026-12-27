// The gates between the ground and the underground.
#ifndef ADV_SUBTERRANEAN_GATE_H
#define ADV_SUBTERRANEAN_GATE_H

#include <streambuf>
#include <string>

#include "fixed_ints.h"
#include "counted_ptr.h"
#include "gateway_base.h"

class t_adv_subterranean_gate : public t_gateway_base
{
public:
	t_adv_subterranean_gate(std::string const& model_name);
	virtual ~t_adv_subterranean_gate();

	static void calculate_pairs(t_adventure_map* map); // the nearest two belong together, then the nearest two of the rest

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                               t_adventure_frame* frame);
	virtual void destroy();
	virtual i32  get_version() const;
	virtual void on_adventure_map_destruction();
	virtual void pathing_destination_query(t_adventure_path_point const& point, t_adventure_path_finder& finder) const;
	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool read(std::streambuf& stream, t_qualified_adv_object_type const& type, i32 version);
	virtual void read_postplacement(t_adventure_map& map);
	virtual bool write(std::streambuf& stream) const;

private:
	t_counted_ptr<t_adv_subterranean_gate> m_exit;
	u32                           m_exit_id; // the number of the exit in a saved game, 0 for none
};

#endif
