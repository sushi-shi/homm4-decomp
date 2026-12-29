// The window with one group of palettes: a bar with a button for each palette.
//
// Evidence: the names of the classes are in the type information; the names of the members are
// ours. The functions stand in the executable in the order of the alphabet, and the names keep to
// that.
#ifndef ADV_OBJECT_PALETTE_GROUP_WINDOW_H
#define ADV_OBJECT_PALETTE_GROUP_WINDOW_H

#include <map>

#include "adv_object_palette_group.h"
#include "objective_toolkit.h"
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

	virtual BOOL can_select_bar(int index); // remembers the bar for the next start
	void         insert_palettes();
	virtual void on_clearing(t_adv_object_palette_group& group);
	virtual void on_moving_palette(t_adv_object_palette_group& group, int old_index, int new_index);
	virtual void on_palette_inserted(t_adv_object_palette_group& group, int index);
	virtual void on_palette_moved(t_adv_object_palette_group& group, int old_index, int new_index);
	virtual void on_removing_palette(t_adv_object_palette_group& group, int index);

	t_adv_object_palette_group& m_group;
	t_window_map                m_windows;
	CFont                       m_font;
}; // SIZE(t_adv_object_palette_group_window, 0xd8)

#endif
