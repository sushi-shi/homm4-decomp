// The pages edit a copy of the stack. Only accepting the containing
// properties sheet replaces the adventure object in the document.
#include "precompiled.h"

#include "inventory.h"

#include <algorithm>
#include <charconv>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "artifact_properties.h"
#include "artifact_slot.h"
#include "campaign_editor_strings.h"
#include "default_heroes.h"
#include "edit_object.h"
#include "editor_hero.h"
#include "editor_layout.h"
#include "events.h"
#include "hero_class_properties.h"
#include "portrait_ids.h"
#include "replace_keywords.h"
#include "skill_properties.h"
#include "spell_properties.h"

namespace editor
{
	namespace
	{
		using namespace dialogs;

		i32 number(Dialog& dialog, i32 id, i32 low, i32 high)
		{
			auto const& text = dialog.control(id).text();
			i32 value = low;

			std::from_chars(text.data(), text.data() + text.size(), value);
			return std::clamp(value, low, high);
		}

		class t_general : public Page
		{
		public:
			explicit t_general(t_editor_hero& hero) : Page(IDD_HERO_PROPERTIES), m_hero(hero)
			{
				translate_dialog(*this);
				onSelect(IDC_HERO_CLASS, &t_general::change_class);
				onSelect(IDC_GENDER, &t_general::change_gender);
				onClick(IDC_CUSTOM_HERO_NAME, &t_general::change_name);
				onClick(IDC_CUSTOM_BIOGRAPHY, &t_general::change_biography);
				onClick(IDC_CUSTOM_PORTRAIT, &t_general::change_portrait);
				onStep(IDC_PORTRAIT_SPIN, &t_general::step_portrait);
			}

			void onInit() override
			{
				auto& types = get<Combo>(IDC_HERO_CLASS);
				auto& gender = get<Combo>(IDC_GENDER);

				types.setItemData(types.add(k_random_str), k_random_hero_class);
				for (i32 i = k_hero_class_knight; i < k_hero_class_basic_count; ++i)
					types.setItemData(types.add(get_class_name(t_hero_class(i))), i);
				types.select(types.itemWith(m_hero.get_class()));
				gender.setItemData(gender.add(k_random_str), k_gender_unknown);
				gender.setItemData(gender.add(k_male_str), k_gender_male);
				gender.setItemData(gender.add(k_female_str), k_gender_female);
				gender.select(gender.itemWith(m_hero.get_gender()));
				control(IDC_NAME).setText(m_hero.get_name());
				control(IDC_BIOGRAPHY).setText(m_hero.get_biography());
				get<Button>(IDC_CUSTOM_HERO_NAME).setCheck(!m_hero.get_name().empty());
				get<Button>(IDC_CUSTOM_BIOGRAPHY).setCheck(!m_hero.get_biography().empty());
				get<Button>(IDC_CUSTOM_PORTRAIT).setCheck(m_hero.get_portrait_id() != -1);
				update_portraits(m_hero.get_portrait_id());
				update_class();
			}

			void update_class()
			{
				auto type = ::get_hero_class(m_hero.get_class(), m_hero.get_skills());

				control(IDC_ACTUAL_CLASS).setText(type == k_random_hero_class ? k_unknown_str.get() : get_class_name(type));
			}

			bool onApply() override
			{
				if (get<Button>(IDC_CUSTOM_HERO_NAME).check() && !is_valid_hero_name(control(IDC_NAME).text()))
					return request_text(IDC_NAME);
				if (get<Button>(IDC_CUSTOM_BIOGRAPHY).check() && !is_valid_hero_biography(control(IDC_BIOGRAPHY).text()))
					return request_text(IDC_BIOGRAPHY);
				return true;
			}

			void onOK() override
			{
				m_hero.set_name(get<Button>(IDC_CUSTOM_HERO_NAME).check() ? control(IDC_NAME).text() : "");
				auto biography = get<Button>(IDC_CUSTOM_BIOGRAPHY).check() ? control(IDC_BIOGRAPHY).text() : "";

				std::erase(biography, '\r');
				m_hero.set_biography(biography);
			}

			std::function<void()> changed_class;

		private:
			t_editor_hero& m_hero;
			std::vector<i32> m_portraits;

