#include "precompiled.h"

#include "edit_object.h"

#include <memory>
#include <string>
#include <utility>

#include "control_items.h"
#include "creature_traits.h"
#include "edit_adv_object_context.h"
#include "editor_layout.h"
#include "editor_random_monster.h"
#include "enum_operators.h"
#include "events.h"
#include "format_string.h"
#include "inventory.h"
#include "linked_object_link_pane.h"
#include "random_monster_experience.h"

namespace
{
	using namespace dialogs;
	using editor::get_window_int;
	using editor::limit_window_int;
	using editor::set_window_int;

	i32 const k_strength_digits = 9;
	i32 const k_maximum_strength = 999999999;
	i32 const k_maximum_spin_position = 0x7FFF; // UD_MAXVAL of Windows

	class t_general_page : public editor::t_object_page
	{
	public:
		t_general_page(t_editor_random_monster_base& object, t_edit_adv_object_context const& context);

	protected:
		void onInit() override;
		void onOK() override;

	private:
		editor::t_patrol m_patrol_info_pane;
		editor::t_linked_object_link_pane m_link_pane;
	};

	t_general_page::t_general_page(t_editor_random_monster_base& object, t_edit_adv_object_context const& context)
		: t_object_page(IDD_RANDOM_MONSTER_PROPERTIES), m_patrol_info_pane(object), m_link_pane(object, context)
	{
		editor::translate_dialog(*this);
	}

	void t_general_page::onInit()
	{
		Page::onInit();
		editor::place_panel(*this, IDC_PATROL_INFO_PANE, m_patrol_info_pane);
		editor::place_panel(*this, IDC_LINK_PANE, m_link_pane);
	}

	void t_general_page::onOK()
	{
		Page::onOK();
		if (m_patrol_info_pane.apply())
			m_changed = true;
		if (m_link_pane.apply())
			m_changed = true;
	}

	// How strong the army is: the experience that the game takes for such a monster, or a strength of the map maker's own,
	// which the dialog counts in PEONs, "Peasant Equivalent Opponent Number". In either case the page lists how many creatures
	// of each type that makes.
	class t_strength_page_base : public editor::t_object_page
	{
	public:
		explicit t_strength_page_base(t_editor_random_monster_base& object)
			: t_object_page(IDD_RANDOM_MONSTER_STRENGTH), m_object(object), m_custom_button(get<Button>(IDC_CUSTOM_STRENGTH)),
			  m_minimum_edit(get<Edit>(IDC_MINIMUM_STRENGTH)), m_minimum_spin(get<Spin>(IDC_MINIMUM_STRENGTH_SPIN)),
			  m_maximum_edit(get<Edit>(IDC_MAXIMUM_STRENGTH)), m_maximum_spin(get<Spin>(IDC_MAXIMUM_STRENGTH_SPIN)),
			  m_configurations_edit(get<Edit>(IDC_STRENGTH_CONFIGURATIONS))
		{
			editor::translate_dialog(*this);
			onClick(IDC_CUSTOM_STRENGTH, &t_strength_page_base::on_custom_strength_clicked);
			onFocusLost(IDC_MAXIMUM_STRENGTH, &t_strength_page_base::on_maximum_strength_kill_focus);
			onFocusLost(IDC_MINIMUM_STRENGTH, &t_strength_page_base::on_minimum_strength_kill_focus);
		}

	protected:
		void onInit() override;
		void onOK() override;
		void on_custom_strength_clicked();
		void on_maximum_strength_kill_focus();
		void on_minimum_strength_kill_focus();

		virtual void get_experience_range(i32& minimum, i32& maximum) const = 0; // without a strength of the map maker's own
		virtual bool is_allowed(t_creature_type type) const = 0;

	private:
		std::string get_configurations() const;
		t_creature_type get_next_allowed_type(t_creature_type type) const; // starting with type
		void update_configurations();

		t_editor_random_monster_base& m_object;
		bool m_is_custom = false;
		i32 m_minimum = 0; // in peasants; both are 0 without a strength of the map maker's own
		i32 m_maximum = 0;
		Button& m_custom_button;
		Edit& m_minimum_edit;
		Spin& m_minimum_spin;
		Edit& m_maximum_edit;
		Spin& m_maximum_spin;
		Edit& m_configurations_edit;
	};

