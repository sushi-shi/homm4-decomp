#ifndef EDITOR_WINDOW_H
#define EDITOR_WINDOW_H

#include <memory>
#include <string>
#include <vector>

#include "dialogs/Dialog.h"
#include "dialogs/MainWindow.h"
#include "document.h"
#include "map_view.h"

namespace editor
{
	inline char const k_window_title[] = "Heroes IV Campaign Editor";

	class t_editor_window;

	class t_work_area : public dialogs::Dialog
	{
	public:
		explicit t_work_area(t_editor_window& window);
		void onSize() override;
		void list_documents(std::vector<std::unique_ptr<t_document>> const& documents, t_document* current);
		void list_scenarios(t_document* document);

		t_map_view& view;
		t_overview& overview;

	private:
		void change_document();
		void change_scenario();
		void new_campaign();
		void open_campaign();

		t_editor_window& m_window;
	};

	class t_editor_window : public dialogs::MainWindow
	{
	public:
		t_editor_window();
		~t_editor_window() override;

		void open(std::string const& path);
		void show_document(i32 index);
		void show_scenario(i32 position);
		t_document* current() const { return m_document; }
		t_map_view& view() { return m_area.view; }

		bool hasChanges() const override;
		bool onClose() override;
		void onFileDropped(std::string const& path) override;
		i32 onIdle() override;
		std::string title() const override;
		std::string tip(i32 command) const override;

	private:
		void perform(i32 id);
		void update(i32 id, dialogs::CommandState& state);
		void insert(std::unique_ptr<t_document> document);
		void reset_view(bool keep_view = false);
		void update_lists();
		void indicate();
		void new_document();
		bool close_document();
		bool save(bool save_as);
		void add_scenario();
		void remove_scenario();
		void import_scenario();
		void export_scenario();

		std::vector<std::unique_ptr<t_document>> m_documents;
		t_document* m_document = nullptr;
		t_work_area m_area;
		dialogs::Toolbar& m_toolbar;
		std::string m_recent;
		bool m_grid = false;
		bool m_passability = false;
		bool m_animation = false;
	};
}

#endif
