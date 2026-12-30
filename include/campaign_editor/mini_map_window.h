// The small map in a bar of its own: a click moves the window of the map there.
#ifndef MINI_MAP_WINDOW_H
#define MINI_MAP_WINDOW_H

#include "fixed_ints.h"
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
};

class t_mini_map_window : public t_fixed_size_control_bar
{
public:
	t_mini_map_window(CWnd* parent, UINT id, t_mini_map_window_client& client);
	virtual ~t_mini_map_window();

	void clear();
	void move_view(t_screen_point const& pos);
	void refresh();
	void resize_view(t_screen_point const& pos, t_screen_point const& size);
	void set_map(t_campaign_doc& document, i32 map_id, t_screen_point const& view_pos, t_screen_point const& view_size,
              i32 level);
	void set_view_level(i32 level);

protected:
	afx_msg void OnSize(UINT nType, i32 cx, i32 cy);
	DECLARE_MESSAGE_MAP()

private:
	class t_inner_window;

	t_owned_ptr<t_inner_window> m_inner_window;
};

#endif