	void t_strength_page_base::onInit()
	{
		m_is_custom = m_object.get_minimum_strength() > 0;
		if (m_is_custom)
		{
			m_minimum = m_object.get_minimum_strength();
			m_maximum = m_object.get_maximum_strength();
		}
		else
		{
			m_minimum = 0;
			m_maximum = 0;
		}
		Page::onInit();
		m_custom_button.setCheck(m_is_custom);
		m_minimum_edit.setLimit(k_strength_digits);
		m_minimum_spin.setRange(1, k_maximum_spin_position);
		m_maximum_edit.setLimit(k_strength_digits);
		m_maximum_spin.setRange(1, k_maximum_spin_position);
		if (m_is_custom)
		{
			set_window_int(m_minimum_edit, m_minimum);
			set_window_int(m_maximum_edit, m_maximum);
		}
		else
		{
			m_minimum_edit.enable(false);
			m_minimum_spin.enable(false);
			m_maximum_edit.enable(false);
			m_maximum_spin.enable(false);
		}
		update_configurations();
	}

	void t_strength_page_base::onOK()
	{
		if (m_minimum_edit.hasFocus() || m_maximum_edit.hasFocus())
			setFocus(nullptr); // the edit's number is taken when it loses the focus
		Page::onOK();
		if (m_is_custom)
		{
			if (m_object.get_minimum_strength() <= 0 || m_minimum != m_object.get_minimum_strength()
			    || m_maximum != m_object.get_maximum_strength())
			{
				m_changed = true;
				m_object.set_strength_range(m_minimum, m_maximum);
			}
		}
		else if (m_object.get_minimum_strength() > 0)
		{
			m_changed = true;
			m_object.set_strength_range(0, 0);
		}
	}

	t_creature_type t_strength_page_base::get_next_allowed_type(t_creature_type type) const
	{
		while (type < k_creature_count && (is_sea_creature(type) || !is_allowed(type)))
			enum_incr(type);
		return type;
	}

	std::string t_strength_page_base::get_configurations() const
	{
		i32 minimum;
		i32 maximum;

		if (m_is_custom)
		{
			static i32 const k_peasant_experience = get_traits(k_creature_peasant).experience;

			// Retail bug: the product of a great number runs over, and the page lists one creature of each type.
			minimum = i32(u32(m_minimum) * u32(k_peasant_experience));
			maximum = i32(u32(m_maximum) * u32(k_peasant_experience));
		}
		else
			get_experience_range(minimum, maximum);

		std::string result;
		t_creature_type type = get_next_allowed_type(k_creature_air_elemental);

		while (true)
		{
			i32 experience = get_traits(type).experience;
			i32 minimum_count = minimum / experience;

			if (minimum_count < 1)
				minimum_count = 1;

			i32 maximum_count = maximum / experience;

			if (maximum_count < 1)
				maximum_count = 1;
			if (maximum_count != minimum_count)
				result += format_string("%i-%i ", minimum_count, maximum_count);
			else
				result += format_string("%i ", minimum_count);
			result += get_creature_name(type, maximum_count, false, false);
			type = get_next_allowed_type(static_cast<t_creature_type>(type + 1));
			if (type >= k_creature_count)
				break;
			result += "\n";
		}
		return result;
	}

	void t_strength_page_base::on_custom_strength_clicked()
	{
		m_is_custom = !m_is_custom;
		m_custom_button.setCheck(m_is_custom);
		m_minimum_edit.enable(m_is_custom);
		m_minimum_spin.enable(m_is_custom);
		m_maximum_edit.enable(m_is_custom);
		m_maximum_spin.enable(m_is_custom);
		if (m_is_custom)
		{
			m_minimum = 1;
			m_maximum = 1;
		}
		else
		{
			m_minimum = 0;
			m_maximum = 0;
		}
		set_window_int(m_minimum_edit, m_minimum);
		set_window_int(m_maximum_edit, m_maximum);
		update_configurations();
	}

	void t_strength_page_base::on_maximum_strength_kill_focus()
	{
		limit_window_int(m_maximum_edit, 1, k_maximum_strength);

		i32 minimum = get_window_int(m_minimum_edit);
		i32 maximum = get_window_int(m_maximum_edit);

		if (minimum >= maximum)
		{
			minimum = maximum;
			set_window_int(m_minimum_edit, minimum);
		}
		if (minimum != m_minimum || maximum != m_maximum)
		{
			m_minimum = minimum;
			m_maximum = maximum;
			update_configurations();
		}
	}