			bool request_text(i32 id)
			{
				static_cast<Sheet*>(parent())->setActivePage(*this);
				messageBox("Enter some text or uncheck the custom field.", text(), Buttons::OK, Sign::Warning);
				control(id).focus();
				return false;
			}

			void change_class()
			{
				auto type = t_hero_class(get<Combo>(IDC_HERO_CLASS).selectedData(k_random_hero_class));

				if (type == m_hero.get_class())
					return;
				m_hero.set_class(type);
				changed_class();
				update_portraits(-1);
				update_class();
			}

			void change_gender()
			{
				m_hero.set_gender(t_gender(get<Combo>(IDC_GENDER).selectedData(k_gender_unknown)));
				update_portraits(-1);
			}

			void update_portraits(i32 current)
			{
				m_portraits.clear();
				if (m_hero.get_class() != k_random_hero_class && m_hero.get_gender() != k_gender_unknown)
					m_portraits = get_portrait_ids(m_hero.get_class(), m_hero.get_gender() == k_gender_male);
				// A map can specify an installed portrait outside the usual class.
				auto it = std::find(m_portraits.begin(), m_portraits.end(), current);
				i32 index = i32(it - m_portraits.begin());

				if (current != -1 && it == m_portraits.end())
					m_portraits.push_back(current);
				auto& custom = get<Button>(IDC_CUSTOM_PORTRAIT);

				if (m_portraits.empty())
					custom.setCheck(false);
				custom.enable(!m_portraits.empty());
				auto& spin = get<Spin>(IDC_PORTRAIT_SPIN);

				spin.setRange(0, std::max(0, i32(m_portraits.size()) - 1));
				spin.setPosition(current == -1 ? 0 : index);
				show_portrait();
			}

			void change_portrait()
			{
				get<Spin>(IDC_PORTRAIT_SPIN).setPosition(0);
				show_portrait();
			}

			bool step_portrait(i32 position, i32 step)
			{
				get<Spin>(IDC_PORTRAIT_SPIN).setPosition(position + step);
				show_portrait();
				return false;
			}

			void show_portrait()
			{
				auto& spin = get<Spin>(IDC_PORTRAIT_SPIN);
				bool custom = get<Button>(IDC_CUSTOM_PORTRAIT).check() && !m_portraits.empty();
				i32 id = custom ? m_portraits[spin.position()] : -1;

				spin.enable(custom);
				m_hero.set_portrait_id(id);
				get<Picture>(IDC_PORTRAIT).setImage(portrait_picture(id));
				default_text();
			}

			void default_text()
			{
				i32 portrait = m_hero.get_portrait_id();
				i32 id = portrait == -1 ? -1 : get_default_biography_id_from_portrait_id(portrait);
				bool name = get<Button>(IDC_CUSTOM_HERO_NAME).check();
				bool biography = get<Button>(IDC_CUSTOM_BIOGRAPHY).check();

				control(IDC_NAME).enable(name);
				control(IDC_BIOGRAPHY).enable(biography);
				if (!name)
					control(IDC_NAME).setText(id == -1 ? k_unknown_str.get() : get_default_name(id));
				if (!biography)
					control(IDC_BIOGRAPHY).setText(id == -1 ? k_unknown_str.get() : get_default_biography(id));
			}

			void change_name()
			{
				control(IDC_NAME).setText("");
				default_text();
				if (control(IDC_NAME).isUsable())
					control(IDC_NAME).focus();
			}

			void change_biography()
			{
				control(IDC_BIOGRAPHY).setText("");
				default_text();
				if (control(IDC_BIOGRAPHY).isUsable())
					control(IDC_BIOGRAPHY).focus();
			}
		};

		t_skill_masteries starting_skills(t_hero_class type)
		{
			t_skill_masteries result;

			if (type != k_random_hero_class)
				for (auto skill : get_starting_skills(type))
					result[skill.type] = skill.mastery;
			return result;
		}

		// Lowering one skill can invalidate several others. Apply their limits
		// again until every skill has its prerequisites.
		void set_skill(t_skill_masteries& skills, t_skill_type type, t_skill_mastery level)
		{
			if (level > skills[type])
			{
				for (auto requirement : get_requirements(t_skill(type, level)))
					if (skills[requirement.type] < requirement.mastery)
						set_skill(skills, requirement.type, requirement.mastery);
				skills[type] = level;
				return;
			}
			skills[type] = level;
			bool changed;

			do
			{
				changed = false;
				for (i32 i = k_skill_tactics; i < k_skill_type_count; ++i)
				{
					if (skills[i] == k_mastery_none)
						continue;
					for (auto requirement : get_requirements(t_skill(t_skill_type(i), skills[i])))
						if (skills[requirement.type] < requirement.mastery)
						{
							skills[i] = t_skill_mastery(skills[i] - 1);
							changed = true;
							break;
						}
				}
			} while (changed);
		}

