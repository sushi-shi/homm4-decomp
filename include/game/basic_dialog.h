// The base of the dialogs with a text, buttons and icons. This header has only the functions that the units matched
// so far use; the members are not known yet.
#ifndef BASIC_DIALOG_H
#define BASIC_DIALOG_H

#include "creature_type.h"
#include "spell.h"
#include "text_window.h"
#include "window.h"

#include <string>

class t_artifact;
class t_hero;
class t_material_array;
struct t_skill;

// The original has two more classes between the window and this one, t_window_background and t_dialog_box.
class t_basic_dialog : public t_window
{
public:
	explicit t_basic_dialog(t_window* parent);
	virtual ~t_basic_dialog();

	void add_artifact(t_artifact const& artifact, int count, bool flag);
	void add_attack(int amount);
	void add_creature(t_creature_type type, int count, bool flag);
	void add_defense(int amount);
	void add_experience(int experience, t_hero* hero);
	void add_experience_icon();
	void add_luck(int amount);
	void add_materials(t_material_array const& materials, bool flag);
	void add_morale(int amount);
	void add_movement(int amount);
	void add_ok_button();
	void add_skill(t_skill const& skill, bool unknown);
	void add_speed(int amount);
	void add_spell(t_spell spell, bool show_text);
	void add_spell_points(int amount);
	void open(bool unknown);
	void set_text(std::string const& text, t_justification justification);
	void set_title(std::string const& title);

private:
	char m_unknown_c4[0x88];
};

#endif
