// A magic gem raises one ability of one hero and then goes away.
//
// Evidence: the constructor and read have the type. The factory (0x004458f0) allocates 0x60
// bytes, so an int follows it.
#ifndef ADV_MAGIC_GEM_H
#define ADV_MAGIC_GEM_H

#include "dialog_magic_gem.h"
#include "owned_adv_object.h"

class t_bitmap_group_cache;

class t_adv_magic_gem : public t_stationary_adventure_object
{
public:
	t_adv_magic_gem(std::string const& model_name, t_qualified_adv_object_type const& type);

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                               t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual bool  read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool  write(std::streambuf& stream) const;

private:
	t_magic_gem_type m_type;
	int              m_unknown_4c; // Dead in retail (never used): neither the debug build nor Complete names it, and no saved game has it
}; // SIZE(t_adv_magic_gem, 0x60)

extern t_bitmap_group_cache k_pick_hero_bitmaps;

#endif