		class t_choose_skill : public Dialog
		{
		public:
			t_choose_skill() : Dialog(IDD_SELECT_SKILL), list(get<List>(IDC_SELECT_SKILL_SKILLS))
			{
				translate_dialog(*this);
				onSelect(IDC_SELECT_SKILL_SKILLS, &t_choose_skill::update);
				onDoubleClick(IDC_SELECT_SKILL_SKILLS, &t_choose_skill::onOK);
			}

			void add(t_skill_type skill)
			{
				list.setItemData(list.add((skill < k_primary_skill_count ? "" : "    ") + get_name(skill)), skill);
			}

			void onInit() override { update(); }

			void onOK() override
			{
				if (list.selected() >= 0)
					Dialog::onOK();
			}

			List& list;

		private:
			void update() { control(IDOK).enable(list.selected() >= 0); }
		};

		class t_skills : public Page
		{
		public:
			t_skills(t_editor_hero& hero, t_general& general)
				: Page(IDD_HERO_SKILLS), m_hero(hero), m_general(general), m_list(get<List>(IDC_HERO_SKILLS))
			{
				translate_dialog(*this);
				onClick(IDC_CUSTOM_HERO_SKILLS, &t_skills::toggle_skills);
				onClick(IDC_CUSTOM_EXP_LEVEL, &t_skills::toggle_level);
				onClick(IDC_NEW_BUTTON, &t_skills::add);
				onClick(IDC_EDIT_BUTTON, &t_skills::edit);
				onDoubleClick(IDC_HERO_SKILLS, &t_skills::edit);
				onSelect(IDC_HERO_SKILLS, &t_skills::buttons);
				onClick(IDC_REMOVE_BUTTON, &t_skills::remove);
				onClick(IDC_REMOVE_ALL_BUTTON, &t_skills::reset);
				onKey(IDC_HERO_SKILLS, &t_skills::key);
			}

			void changed_class()
			{
				if (m_hero.get_class() == k_random_hero_class)
					m_hero.set_skills(nullptr);
				else if (m_hero.get_skills())
					m_hero.set_skills(std::make_unique<t_skill_masteries>(starting_skills(m_hero.get_class())));
			}

			void onInit() override
			{
				get<Edit>(IDC_EXP_LEVEL).setLimit(2);
				get<Spin>(IDC_EXP_LEVEL_SPIN).setRange(1, k_maximum_hero_level);
				get<Button>(IDC_CUSTOM_EXP_LEVEL).setCheck(m_hero.get_level() != 0);
				control(IDC_EXP_LEVEL).setText(std::to_string(m_hero.get_level()));
				toggle_level();
			}

			void onShow() override
			{
				Page::onShow();
				get<Button>(IDC_CUSTOM_HERO_SKILLS).setCheck(m_hero.get_skills() != nullptr);
				control(IDC_CUSTOM_HERO_SKILLS).enable(m_hero.get_class() != k_random_hero_class);
				refresh(selected());
			}

			void onOK() override
			{
				m_hero.set_level(get<Button>(IDC_CUSTOM_EXP_LEVEL).check() ?
				                 number(*this, IDC_EXP_LEVEL, 1, k_maximum_hero_level) : 0);
			}

		private:
			t_editor_hero& m_hero;
			t_general& m_general;
			List& m_list;

			t_skill_type selected() const { return t_skill_type(m_list.selectedData(k_skill_none)); }

			void toggle_level()
			{
				bool custom = get<Button>(IDC_CUSTOM_EXP_LEVEL).check();

				control(IDC_EXP_LEVEL).enable(custom);
				control(IDC_EXP_LEVEL_SPIN).enable(custom);
				if (!custom)
				{
					auto* skills = m_hero.get_skills();
					i32 level = skills ? compute_default_experience_level(m_hero.get_class(), get_skills(*skills)) : 1;

					control(IDC_EXP_LEVEL).setText(std::to_string(level));
				}
			}

