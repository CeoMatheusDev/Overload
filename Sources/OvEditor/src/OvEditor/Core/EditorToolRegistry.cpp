/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <stdexcept>

#include <OvDebug/Logger.h>
#include <OvEditor/Core/EditorToolHost.h>
#include <OvEditor/Core/EditorToolRegistry.h>

OvEditor::Core::IEditorTool& OvEditor::Core::EditorToolRegistry::Register(
	std::unique_ptr<IEditorTool> p_tool,
	EditorToolHost* p_host
)
{
	if (!p_tool)
	{
		throw std::invalid_argument("Cannot register an empty editor tool.");
	}

	const auto name = p_tool->GetName();

	if (GetTool(name) != nullptr)
	{
		OVLOG_WARNING("Editor tool \"" + name + "\" is already registered, replacing it.");
		Unregister(name);
	}

	ToolEntry entry;
	entry.tool = std::move(p_tool);
	entry.enabled = !m_disabledTools.contains(name);

	IEditorTool& tool = *entry.tool;
	m_tools.push_back(std::move(entry));

	if (p_host)
	{
		tool.OnAttach(*p_host);
	}

	return tool;
}

bool OvEditor::Core::EditorToolRegistry::Unregister(const std::string& p_name)
{
	const auto found = std::find_if(m_tools.begin(), m_tools.end(), [&p_name](const ToolEntry& p_entry)
	{
		return p_entry.tool && p_entry.tool->GetName() == p_name;
	});

	if (found == m_tools.end())
	{
		return false;
	}

	found->tool->OnDetach();
	m_tools.erase(found);

	return true;
}

OvEditor::Core::IEditorTool* OvEditor::Core::EditorToolRegistry::GetTool(const std::string& p_name) const
{
	const auto found = std::find_if(m_tools.begin(), m_tools.end(), [&p_name](const ToolEntry& p_entry)
	{
		return p_entry.tool && p_entry.tool->GetName() == p_name;
	});

	return found != m_tools.end() ? found->tool.get() : nullptr;
}

std::vector<OvEditor::Core::IEditorTool*> OvEditor::Core::EditorToolRegistry::GetTools() const
{
	std::vector<IEditorTool*> tools;

	for (const auto& entry : m_tools)
	{
		if (entry.tool)
		{
			tools.push_back(entry.tool.get());
		}
	}

	std::sort(tools.begin(), tools.end(), [](const IEditorTool* p_lhs, const IEditorTool* p_rhs)
	{
		if (p_lhs->GetPriority() != p_rhs->GetPriority())
		{
			return p_lhs->GetPriority() < p_rhs->GetPriority();
		}

		return p_lhs->GetName() < p_rhs->GetName();
	});

	return tools;
}

std::vector<std::string> OvEditor::Core::EditorToolRegistry::GetToolNames() const
{
	std::vector<std::string> names;

	for (const auto* tool : GetTools())
	{
		names.push_back(tool->GetName());
	}

	return names;
}

void OvEditor::Core::EditorToolRegistry::AttachAll(EditorToolHost& p_host)
{
	m_host = &p_host;

	for (auto& entry : m_tools)
	{
		if (entry.tool)
		{
			entry.tool->OnAttach(p_host);
		}
	}

	m_attached = true;
}

void OvEditor::Core::EditorToolRegistry::DetachAll()
{
	for (auto& entry : m_tools)
	{
		if (entry.tool)
		{
			entry.tool->OnDetach();
		}
	}

	m_attached = false;
	m_host = nullptr;
}

void OvEditor::Core::EditorToolRegistry::Update(float p_deltaTime)
{
	for (auto& entry : m_tools)
	{
		if (entry.tool && entry.enabled)
		{
			entry.tool->OnUpdate(p_deltaTime);
		}
	}
}

void OvEditor::Core::EditorToolRegistry::Draw()
{
	for (auto& entry : m_tools)
	{
		if (entry.tool && entry.enabled)
		{
			entry.tool->OnDraw();
		}
	}
}

bool OvEditor::Core::EditorToolRegistry::SetEnabled(const std::string& p_name, bool p_enabled)
{
	for (auto& entry : m_tools)
	{
		if (!entry.tool || entry.tool->GetName() != p_name)
		{
			continue;
		}

		if (!p_enabled && entry.tool->IsRequired())
		{
			OVLOG_WARNING("Editor tool \"" + p_name + "\" is required and cannot be disabled.");
			return false;
		}

		entry.enabled = p_enabled;

		if (p_enabled)
		{
			m_disabledTools.erase(p_name);
		}
		else
		{
			m_disabledTools.insert(p_name);
		}

		return true;
	}

	return false;
}

bool OvEditor::Core::EditorToolRegistry::IsEnabled(const std::string& p_name) const
{
	for (const auto& entry : m_tools)
	{
		if (entry.tool && entry.tool->GetName() == p_name)
		{
			return entry.enabled;
		}
	}

	return false;
}

size_t OvEditor::Core::EditorToolRegistry::GetToolCount() const
{
	return m_tools.size();
}

bool OvEditor::Core::EditorToolRegistry::IsAttached() const
{
	return m_attached;
}
