// The small map in a bar of its own: a click moves the window of the map there.
//
// Evidence: the names of the classes are in the type information; the names of the members are
// ours. The functions stand in the executable in the order of the alphabet, and the names keep to
// that.
#ifndef MINI_MAP_WINDOW_H
#define MINI_MAP_WINDOW_H

#include "fixed_size_control_bar.h"
#include "owned_ptr.h"
#include "screen_point.h"

class t_campaign_doc;
class t_mini_map_window;

class t_mini_map_window_client
{
public:
	virtual void on_view_moved(t_mini_map_window& window, t_screen_point const& pos) = 0;

protected:
	~t_mini_map_window_client()
	{
	}
}; // SIZE(t_mini_map_window_client, 0x4)

class t_mini_map_window : public t_fixed_size_control_bar
{
public:
	t_mini_map_window(CWnd* parent, UINT id, t_mini_map_window_client& client);
	virtual ~t_mini_map_window();

	void clear();
	void move_view(t_screen_point const& pos);
	void refresh();
	void resize_view(t_screen_point const& pos, t_screen_point const& size);
	void set_map(t_campaign_doc& document, int map_id, t_screen_point const& view_pos, t_screen_point const& view_size,
	             int level);
	void set_view_level(int level);

protected:
	afx_msg void OnSize(UINT nType, int cx, int cy);
	DECLARE_MESSAGE_MAP()

private:
	class t_inner_window;

	t_owned_ptr<t_inner_window> m_inner_window;
}; // SIZE(t_mini_map_window, 0x140)

#endif