			void toggle_skills()
			{
				if (get<Button>(IDC_CUSTOM_HERO_SKILLS).check())
					reset();
				else
				{
					m_hero.set_skills(nullptr);
					refresh(k_skill_none);
				}
			}

			void append(t_skill_type type, t_skill_mastery level)
			{
				auto pad = type >= k_primary_skill_count ? "    " : "";

				m_list.setItemData(m_list.add(pad + get_name(t_skill(type, level))), type);
			}

			void refresh(t_skill_type select)
			{
				auto type = m_hero.get_class();
				auto* custom = m_hero.get_skills();
				auto skills = custom ? *custom : starting_skills(type);

				m_list.clear();
				if (type == k_random_hero_class)
					m_list.setItemData(m_list.add(k_unknown_str), k_skill_none);
				for (i32 i = k_skill_tactics; i < k_primary_skill_count; ++i)
				{
					if (skills[i] == k_mastery_none)
						continue;
					append(t_skill_type(i), skills[i]);
					for (i32 j = k_skill_offense; j < k_skill_type_count; ++j)
						if (skills[j] != k_mastery_none && get_primary_skill(t_skill_type(j)) == i)
							append(t_skill_type(j), skills[j]);
				}
				m_list.enable(custom != nullptr);
				if (select != k_skill_none)
					m_list.select(m_list.itemWith(select));
				toggle_level();
				buttons();
				m_general.update_class();
			}

			bool allowed(t_skill_type type) const
			{
				auto* skills = m_hero.get_skills();

				if (!skills || (*skills)[type] != k_mastery_none)
					return false;
				i32 count = std::count_if(skills->begin(), skills->begin() + k_primary_skill_count,
				                          [](auto mastery) { return mastery != k_mastery_none; });

				return count < k_primary_skill_limit
				       || (type >= k_primary_skill_count && (*skills)[get_primary_skill(type)] != k_mastery_none);
			}

			void buttons()
			{
				auto* skills = m_hero.get_skills();
				auto start = starting_skills(m_hero.get_class());
				bool can_add = false;

				for (i32 i = k_skill_tactics; i < k_skill_type_count && !can_add; ++i)
					can_add = allowed(t_skill_type(i));
				control(IDC_NEW_BUTTON).enable(can_add);
				control(IDC_EDIT_BUTTON).enable(skills && selected() != k_skill_none);
				control(IDC_REMOVE_BUTTON).enable(skills && selected() != k_skill_none && start[selected()] == k_mastery_none);
				control(IDC_REMOVE_ALL_BUTTON).enable(skills && *skills != start);
			}

			void choose(t_choose_skill& dialog, t_skill_type type)
			{
				auto* skills = m_hero.get_skills();

				if (!skills)
					return;
				if (type == k_skill_none)
					dialog.setRadio(IDC_SELECT_SKILL_BASIC, k_mastery_basic);
				else
				{
					dialog.list.select(0);
					dialog.setRadio(IDC_SELECT_SKILL_BASIC, (*skills)[type]);
					auto first = starting_skills(m_hero.get_class())[type];

					for (i32 i = k_mastery_basic; i < first; ++i)
						dialog.control(IDC_SELECT_SKILL_BASIC + i).enable(false);
				}
				if (dialog.run() != IDOK)
					return;
				type = t_skill_type(dialog.list.selectedData(k_skill_none));
				auto result = std::make_unique<t_skill_masteries>(*skills);

				set_skill(*result, type, t_skill_mastery(dialog.radio(IDC_SELECT_SKILL_BASIC)));
				m_hero.set_skills(std::move(result));
				refresh(type);
			}

			void add()
			{
				t_choose_skill dialog;

				for (i32 i = k_skill_tactics; i < k_primary_skill_count; ++i)
				{
					if (allowed(t_skill_type(i)))
						dialog.add(t_skill_type(i));
					for (i32 j = k_skill_offense; j < k_skill_type_count; ++j)
						if (allowed(t_skill_type(j)) && get_primary_skill(t_skill_type(j)) == i)
							dialog.add(t_skill_type(j));
				}
				choose(dialog, k_skill_none);
			}

			void edit()
			{
				if (selected() == k_skill_none)
					return;
				t_choose_skill dialog;

				dialog.add(selected());
				choose(dialog, selected());
			}

