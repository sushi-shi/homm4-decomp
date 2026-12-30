// The window with the obstacles of one layer of an obstacle brush, with the weight
// of each below its picture.
#ifndef OBSTACLE_BRUSH_LAYER_WINDOW_H
#define OBSTACLE_BRUSH_LAYER_WINDOW_H

#include "fixed_ints.h"
#include "adv_object_listing_window_base.h"

class t_obstacle_paint_brush_layer;

class t_obstacle_brush_layer_window : public t_adv_object_listing_window_base
{
public:
	class t_impl;

	t_obstacle_brush_layer_window(CWnd* parent, t_obstacle_paint_brush_layer& layer);
	virtual ~t_obstacle_brush_layer_window();

	virtual t_editor_adv_object&                     get_adv_object(i32 index);
	virtual t_editor_adv_object const&               get_adv_object(i32 index) const;
	virtual t_screen_point                           get_image_size() const;
	virtual i32                                      get_num_objects() const;
	virtual t_abstract_bitmap<u16> const& get_thumbnail(i32 index, bool is_selected);
	virtual void insert_adv_object(i32 index, std::auto_ptr<t_editor_adv_object> object);
	virtual bool is_own_drag_data(std::streambuf& stream) const;
	virtual void move_adv_object(i32 index, i32 new_index);
	virtual void remove_adv_object(i32 index);
	virtual void replace_adv_object(i32 index, std::auto_ptr<t_editor_adv_object> object);
	virtual void write_drag_data(std::streambuf& stream) const;

protected:
	afx_msg void OnChangeWeight();
	DECLARE_MESSAGE_MAP()

private:
	t_owned_ptr<t_impl> m_impl;
};

#endif
