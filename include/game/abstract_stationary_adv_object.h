// What stands on the adventure map and does not move: a model, and maybe the flag of its owner.
// Objects with equal data share it.
//
// Evidence: the copy constructor of the data, 0x00411bd0, has all members.
#ifndef ABSTRACT_STATIONARY_ADV_OBJECT_H
#define ABSTRACT_STATIONARY_ADV_OBJECT_H

#include <string>

#include "cached_ptr.h"
#include "adventure_object.h"
#include "copy_on_write_ptr.h"
#include "owned_ptr.h"
#include "player_color.h"

class t_adv_object_flag;
class t_adv_object_model;
class t_adv_object_subimage;
template <class t_type>
class t_resource_cache;

namespace abstract_stationary_adv_object_details
{

class t_impl
{
public:
	t_impl();
	t_impl(t_impl const& other);

	t_impl& operator=(t_impl const& other);

	int                          compute_frame(unsigned long time) const;
	// The flag comes after the subimages of the model.
	t_adv_object_subimage const& get_subimage(int subimage) const;
	t_adv_object_subimage const& get_subimage(int subimage, unsigned long time, int& frame) const;
	int                          get_subimage_count() const
	{
		return m_flag_subimage + (m_flag.get() != 0);
	}
	void                         set_model(t_resource_cache<t_adv_object_model> const& model);

	t_cached_ptr<t_adv_object_model> m_model;
	int                              m_flag_subimage;
	std::string                      m_model_name; // of the resource
	unsigned long                    m_time_offset; // so that not all objects of a kind move in step
	t_player_color                   m_flag_color;
	t_owned_ptr<t_adv_object_flag>   m_flag; // 0 without a flag
};

} // namespace abstract_stationary_adv_object_details

class t_abstract_stationary_adv_object : virtual public t_abstract_adv_object
{
public:
	t_abstract_stationary_adv_object(std::string const& model_name);
	t_abstract_stationary_adv_object(t_resource_cache<t_adv_object_model> const& model);
	t_abstract_stationary_adv_object(t_abstract_stationary_adv_object const& other);
	virtual ~t_abstract_stationary_adv_object();

	t_abstract_stationary_adv_object& operator=(t_abstract_stationary_adv_object const& other);

	t_adv_object_model const& get_model() const;
	std::string               get_model_name() const; // without the directory and the extension
	void                      set_model(std::string const& name);
	void                      set_model(t_resource_cache<t_adv_object_model> const& model);

	virtual void               accept(t_abstract_adv_object_visitor& visitor);
	virtual void               accept(t_abstract_adv_object_visitor& visitor) const;
	virtual bool               animates() const;
	virtual void draw_shadow_to(unsigned long time, t_screen_rect const& clip, t_abstract_bitmap<unsigned short>& destination,
	                            t_screen_point const& point) const;
	virtual void draw_shadow_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point) const;
	virtual void draw_subimage_to(int subimage, unsigned long time, t_screen_rect const& clip,
	                              t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point, int opacity) const;
	virtual void draw_subimage_to(int subimage, unsigned long time, t_abstract_bitmap<unsigned short>& destination,
	                              t_screen_point const& point) const;
	virtual void draw_to(unsigned long time, t_screen_rect const& clip, t_abstract_bitmap<unsigned short>& destination,
	                     t_screen_point const& point) const;
	virtual void draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point) const;
	virtual t_footprint const& get_footprint() const;
	virtual t_screen_rect      get_rect() const;
	virtual t_screen_rect      get_rect(unsigned long time) const;
	virtual t_screen_rect      get_shadow_rect() const;
	virtual t_screen_rect      get_shadow_rect(unsigned long time) const;
	virtual int                get_subimage_count() const;
	virtual int                get_subimage_depth_offset(int subimage) const;
	virtual t_screen_rect      get_subimage_rect(int subimage) const;
	virtual t_screen_rect      get_subimage_rect(int subimage, unsigned long time) const;
	virtual bool               hit_test(unsigned long time, t_screen_point const& point) const;
	virtual bool               is_decorative() const;
	virtual bool               needs_redrawing(unsigned long old_time, unsigned long new_time) const;
	virtual bool               subimage_animates(int subimage) const;
	virtual bool               subimage_is_underlay(int subimage) const;
	virtual bool               subimage_needs_redrawing(int subimage, unsigned long old_time, unsigned long new_time) const;

protected:
	void set_flag_color(t_player_color color);

private:
	t_copy_on_write_ptr<abstract_stationary_adv_object_details::t_impl> m_impl;
};

#endif