			bool key(KeyPress press)
			{
				if (press.key != Key::Delete || !control(IDC_REMOVE_BUTTON).isUsable())
					return false;
				remove();
				return true;
			}

			void remove()
			{
				auto skills = std::make_unique<t_skill_masteries>(*m_hero.get_skills());

				set_skill(*skills, selected(), k_mastery_none);
				m_hero.set_skills(std::move(skills));
				refresh(k_skill_none);
			}

			void reset()
			{
				m_hero.set_skills(std::make_unique<t_skill_masteries>(starting_skills(m_hero.get_class())));
				refresh(selected());
			}
		};

		class t_equipment : public Page
		{
		public:
			explicit t_equipment(t_editor_hero& hero)
				: Page(IDD_HERO_ARTIFACTS), m_hero(hero), m_bag(hero.get_artifacts(), IDD_HERO_BACKPACK),
				  m_list(get<List>(IDC_EQUIPPED_ARTIFACTS))
			{
				translate_dialog(*this);
				onClick(IDC_NEW_EDIT_BUTTON, &t_equipment::edit);
				onDoubleClick(IDC_EQUIPPED_ARTIFACTS, &t_equipment::edit);
				onSelect(IDC_EQUIPPED_ARTIFACTS, &t_equipment::update);
				onClick(IDC_REMOVE_BUTTON, &t_equipment::remove_one);
				onClick(IDC_REMOVE_ALL_BUTTON, &t_equipment::clear_all);
			}

			void onInit() override
			{
				auto const& labels = control(IDC_NEW_EDIT_BUTTON).text();
				auto split = labels.find('\n');

				m_new = labels.substr(0, split);
				m_edit = split == std::string::npos ? m_new : labels.substr(split + 1);
				place_panel(*this, IDC_PANE, m_bag);
				refresh(k_artifact_slot_none);
			}

			void onOK() override { m_hero.set_artifacts(m_bag.artifacts()); }

		private:
			t_editor_hero& m_hero;
			t_backpack m_bag;
			List& m_list;
			std::string m_new;
			std::string m_edit;

			t_artifact_slot selected() const { return t_artifact_slot(m_list.selectedData(k_artifact_slot_none)); }

			bool free_hand() const
			{
				auto* right = m_hero.get_artifact(k_artifact_slot_right_hand);

				return !right || get_slot(right->get_type()) != k_artifact_slot_both_hands;
			}

			void update()
			{
				auto slot = selected();
				bool present = slot != k_artifact_slot_none && m_hero.get_artifact(slot);

				control(IDC_NEW_EDIT_BUTTON).enable(slot != k_artifact_slot_none && (slot != k_artifact_slot_left_hand || free_hand()));
				control(IDC_NEW_EDIT_BUTTON).setText(present ? m_edit : m_new);
				control(IDC_REMOVE_BUTTON).enable(present);
			}

			void refresh(t_artifact_slot selected)
			{
				bool any = false;

				m_list.clear();
				for (i32 i = k_artifact_slot_bow; i < k_artifact_slot_hero_count; ++i)
				{
					auto slot = t_artifact_slot(i);
					auto* artifact = m_hero.get_artifact(slot);
					auto caption = get_artifact_slot_name(slot) + "   " + (artifact ? artifact->get_name() : k_empty_slot_str.get());

					m_list.setItemData(m_list.add(caption), slot);
					any |= artifact != nullptr;
				}
				control(IDC_REMOVE_ALL_BUTTON).enable(any);
				m_list.select(m_list.itemWith(selected));
				update();
			}

			void edit()
			{
				auto slot = selected();

				if (slot == k_artifact_slot_none || (slot == k_artifact_slot_left_hand && !free_hand()))
					return;
				bool one_handed = slot == k_artifact_slot_right_hand && m_hero.get_artifact(k_artifact_slot_left_hand);
				auto* old = m_hero.get_artifact(slot);

				if (auto item = choose_artifact(slot, one_handed, old ? old->get_type() : k_artifact_none))
				{
					m_hero.set_artifact(std::move(item), slot);
					refresh(slot);
				}
			}

			void remove_one()
			{
				auto slot = selected();

				m_hero.remove_artifact(slot);
				refresh(slot);
			}

