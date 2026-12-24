// A sign that shows a text.
//
// Evidence: the constructor, read_from_map and right_click have all members.
#ifndef ADV_SIGN_H
#define ADV_SIGN_H

#include <string>

#include "bool_array.h"
#include "owned_adv_object.h"

class t_adv_sign : public t_stationary_adventure_object
{
public:
	t_adv_sign(std::string const& model_name);

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                              t_adventure_frame* frame);
	virtual int  get_version() const
	{
		return 2;
	}
	virtual bool read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual void right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual bool write(std::streambuf& stream) const;

private:
	std::string  m_text;
	t_bool_array m_was_read; // by the player of this number
};

#endif