	void t_strength_page_base::on_minimum_strength_kill_focus()
	{
		limit_window_int(m_minimum_edit, 1, k_maximum_strength);

		i32 minimum = get_window_int(m_minimum_edit);
		i32 maximum = get_window_int(m_maximum_edit);

		if (minimum >= maximum)
		{
			maximum = minimum;
			set_window_int(m_maximum_edit, maximum);
		}
		if (minimum != m_minimum || maximum != m_maximum)
		{
			m_minimum = minimum;
			m_maximum = maximum;
			update_configurations();
		}
	}

	void t_strength_page_base::update_configurations()
	{
		m_configurations_edit.setText(get_configurations());
	}

	// Of a monster whose level is known.
	class t_random_strength_page : public t_strength_page_base
	{
	public:
		explicit t_random_strength_page(t_editor_random_monster& object);

	protected:
		void get_experience_range(i32& minimum, i32& maximum) const override;
		bool is_allowed(t_creature_type type) const override;

	private:
		i32 m_level;
	};

	t_random_strength_page::t_random_strength_page(t_editor_random_monster& object)
		: t_strength_page_base(object), m_level(object.get_level())
	{
	}

	void t_random_strength_page::get_experience_range(i32& minimum, i32& maximum) const
	{
		get_random_monster_experience_range(m_level, minimum, maximum);
	}

	bool t_random_strength_page::is_allowed(t_creature_type type) const
	{
		return get_traits(type).level == m_level;
	}

	class t_random_random_strength_page : public t_strength_page_base
	{
	public:
		explicit t_random_random_strength_page(t_editor_random_random_monster& object);

	protected:
		void get_experience_range(i32& minimum, i32& maximum) const override;
		bool is_allowed(t_creature_type type) const override;
	};

	t_random_random_strength_page::t_random_random_strength_page(t_editor_random_random_monster& object)
		: t_strength_page_base(object)
	{
	}

	void t_random_random_strength_page::get_experience_range(i32& minimum, i32& maximum) const
	{
		get_random_monster_experience_range(3, minimum, maximum);
	}

	bool t_random_random_strength_page::is_allowed(t_creature_type) const
	{
		return true;
	}

	class t_properties_sheet_base : public Sheet
	{
	public:
		t_properties_sheet_base(t_editor_random_monster_base& object, t_edit_adv_object_context const& context,
		                        std::unique_ptr<t_strength_page_base> strength_page);

		bool is_modified() const
		{
			return m_general_page.changed() || m_strength_page->changed() || (m_events_page && m_events_page->changed());
		}

	private:
		t_general_page m_general_page;
		std::unique_ptr<t_strength_page_base> m_strength_page;
		std::unique_ptr<editor::t_object_page> m_events_page;
	};

	t_properties_sheet_base::t_properties_sheet_base(t_editor_random_monster_base& object,
	                                                 t_edit_adv_object_context const& context,
	                                                 std::unique_ptr<t_strength_page_base> strength_page)
		: Sheet(editor::properties_title(object)), m_general_page(object, context), m_strength_page(std::move(strength_page)),
		  m_events_page(editor::events_page(object, context))
	{
		addPage(m_general_page);
		addPage(*m_strength_page);
		if (m_events_page)
			addPage(*m_events_page);
	}

	template <class t_object, class t_strength_page>
	class t_properties_sheet : public t_properties_sheet_base
	{
	public:
		t_properties_sheet(t_object& object, t_edit_adv_object_context const& context)
			: t_properties_sheet_base(object, context, std::make_unique<t_strength_page>(object))
		{
		}
	};
}

namespace editor
{
	bool edit(t_editor_random_monster& object, t_edit_adv_object_context const& context)
	{
		t_properties_sheet<t_editor_random_monster, t_random_strength_page> sheet(object, context);

		return sheet.run() == IDOK && sheet.is_modified();
	}

	bool edit(t_editor_random_random_monster& object, t_edit_adv_object_context const& context)
	{
		t_properties_sheet<t_editor_random_random_monster, t_random_random_strength_page> sheet(object, context);

		return sheet.run() == IDOK && sheet.is_modified();
	}
}
