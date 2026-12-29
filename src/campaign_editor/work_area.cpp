#include "precompiled.h"

#include "editor_window.h"

#include <algorithm>
#include <filesystem>

#include "dialogs/FileDialog.h"
#include "editor_layout.h"

namespace
{
	using namespace dialogs;

	enum : i32 { k_documents = 1'001, k_scenarios, k_new, k_open };

	ControlTemplate const controls[] = {
		{ Kind::Combo, k_documents, { 0, 0, 110, 150 }, 0, "" },
		{ Kind::Combo, k_scenarios, { 0, 0, 110, 150 }, 0, "" },
		{ Kind::PushButton, k_new, {}, 0, "&New..." },
		{ Kind::PushButton, k_open, {}, 0, "&Open..." },
	};
	DialogTemplate const shape = { 0, "Workspace", 0, 0, kInside, "", controls };
}

namespace editor
{
	t_work_area::t_work_area(t_editor_window& window)
		: Dialog(shape), view(static_cast<t_map_view&>(adopt(std::make_unique<t_map_view>()))),
		  overview(static_cast<t_overview&>(adopt(std::make_unique<t_overview>(view)))), m_window(window)
	{
		onSelect(k_documents, &t_work_area::change_document);
		onSelect(k_scenarios, &t_work_area::change_scenario);
		onClick(k_new, &t_work_area::new_campaign);
		onClick(k_open, &t_work_area::open_campaign);
		show();
	}

	void t_work_area::onSize()
	{
		constexpr i32 gap = 6;
		i32 const width = std::min(rect().width / 3, 244);
		i32 const left = rect().width - width;
		i32 const inner = std::max(0, width - gap * 2);
		i32 const half = (inner - gap) / 2;

		control(k_new).setRect({ left + gap, gap, half, 28 });
		control(k_open).setRect({ left + 2 * gap + half, gap, half, 28 });
		control(k_documents).setRect({ left + gap, 40, inner, 26 });
		control(k_scenarios).setRect({ left + gap, 70, inner, 26 });
		i32 const size = std::clamp(rect().height - 110, 0, inner);

		overview.setRect({ left + (width - size) / 2, 102, size, size });
		overview.resize();
		view.setRect({ 0, 0, left, rect().height });
		view.resize();
	}

	void t_work_area::list_documents(std::vector<std::unique_ptr<t_document>> const& documents, t_document* current)
	{
		auto& list = get<dialogs::Combo>(k_documents);

		list.clear();
		for (auto const& document : documents)
		{
			std::string name = dialogs::textOfPath(std::filesystem::path(document->path()).filename().string());

			if (name.empty())
				name = document->multiple() ? document->multiple()->get_name() : document->map().get_map_name();
			i32 index = list.add((document->modified() ? "* " : "") + name);

			if (document.get() == current)
				list.select(index);
		}
		list.enable(!documents.empty());
	}

	void t_work_area::list_scenarios(t_document* document)
	{
		auto& list = get<dialogs::Combo>(k_scenarios);

		list.clear();
		list.enable(document && document->multiple());
		if (!document)
			return;
		auto& campaign = document->campaign();

		for (i32 i = 0; i < campaign.get_map_count(); ++i)
		{
			auto& map = campaign.get_map(campaign.get_map_id(i));

			list.add(std::to_string(i + 1) + ". " + map.get_map_name());
		}
		list.select(document->position());
	}

	void t_work_area::change_document()
	{
		m_window.show_document(get<dialogs::Combo>(k_documents).selected());
	}

	void t_work_area::change_scenario()
	{
		m_window.show_scenario(get<dialogs::Combo>(k_scenarios).selected());
	}

	void t_work_area::new_campaign()
	{
		m_window.command(ID_FILE_NEW);
	}

	void t_work_area::open_campaign()
	{
		m_window.command(ID_FILE_OPEN);
	}
}
