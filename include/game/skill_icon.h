// The picture of a skill of a hero, or of an ability of a creature, with its help.
#ifndef SKILL_ICON_H
#define SKILL_ICON_H

#include <string>

#include "bitmap_group.h"
#include "bitmap_layer_window.h"
#include "cached_ptr.h"
#include "creature_ability.h"
#include "screen_rect.h"
#include "skill.h"

struct t_mouse_event;

// The picture of a skill or an ability in most windows, "icons.skills...52". The name is ours.
int const k_skill_icon_size = 52;

class t_skill_icon : public t_bitmap_layer_window
{
public:
	t_skill_icon(t_screen_rect const& rect, t_window* parent); // shows no skill
	t_skill_icon(t_skill const& skill, t_screen_rect const& rect, t_window* parent);

	virtual void right_button_up(t_mouse_event const& event);
	void         set_ability(t_creature_ability ability);
	void         clear_custom_popup_text()
	{
		m_custom_popup_text.erase();
	}
	void set_custom_popup_text(std::string const& text)
	{
		m_custom_popup_text = text;
	}
	void set_skill(t_skill const& skill);

protected:
	void initialize();

	t_cached_ptr<t_bitmap_group> m_icons;
	int                          m_size;
	t_skill                      m_skill;
	t_creature_ability           m_ability;
	t_bitmap_layer_window*       m_mastery_window;
	std::string                  m_custom_popup_text; // instead of the help for the skill or the ability
}; // SIZE(t_skill_icon, 0xf4)

#endif
