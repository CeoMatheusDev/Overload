/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>

#include <OvEditor/Core/CommandStack.h>

OvEditor::Core::CommandStack::CommandStack(size_t p_maxDepth) :
	m_maxDepth{ std::max<size_t>(1, p_maxDepth) }
{
}

void OvEditor::Core::CommandStack::Execute(std::unique_ptr<ICommand> p_command)
{
	if (!p_command)
	{
		return;
	}

	const bool merged = !m_undoStack.empty() &&
		m_undoStack.back()->CanMergeWith(*p_command);

	if (merged)
	{
		m_undoStack.back()->MergeWith(*p_command);
	}
	else
	{
		p_command->Execute();
		m_undoStack.push_back(std::move(p_command));
	}

	m_redoStack.clear();

	while (m_undoStack.size() > m_maxDepth)
	{
		m_undoStack.erase(m_undoStack.begin());
	}

	ChangedEvent.Invoke();
}

bool OvEditor::Core::CommandStack::Undo()
{
	if (m_undoStack.empty())
	{
		return false;
	}

	auto command = std::move(m_undoStack.back());
	m_undoStack.pop_back();

	command->Undo();
	m_redoStack.push_back(std::move(command));

	ChangedEvent.Invoke();

	return true;
}

bool OvEditor::Core::CommandStack::Redo()
{
	if (m_redoStack.empty())
	{
		return false;
	}

	auto command = std::move(m_redoStack.back());
	m_redoStack.pop_back();

	command->Execute();
	m_undoStack.push_back(std::move(command));

	ChangedEvent.Invoke();

	return true;
}

bool OvEditor::Core::CommandStack::CanUndo() const
{
	return !m_undoStack.empty();
}

bool OvEditor::Core::CommandStack::CanRedo() const
{
	return !m_redoStack.empty();
}

void OvEditor::Core::CommandStack::Clear()
{
	m_undoStack.clear();
	m_redoStack.clear();
	ChangedEvent.Invoke();
}

std::string OvEditor::Core::CommandStack::GetUndoName() const
{
	return m_undoStack.empty() ? std::string{} : m_undoStack.back()->GetName();
}

std::string OvEditor::Core::CommandStack::GetRedoName() const
{
	return m_redoStack.empty() ? std::string{} : m_redoStack.back()->GetName();
}

size_t OvEditor::Core::CommandStack::GetUndoCount() const
{
	return m_undoStack.size();
}

size_t OvEditor::Core::CommandStack::GetRedoCount() const
{
	return m_redoStack.size();
}

size_t OvEditor::Core::CommandStack::GetMaxDepth() const
{
	return m_maxDepth;
}
