// The window with the obstacles of one layer of an obstacle brush, with the weight
// of each below its picture.
//
// Evidence: the name of the class is in the type information, and the names of the message handlers
// of MFC are fixed. The other names are ours; the command has the name of its resource.
#ifndef OBSTACLE_BRUSH_LAYER_WINDOW_H
#define OBSTACLE_BRUSH_LAYER_WINDOW_H

#include "adv_object_listing_window_base.h"

class t_obstacle_paint_brush_layer;

class t_obstacle_brush_layer_window : public t_adv_object_listing_window_base
{
public:
	class t_impl;

	t_obstacle_brush_layer_window(CWnd* parent, t_obstacle_paint_brush_layer& layer);
	virtual ~t_obstacle_brush_layer_window();

	virtual t_editor_adv_object&                     get_adv_object(int index);
	virtual t_editor_adv_object const&               get_adv_object(int index) const;
	virtual t_screen_point                           get_image_size() const;
	virtual int                                      get_num_objects() const;
	virtual t_abstract_bitmap<unsigned short> const& get_thumbnail(int index, bool is_selected);
	virtual void insert_adv_object(int index, std::auto_ptr<t_editor_adv_object> object);
	virtual bool is_own_drag_data(std::streambuf& stream) const;
	virtual void move_adv_object(int index, int new_index);
	virtual void remove_adv_object(int index);
	virtual void replace_adv_object(int index, std::auto_ptr<t_editor_adv_object> object);
	virtual void write_drag_data(std::streambuf& stream) const;

protected:
	afx_msg void OnChangeFillFactor();
	DECLARE_MESSAGE_MAP()

private:
	t_owned_ptr<t_impl> m_impl;
}; // SIZE(t_obstacle_brush_layer_window, 0x44)

#endif
