// The base of the dialogs with a text, buttons and icons. This header has only the functions that add an icon with
// its number; the base classes and the members are not known yet.
#ifndef BASIC_DIALOG_H
#define BASIC_DIALOG_H

#include "spell.h"

class t_artifact;
class t_material_array;

class t_basic_dialog
{
public:
	void add_artifact(t_artifact const& artifact, int count, bool flag);
	void add_attack(int amount);
	void add_creature(t_creature_type type, int count, bool flag);
	void add_defense(int amount);
	void add_luck(int amount);
	void add_materials(t_material_array const& materials, bool flag);
	void add_morale(int amount);
	void add_movement(int amount);
	void add_speed(int amount);
	void add_spell(t_spell spell, bool show_text);
	void add_spell_points(int amount);
};

#endif
