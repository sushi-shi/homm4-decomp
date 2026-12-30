#include "precompiled.h"

#include "map_page.h"

#include <string>

#include "artifact_properties.h"
#include "default_heroes.h"
#include "hero_portrait.h"
#include "skill_properties.h"
#include "spell_properties.h"

namespace editor
{
	namespace
	{
		using dialogs::CheckList;

		void set_choice(CheckList& list, i32 row, i32 id, bool checked)
		{
			list.setItemData(row, id);
			list.setCheck(row, checked);
		}

		void add_choice(CheckList& list, std::string const& name, i32 id, bool checked)
		{
			set_choice(list, list.add(name), id, checked);
		}

		void fill_artifacts(CheckList& list, t_artifact_set const& artifacts)
		{
			for (i32 i = 0; i < k_artifact_type_count; ++i)
			{
				auto artifact = t_artifact_type(i);

				if (!is_cut(artifact))
					add_choice(list, ::get_name(artifact, false), i, artifacts[i]);
			}
		}

		template <class Set>
		Set read_choices(CheckList const& list, Set result = {})
		{
			for (i32 row = 0; row < list.count(); ++row)
				result[list.itemData(row)] = list.check(row) != 0;
			return result;
		}

		// All four pages use the same controls. Only heroes have a minimum
		// selection, one for each combination of starting class and gender.
		class t_allowed_page : public t_map_page
		{
		public:
			t_allowed_page(t_editor_adventure_map& map, std::string const& name)
				: t_map_page(IDD_MAP_PROPERTIES_ALLOWED, map, "map_properties_allowed_" + name),
				  m_list(get<CheckList>(IDC_ALLOWED_LIST))
			{
				onClick(IDC_CUSTOM_ALLOWED, &t_allowed_page::update);
				onCheck(IDC_ALLOWED_LIST, &t_allowed_page::update);
			}

		protected:
			CheckList& m_list;

			void show_choices(bool custom)
			{
				m_list.setColumnWidth(m_list.rect().width / 2);
				check(IDC_CUSTOM_ALLOWED, custom);
				update();
			}

			template <class Set>
			void apply(bool custom, Set const& old, Set const& values, void (t_editor_adventure_map::*set)(Set const&),
			           void (t_editor_adventure_map::*clear)())
			{
				if (checked(IDC_CUSTOM_ALLOWED))
				{
					if (!custom || old != values)
					{
						(m_map.*set)(values);
						m_changed = true;
					}
				}
				else if (custom)
				{
					(m_map.*clear)();
					m_changed = true;
				}
			}

		private:
			virtual void update()
			{
				for (i32 row = 0; row < m_list.count(); ++row)
					m_list.enableItem(row, checked(IDC_CUSTOM_ALLOWED));
			}
		};

		class t_allowed_heroes : public t_allowed_page
		{
		public:
			explicit t_allowed_heroes(t_editor_adventure_map& map) : t_allowed_page(map, "heroes") {}

			void onInit() override
			{
				auto const& allowed = m_map.get_allowed_heroes();
				t_default_hero_list heroes;

				// By class and gender, not by name as in the other lists.
				for (i32 i = 0; i < k_hero_class_basic_count; ++i)
					for (bool male : { false, true })
						for (auto const& hero : heroes.get_unused(t_hero_class(i), male))
							set_choice(m_list, m_list.insert(m_list.count(), hero.name), hero.portrait_id, allowed[hero.portrait_id]);
				show_choices(m_map.get_allowed_heroes_customized());
			}

			void onOK() override
			{
				if (!checked(IDC_CUSTOM_ALLOWED))
				{
					if (m_map.get_allowed_heroes_customized())
					{
						m_map.clear_allowed_heroes();
						m_changed = true;
					}
					return;
				}
				t_bool_array allowed;
				auto const& old = m_map.get_allowed_heroes();

				allowed.resize(get_hero_portrait_count());
				m_changed = !m_map.get_allowed_heroes_customized();
				for (i32 row = 0; row < m_list.count(); ++row)
				{
					i32 id = m_list.itemData(row);

					allowed[id] = m_list.check(row) != 0;
					if (allowed[id] != old[id])
						m_changed = true;
				}
				if (m_changed)
					m_map.set_allowed_heroes(allowed);
			}

		private:
			void update() override
			{
				i32 counts[k_hero_class_basic_count][2]{};
				bool custom = checked(IDC_CUSTOM_ALLOWED);

				auto biography = [this](i32 row) {
					return get_default_biography_id_from_portrait_id(m_list.itemData(row));
				};
				auto remaining = [&](i32 id) -> i32& {
					return counts[get_default_hero_class(id)][get_default_is_male(id)];
				};
				for (i32 row = 0; row < m_list.count(); ++row)
				{
					i32 id = biography(row);

					if (m_list.check(row) && id >= 0)
						++remaining(id);
				}
				for (i32 row = 0; row < m_list.count(); ++row)
				{
					i32 id = biography(row);

					m_list.enableItem(row, custom && (id < 0 || !m_list.check(row) || remaining(id) > 1));
				}
			}
		};