			void clear_all()
			{
				for (i32 i = k_artifact_slot_bow; i < k_artifact_slot_hero_count; ++i)
					m_hero.remove_artifact(t_artifact_slot(i));
				refresh(selected());
			}
		};

		class t_spells : public Page
		{
		public:
			explicit t_spells(t_editor_hero& hero) : Page(IDD_HERO_SPELLS), m_hero(hero)
			{
				translate_dialog(*this);
			}

			void onInit() override
			{
				auto& list = get<CheckList>(IDC_HERO_SPELLS);

				list.setColumnWidth(list.rect().width / 2);
				for (i32 i = k_spell_acid; i < k_spell_count; ++i)
				{
					auto spell = t_spell(i);

					if (!spell_is(spell, k_spell_property_teachable))
						continue;
					i32 row = list.add(get_spell_name(spell));

					list.setItemData(row, i);
					list.setCheck(row, m_hero.get_spells().test(i));
				}
			}

			void onOK() override
			{
				auto& list = get<CheckList>(IDC_HERO_SPELLS);
				auto spells = m_hero.get_spells();

				for (i32 row = 0; row < list.count(); ++row)
					spells.set(list.itemData(row), list.check(row) != 0);
				m_hero.set_spells(spells);
			}

		private:
			t_editor_hero& m_hero;
		};

		class t_bonuses : public Page
		{
		public:
			explicit t_bonuses(t_editor_hero& hero) : Page(IDD_HERO_BONUSES), m_hero(hero)
			{
				translate_dialog(*this);
			}

			void onInit() override
			{
				for (auto field : fields)
				{
					get<Edit>(field.edit).setLimit(2);
					get<Spin>(field.spin).setRange(0, k_maximum_hero_bonus);
					control(field.edit).setText(std::to_string(m_hero.get_bonus(field.bonus)));
				}
			}

			void onOK() override
			{
				for (auto field : fields)
					m_hero.set_bonus(field.bonus, number(*this, field.edit, 0, k_maximum_hero_bonus));
			}

		private:
			t_editor_hero& m_hero;
			struct t_field
			{
				i32 edit;
				i32 spin;
				t_editor_hero::t_bonus bonus;
			};
			// The first two labels say damage and hit points. The game applies
			// those bonuses to attack and defense.
			static constexpr t_field fields[] = {
				{ IDC_DAMAGE_BONUS, IDC_DAMAGE_BONUS_SPIN, t_editor_hero::k_bonus_attack },
				{ IDC_HIT_POINT_BONUS, IDC_HIT_POINT_BONUS_SPIN, t_editor_hero::k_bonus_defense },
				{ IDC_SPEED_BONUS, IDC_SPEED_BONUS_SPIN, t_editor_hero::k_bonus_speed },
				{ IDC_SPELL_POINT_BONUS, IDC_SPELL_POINT_BONUS_SPIN, t_editor_hero::k_bonus_spell_points },
			};
		};
	}

	static bool run(t_editor_hero& hero, t_edit_script_context_info const& context, std::string const& title)
	{
		t_general general(hero);
		t_skills skills(hero, general);
		t_equipment equipment(hero);
		t_spells spells(hero);
		t_bonuses bonuses(hero);
		auto events = events_page(hero, context);
		t_ai_page ai(hero.get_ai_importance());
		Sheet sheet(title.empty() ? replace_keywords(k_object_properties_fmt_str, "%type_name", k_hero_str) : title);

		general.changed_class = [&skills] { skills.changed_class(); };
		sheet.addPage(general);
		sheet.addPage(skills);
		sheet.addPage(equipment);
		sheet.addPage(spells);
		sheet.addPage(bonuses);
		if (events)
			sheet.addPage(*events);
		sheet.addPage(ai);
		if (sheet.run() != IDOK)
			return false;
		hero.set_ai_importance(ai.importance);
		return true;
	}

	bool edit_hero(t_editor_hero& hero, t_edit_script_context_info const& context, std::string const& title)
	{
		t_editor_hero const before = hero;

		return run(hero, context, title) && !(hero == before);
	}

	std::unique_ptr<t_editor_hero> create_hero(t_edit_script_context_info const& context, std::string const& title)
	{
		auto hero = std::make_unique<t_editor_hero>(k_random_hero_class, k_gender_unknown);

		return run(*hero, context, title) ? std::move(hero) : nullptr;
	}
}
