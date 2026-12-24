// Asks for the skill that a hero learns at a new level.
//
// Evidence: partial; the base and the members stand in the constructor (0x0084e780) and in set_skill (0x00850f50).
#ifndef SKILL_CHOICE_DIALOG_H
#define SKILL_CHOICE_DIALOG_H

#include <vector>

#include "skill.h"
#include "window.h"

class t_adventure_map;
class t_button;
class t_hero;

class t_skill_choice_dialog : public t_window
{
public:
	t_skill_choice_dialog(t_hero& hero, t_window* parent, t_adventure_map const& map);
	virtual ~t_skill_choice_dialog();

	t_skill const& get_choice() const
	{
		return m_choice;
	}

protected:
	void choose_skill(t_button* button, int index);
	void close_click(t_button* button);
	void set_skill(t_skill const& skill);
	void set_skill_icons(t_skill_mastery const* skills);

	std::vector<t_skill> m_choices;
	char                 m_unknown_d4[4];
	t_skill              m_choice;
	char                 m_unknown_e0[0x80];
};

#endif
