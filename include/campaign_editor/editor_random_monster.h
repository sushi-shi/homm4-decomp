// The places on the editor's map where an army of chance stands when the game begins.
#ifndef EDITOR_RANDOM_MONSTER_H
#define EDITOR_RANDOM_MONSTER_H

#include "fixed_ints.h"
#include "editor_abstract_scriptable_army.h"
#include "editor_linked_object.h"
#include "editor_patroller.h"
#include "editor_stationary_adv_object.h"
#include "owned_ptr.h"

class t_editor_random_monster_base : public t_editor_stationary_adv_object,
									 public t_editor_linked_object,
									 public t_editor_abstract_scriptable_army,
									 public t_editor_patroller
{
public:
	t_editor_random_monster_base(std::string const& model_name)
		: t_editor_stationary_adv_object(model_name), m_minimum_strength(0), m_maximum_strength(0)
	{
	}
	t_editor_random_monster_base(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_stationary_adv_object(model), m_minimum_strength(0), m_maximum_strength(0)
	{
	}
	t_editor_random_monster_base(t_editor_random_monster_base const& other);

	virtual void                                export_text(std::ostream& stream) const;
	virtual t_editor_army_events&               get_events();
	virtual t_editor_army_events const&         get_events() const;
	virtual std::string                         get_linked_object_name() const;
	virtual t_editor_patrol_info const*         get_patrol_info() const;
	virtual bool                                has_text() const;
	virtual void                                import_text(std::istream& stream);
	virtual bool                                read(std::streambuf& stream);
	virtual std::unique_ptr<t_editor_patrol_info> release_patrol_info();
	virtual void                                set_patrol_info(std::unique_ptr<t_editor_patrol_info> info);
	virtual bool                                write(std::streambuf& stream) const;

	i32 get_maximum_strength() const
	{
		return m_maximum_strength;
	}
	i32 get_minimum_strength() const
	{
		return m_minimum_strength;
	}
	void set_strength_range(i32 minimum, i32 maximum)
	{
		m_minimum_strength = minimum;
		m_maximum_strength = maximum;
	}

private:
	t_editor_army_events              m_events;
	t_owned_ptr<t_editor_patrol_info> m_patrol_info; // NULL without a patrol
	i32                               m_minimum_strength;
	i32                               m_maximum_strength; // 0, both, for the range of the level
};

// Of the level that its subtype says.
class t_editor_random_monster : public t_editor_random_monster_base
{
public:
	t_editor_random_monster(std::string const& model_name)
		: t_editor_random_monster_base(model_name)
	{
	}
	t_editor_random_monster(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_random_monster_base(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::unique_ptr<t_abstract_adv_object> clone() const;

	i32 get_level() const; // 1 to 4
};

// Of any level.
class t_editor_random_random_monster : public t_editor_random_monster_base
{
public:
	t_editor_random_random_monster(std::string const& model_name)
		: t_editor_random_monster_base(model_name)
	{
	}
	t_editor_random_random_monster(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_random_monster_base(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::unique_ptr<t_abstract_adv_object> clone() const;
};

#endif
