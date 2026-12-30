// The window with one group of palettes: a bar with a button for each palette.
#ifndef ADV_OBJECT_PALETTE_GROUP_WINDOW_H
#define ADV_OBJECT_PALETTE_GROUP_WINDOW_H

#include <map>

#include "fixed_ints.h"
#include "adv_object_palette_group.h"
#include "shared_ptr.h"

class t_adv_object_palette_window;
class t_editor_adv_object;

class t_adv_object_palette_group_window : public SECShortcutBar, private t_adv_object_palette_group_viewer
{
public:
	t_adv_object_palette_group_window(CWnd* parent, t_adv_object_palette_group& group);
	virtual ~t_adv_object_palette_group_window();

	t_editor_adv_object const* get_selected_object() const; // null for none

private:
	typedef std::map<SECBar*, t_shared_ptr<t_adv_object_palette_window> > t_window_map;

	virtual BOOL OnChangeBar(i32 index); // remembers the bar for the next start
	void         insert_palettes();
	virtual void on_clearing(t_adv_object_palette_group& group);
	virtual void on_moving_palette(t_adv_object_palette_group& group, i32 old_index, i32 new_index);
	virtual void on_palette_inserted(t_adv_object_palette_group& group, i32 index);
	virtual void on_palette_moved(t_adv_object_palette_group& group, i32 old_index, i32 new_index);
	virtual void on_removing_palette(t_adv_object_palette_group& group, i32 index);

	t_adv_object_palette_group& m_group;
	t_window_map                m_windows;
	CFont                       m_font;
};

#endif
