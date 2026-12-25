// A mage's chest holds an artifact for the army that finds it. The things that a shipwreck
// survivor, a backpack and a skeleton hold are of other levels.
#ifndef ADV_MAGES_CHEST_H
#define ADV_MAGES_CHEST_H

#include "artifact_type.h"
#include "owned_adv_object.h"

class t_adv_mages_chest : public t_stationary_adventure_object
{
public:
	t_adv_mages_chest(std::string const& model_name);

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                               t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual void  initialize(t_adventure_map& map);
	virtual bool  read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual void  right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual bool  write(std::streambuf& stream) const;

protected:
	t_artifact_type m_artifact;
}; // SIZE(t_adv_mages_chest, 0x5c)

class t_adv_shipwreck_survivor : public t_adv_mages_chest
{
public:
	t_adv_shipwreck_survivor(std::string const& model_name)
		: t_adv_mages_chest(model_name)
	{
	}

	virtual int  get_version() const;
	virtual void initialize(t_adventure_map& map);
	// The first version of the saved games has nothing.
	virtual bool read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
}; // SIZE(t_adv_shipwreck_survivor, 0x5c)

class t_adv_skeleton : public t_adv_mages_chest
{
public:
	t_adv_skeleton(std::string const& model_name)
		: t_adv_mages_chest(model_name)
	{
	}

	virtual void initialize(t_adventure_map& map);
}; // SIZE(t_adv_skeleton, 0x5c)

class t_adv_travelers_backpack : public t_adv_mages_chest
{
public:
	t_adv_travelers_backpack(std::string const& model_name)
		: t_adv_mages_chest(model_name)
	{
	}

	virtual void initialize(t_adventure_map& map);
}; // SIZE(t_adv_travelers_backpack, 0x5c)

#endif
