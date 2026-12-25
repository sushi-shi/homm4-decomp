// A tree of knowledge sells a level to every hero who comes for the first time.
//
// Evidence: the constructor and read have all members.
#ifndef ADV_TREE_OF_KNOWLEDGE_H
#define ADV_TREE_OF_KNOWLEDGE_H

#include "bool_array.h"
#include "single_use_object.h"

class t_adv_tree_of_knowledge : public t_single_use_object
{
public:
	t_adv_tree_of_knowledge(std::string const& model_name);

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                              t_adventure_frame* frame);
	virtual int  get_version() const;
	virtual void initialize(t_adventure_map& map);
	virtual bool read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool write(std::streambuf& stream) const;

protected:
	virtual void visit(t_hero* hero);
	virtual void set_cost_type();
	virtual void select_heroes_dialog(std::vector<t_hero*> const& heroes, t_level_map_point_2d point,
	                                  t_adventure_frame* frame, t_army* army);

private:
	int          m_cost_type;    // 0 for gold, 1 for gems
	t_bool_array m_unused_flags; // read and saved, but nothing puts a value in or asks for one
}; // SIZE(t_adv_tree_of_knowledge, 0x70)

#endif
