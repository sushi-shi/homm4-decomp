// The dialogs that ask for the hero on whom a spell of the adventure map is cast.
#ifndef DIALOG_ADV_SPELL_TARGET_H
#define DIALOG_ADV_SPELL_TARGET_H

#include <string>
#include <vector>

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "button_group.h"
#include "cached_ptr.h"
#include "dialog_box.h"
#include "spell.h"

class t_button;
class t_hero;
class t_text_window;

class t_dialog_adv_spell_target : public t_dialog_box, public t_adventure_frame_listener
{
public:
	t_dialog_adv_spell_target(t_window* parent, std::vector<t_hero*> const& heroes, t_spell spell, t_adventure_frame* frame)
		: t_dialog_box(parent), t_adventure_frame_listener(frame)
	{
		init(heroes, spell);
	}

	t_hero* get_target() const
	{
		return m_target;
	}

	virtual void close_dialog();

protected:
	t_dialog_adv_spell_target(t_window* parent, t_adventure_frame* frame);

	virtual std::string get_status_text(t_hero const* hero) const;
	void                init(std::vector<t_hero*> const& heroes, t_spell spell);
	void                select_hero(t_button* button, t_hero* hero);

	t_cached_ptr<t_bitmap_group> m_portrait_bitmaps;
	t_button_group               m_buttons;
	std::vector<t_hero*>         m_heroes;
	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_spell                      m_spell;
	t_hero*                      m_target; // the chosen one
	t_text_window*               m_title_window;
}; // SIZE(t_dialog_adv_spell_target, 0x13c)

inline t_dialog_adv_spell_target::t_dialog_adv_spell_target(t_window* parent, t_adventure_frame* frame)
	: t_dialog_box(parent), t_adventure_frame_listener(frame)
{
}

class t_dialog_healing_target : public t_dialog_adv_spell_target
{
public:
	t_dialog_healing_target(t_window* parent, std::vector<t_hero*> const& heroes, t_spell spell, t_adventure_frame* frame)
		: t_dialog_adv_spell_target(parent, frame)
	{
		init(heroes, spell);
	}

protected:
	virtual std::string get_status_text(t_hero const* hero) const;
}; // SIZE(t_dialog_healing_target, 0x13c)

class t_dialog_mana_target : public t_dialog_adv_spell_target
{
public:
	t_dialog_mana_target(t_window* parent, std::vector<t_hero*> const& heroes, t_spell spell, t_adventure_frame* frame)
		: t_dialog_adv_spell_target(parent, frame)
	{
		init(heroes, spell);
	}

protected:
	virtual std::string get_status_text(t_hero const* hero) const;
}; // SIZE(t_dialog_mana_target, 0x13c)

#endif
