// A spell on the adventure map had an effect that everybody sees.
#ifndef ADVENTURE_EVENTS_SPELLS_EFFECT_H
#define ADVENTURE_EVENTS_SPELLS_EFFECT_H

#include "adventure_events_base.h"

enum k_spell_effects_event_id
{
	k_spell_effect_none,
	k_spell_effect_magic_resistance,
	k_spell_effect_mire
};

class t_adventure_event_spells_effect : public t_adventure_event_base
{
public:
	t_adventure_event_spells_effect();
	t_adventure_event_spells_effect(unsigned int army_id, k_spell_effects_event_id effect, bool run_modal);

	virtual void execute_event(t_adventure_map* map, t_saved_game_header const& header);
	virtual bool read(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream);
	virtual void undo_event(t_adventure_map* map, t_saved_game_header const& header);

private:
	unsigned int m_army_id;
	int          m_effect; // a k_spell_effects_event_id
	bool         m_run_modal;
}; // SIZE(t_adventure_event_spells_effect, 0x40)

#endif
