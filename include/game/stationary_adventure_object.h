// An object of the game that does not move.
//
// Evidence: as for adventure_object.h.
#ifndef STATIONARY_ADVENTURE_OBJECT_H
#define STATIONARY_ADVENTURE_OBJECT_H

#include "abstract_stationary_adv_object.h"
#include "adventure_object.h"

class t_qualified_adv_object_type;

class t_stationary_adventure_object : public t_abstract_stationary_adv_object, public t_adventure_object
{
public:
	t_stationary_adventure_object(std::string const& model_name)
		: t_abstract_stationary_adv_object(model_name)
	{
	}

	t_screen_point                     get_dialog_bottom(t_level_map_point_2d const& point) const; // for a visitor at the point
	int                                get_major_subtype() const;
	int                                get_minor_subtype() const;
	t_qualified_adv_object_type const& get_model_type() const;
	std::string                        get_text(std::string const& key) const; // from the table of the kind of object
	t_qualified_adv_object_type const& get_type() const;

	virtual t_adv_object_icon_type get_icon_type() const;
	virtual std::string            get_name() const;
	virtual int                    get_subimage_depth_offset(int subimage) const;
	virtual bool                   is_bridge() const;
	virtual bool                   is_ramp() const;
	virtual bool                   read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool                   is_deleted_by_deletion_marker() const;
	virtual void                   right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual bool                   write(std::streambuf& stream) const;
	virtual bool                   write_object(std::streambuf& stream) const;
}; // SIZE(t_stationary_adventure_object, 0x58)

#endif
