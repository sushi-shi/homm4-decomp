// A place of the editor's map that gives materials every week, and the one whose kind the game
// chooses.
#ifndef EDITOR_WEEKLY_MATERIAL_GENERATOR_H
#define EDITOR_WEEKLY_MATERIAL_GENERATOR_H

#include "editor_ownable_scriptable_stationary_adv_object.h"

class t_editor_weekly_material_generator_base : public t_editor_ownable_scriptable_stationary_adv_object
{
public:
	t_editor_weekly_material_generator_base(std::string const& model_name)
		: t_editor_ownable_scriptable_stationary_adv_object(model_name)
	{
	}
	t_editor_weekly_material_generator_base(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_ownable_scriptable_stationary_adv_object(model)
	{
	}

	virtual bool read(std::streambuf& stream);
	virtual bool write(std::streambuf& stream) const;
}; // SIZE(t_editor_weekly_material_generator_base, 0x34)

class t_editor_weekly_material_generator : public t_editor_weekly_material_generator_base
{
public:
	t_editor_weekly_material_generator(std::string const& model_name)
		: t_editor_weekly_material_generator_base(model_name)
	{
	}
	t_editor_weekly_material_generator(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_weekly_material_generator_base(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
}; // SIZE(t_editor_weekly_material_generator, 0x34)

class t_editor_random_weekly_material_generator : public t_editor_weekly_material_generator_base
{
public:
	t_editor_random_weekly_material_generator(std::string const& model_name)
		: t_editor_weekly_material_generator_base(model_name)
	{
	}
	t_editor_random_weekly_material_generator(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_weekly_material_generator_base(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
}; // SIZE(t_editor_random_weekly_material_generator, 0x34)

#endif
