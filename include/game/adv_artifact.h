// Artifacts that lie on the adventure map, and the objects of a map that become
// one when they are placed.
//
// Evidence: the debug map has the class.
#ifndef ADV_ARTIFACT_H
#define ADV_ARTIFACT_H

#include <streambuf>
#include <string>

#include "artifact.h"
#include "artifact_type.h"
#include "owned_adv_object.h"
#include "spell.h"

class t_adv_artifact : public t_stationary_adventure_object
{
public:
	t_adv_artifact(t_artifact_type type);
	t_adv_artifact(std::string const& model_name, t_qualified_adv_object_type const& type);

	virtual void        activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                                     t_adventure_frame* frame);
	virtual float       ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual std::string get_name() const;
	virtual bool        preplacement(t_adventure_map& map, int pass);
	virtual bool        read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual void        right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual bool        write(std::streambuf& stream) const;

protected:
	t_artifact m_artifact;
}; // SIZE(t_adv_artifact, 0xb4)

// A scroll or a parchment.
class t_adv_spell_artifact : public t_adv_artifact
{
public:
	t_adv_spell_artifact(std::string const& model_name, t_qualified_adv_object_type const& type);
	t_adv_spell_artifact(t_artifact_type type, t_spell spell);

	virtual bool read_from_map(std::streambuf& stream, t_progress_handler* handler);
}; // SIZE(t_adv_spell_artifact, 0xb4)

class t_random_artifact : public t_stationary_adventure_object
{
public:
	t_random_artifact(std::string const& model_name);

	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
}; // SIZE(t_random_artifact, 0x58)

class t_random_tome : public t_stationary_adventure_object
{
public:
	t_random_tome(std::string const& model_name);

	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
}; // SIZE(t_random_tome, 0x58)

class t_random_staff : public t_stationary_adventure_object
{
public:
	t_random_staff(std::string const& model_name);

	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
}; // SIZE(t_random_staff, 0x58)

class t_random_potion : public t_stationary_adventure_object
{
public:
	t_random_potion(std::string const& model_name);

	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
}; // SIZE(t_random_potion, 0x58)

#endif