		class t_allowed_spells : public t_allowed_page
		{
		public:
			explicit t_allowed_spells(t_editor_adventure_map& map) : t_allowed_page(map, "spells") {}

			void onInit() override
			{
				auto const& allowed = m_map.get_allowed_spells();

				for (i32 i = 0; i < k_spell_count; ++i)
					if (spell_is(t_spell(i), k_spell_property_teachable))
						add_choice(m_list, get_spell_name(t_spell(i)), i, allowed[i]);
				show_choices(m_map.get_allowed_spells_customized());
			}

			void onOK() override
			{
				// The file leaves non-teachable spells set even though the
				// list below the Customize box never offers them.
				t_editor_adventure_map::t_spell_set all;

				all.set();
				apply(m_map.get_allowed_spells_customized(), m_map.get_allowed_spells(), read_choices(m_list, all),
				      &t_editor_adventure_map::set_allowed_spells, &t_editor_adventure_map::clear_allowed_spells);
			}
		};

		class t_allowed_skills : public t_allowed_page
		{
		public:
			explicit t_allowed_skills(t_editor_adventure_map& map) : t_allowed_page(map, "skills") {}

			void onInit() override
			{
				auto const& allowed = m_map.get_allowed_skills();

				for (i32 i = 0; i < k_skill_type_count; ++i)
					add_choice(m_list, get_name(t_skill_type(i)), i, allowed[i]);
				show_choices(m_map.get_allowed_skills_customized());
			}

			void onOK() override
			{
				apply(m_map.get_allowed_skills_customized(), m_map.get_allowed_skills(), read_choices<t_skill_set>(m_list),
				      &t_editor_adventure_map::set_allowed_skills, &t_editor_adventure_map::clear_allowed_skills);
			}
		};

		class t_allowed_artifacts : public t_allowed_page
		{
		public:
			explicit t_allowed_artifacts(t_editor_adventure_map& map) : t_allowed_page(map, "artifacts") {}

			void onInit() override
			{
				fill_artifacts(m_list, m_map.get_allowed_artifacts());
				show_choices(m_map.get_allowed_artifacts_customized());
			}

			void onOK() override
			{
				apply(m_map.get_allowed_artifacts_customized(), m_map.get_allowed_artifacts(), read_choices<t_artifact_set>(m_list),
				      &t_editor_adventure_map::set_allowed_artifacts, &t_editor_adventure_map::clear_allowed_artifacts);
			}
		};

		class t_carryover_artifacts : public t_map_page
		{
		public:
			explicit t_carryover_artifacts(t_editor_adventure_map& map) : t_map_page(IDD_MAP_PROPERTIES_CARRYOVER_ARTIFACTS, map) {}

			void onInit() override
			{
				auto& incoming = get<CheckList>(IDC_CARRYOVER_IN_ARTIFACTS);
				auto& outgoing = get<CheckList>(IDC_CARRYOVER_OUT_ARTIFACTS);

				for (auto list : { &incoming, &outgoing })
					list->setColumnWidth(list->rect().width / 2);
				fill_artifacts(incoming, m_map.get_carryover_in_artifacts());
				fill_artifacts(outgoing, m_map.get_carryover_out_artifacts());
			}

			void onOK() override
			{
				auto incoming = read_choices<t_artifact_set>(get<CheckList>(IDC_CARRYOVER_IN_ARTIFACTS));
				auto outgoing = read_choices<t_artifact_set>(get<CheckList>(IDC_CARRYOVER_OUT_ARTIFACTS));

				if (incoming != m_map.get_carryover_in_artifacts())
				{
					m_map.set_carryover_in_artifacts(incoming);
					m_changed = true;
				}
				if (outgoing != m_map.get_carryover_out_artifacts())
				{
					m_map.set_carryover_out_artifacts(outgoing);
					m_changed = true;
				}
			}
		};
	}

	std::unique_ptr<t_map_page> carryover_artifacts(t_editor_adventure_map& map)
	{
		return std::make_unique<t_carryover_artifacts>(map);
	}

	void add_map_choices(t_map_pages& pages, t_editor_adventure_map& map)
	{
		pages.emplace_back(std::make_unique<t_allowed_heroes>(map));
		pages.emplace_back(std::make_unique<t_allowed_spells>(map));
		pages.emplace_back(std::make_unique<t_allowed_skills>(map));
		pages.emplace_back(std::make_unique<t_allowed_artifacts>(map));
	}
}
