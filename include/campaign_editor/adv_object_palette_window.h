// The window with the objects of one palette.
//
// Evidence: the name of the class is in the type information; the names of the members are ours.
#ifndef ADV_OBJECT_PALETTE_WINDOW_H
#define ADV_OBJECT_PALETTE_WINDOW_H

#include "adv_object_listing_window_base.h"

class t_adv_object_palette;

class t_adv_object_palette_window : public t_adv_object_listing_window_base
{
public:
	class t_impl;

	t_adv_object_palette_window(CWnd* parent, t_adv_object_palette& palette);
	virtual ~t_adv_object_palette_window();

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

private:
	t_owned_ptr<t_impl> m_impl;
}; // SIZE(t_adv_object_palette_window, 0x44)

#endif
