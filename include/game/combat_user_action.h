// What a click on a place of the battlefield would do, for the creature that has to act.
#ifndef COMBAT_USER_ACTION_H
#define COMBAT_USER_ACTION_H

#include <string>

#include "combat_cursor_mode.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "screen_point.h"

class t_battlefield;
class t_combat_creature;
class t_mouse_window;

class t_combat_user_action : public t_counted_object
{
public:
	t_combat_user_action(t_screen_point const& point)
	{
		m_screen_point = point;
	}
	virtual ~t_combat_user_action();

	virtual void                 execute(t_battlefield& battlefield) const = 0;
	virtual t_combat_cursor_mode get_action() const = 0;
	virtual t_mouse_window*      get_cursor(t_battlefield& battlefield, std::string& help_text) = 0;

	t_screen_point const&        get_screen_point() const
	{
		return m_screen_point;
	}

protected:
	t_screen_point m_screen_point;
}; // SIZE(t_combat_user_action, 0x10)

// While the mouse moves: the old action if the new one is about the same place, so that the
// cursor does not flicker.
t_counted_ptr<t_combat_user_action> compare_user_actions(t_combat_user_action* old_action, t_combat_user_action* new_action);
// `target` is the creature under the mouse, NULL if there is none.
t_counted_ptr<t_combat_user_action> get_combat_user_action(t_battlefield& battlefield, t_screen_point const& point,
                                                           t_combat_creature* target);

#endif
