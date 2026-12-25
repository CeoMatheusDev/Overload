/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include <OvTools/Eventing/Event.h>

namespace OvEditor::Core
{
	/**
	* Base class of every undoable editor action.
	*
	* Commands are the only way a tool should modify the scene. It gives undo/redo
	* for free and keeps the mutation logic testable in isolation.
	*/
	class ICommand
	{
	public:
		virtual ~ICommand() = default;

		/**
		* Returns the label displayed in the edit menu / console
		*/
		virtual std::string GetName() const = 0;

		/**
		* Applies the command
		*/
		virtual void Execute() = 0;

		/**
		* Reverts the command
		*/
		virtual void Undo() = 0;

		/**
		* Returns true if the given command can be merged into this one.
		* Used to coalesce continuous edits (Such as dragging a slider) into a single undo step.
		* @param p_other
		*/
		virtual bool CanMergeWith(const ICommand& p_other) const
		{
			static_cast<void>(p_other);
			return false;
		}

		/**
		* Merges the given command into this one
		* @param p_other
		*/
		virtual void MergeWith(const ICommand& p_other)
		{
			static_cast<void>(p_other);
		}
	};

	/**
	* Bounded undo/redo history.
	*/
	class CommandStack
	{
	public:
		/**
		* Creates a command stack
		* @param p_maxDepth (Maximum number of undoable commands kept in memory)
		*/
		explicit CommandStack(size_t p_maxDepth = 256);

		/**
		* Executes the given command and pushes it on the stack.
		* The redo history is dropped, unless the command is merged with the previous one.
		* @param p_command
		*/
		void Execute(std::unique_ptr<ICommand> p_command);

		/**
		* Undoes the last command. Returns true on success.
		*/
		bool Undo();

		/**
		* Redoes the last undone command. Returns true on success.
		*/
		bool Redo();

		/**
		* Returns true if a command can be undone
		*/
		bool CanUndo() const;

		/**
		* Returns true if a command can be redone
		*/
		bool CanRedo() const;

		/**
		* Removes the whole history
		*/
		void Clear();

		/**
		* Returns the name of the next command that would be undone
		*/
		std::string GetUndoName() const;

		/**
		* Returns the name of the next command that would be redone
		*/
		std::string GetRedoName() const;

		/**
		* Returns the number of undoable commands
		*/
		size_t GetUndoCount() const;

		/**
		* Returns the number of redoable commands
		*/
		size_t GetRedoCount() const;

		/**
		* Returns the maximum number of undoable commands
		*/
		size_t GetMaxDepth() const;

	public:
		/** Invoked when the history changes */
		OvTools::Eventing::Event<> ChangedEvent;

	private:
		std::vector<std::unique_ptr<ICommand>> m_undoStack;
		std::vector<std::unique_ptr<ICommand>> m_redoStack;
		size_t m_maxDepth;
	};
}
