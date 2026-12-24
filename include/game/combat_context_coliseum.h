// A combat in the coliseum of the adventure map.
//
// Evidence: partial. t_saved_combat::read (0x0080DAF0) gives the size, 0xe4 bytes; the names are those of homm4-symbols.
#ifndef COMBAT_CONTEXT_COLISEUM_H
#define COMBAT_CONTEXT_COLISEUM_H

#include "combat_context.h"

class t_adv_coliseum;
class t_army;
class t_hero;

class t_combat_context_coliseum : public t_combat_context
{
public:
	t_combat_context_coliseum(); // to be read
	t_combat_context_coliseum(t_army* attacker, t_hero* hero, t_adv_coliseum* coliseum);
	virtual ~t_combat_context_coliseum();

	virtual bool                  allows_auto_arrange(bool unknown) const;
	virtual bool const*           get_are_real_armies() const;
	virtual t_combat_context_type get_type() const;
	virtual void                  on_combat_end(t_combat_result result);
	virtual bool                  read(std::streambuf& stream, t_adventure_map& map, t_saved_combat& saved_combat);
	virtual bool                  write(std::streambuf& stream) const;

private:
	char m_unknown_cc[0xe4 - 0xcc];
};

#endif
