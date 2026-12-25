/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <OvCore/SceneSystem/Prefab/PrefabNode.h>

namespace OvCore::SceneSystem
{
	/**
	* In-memory representation of a .ovprefab file.
	*
	* A prefab is a tree of nodes. Every node owns:
	* - A stable GUID, so instances can be linked back to it even if the prefab is edited
	* - Actor level properties
	* - The serialized data of its components and behaviours
	*
	* Nodes can point to another prefab (Nested prefabs), which is how complex assets are composed.
	* The asset knows how to load itself, save itself, validate its structure and produce
	* snapshots used to compute overrides.
	*/
	class PrefabAsset
	{
	public:
		/** Current version of the prefab file format */
		static constexpr uint32_t kFormatVersion = 1;

		/** Errors that can happen while loading a prefab */
		enum class ELoadError : int
		{
			NONE = 0,
			FILE_NOT_FOUND,
			PARSE_ERROR,
			NO_ACTOR
		};

		/** Detailed result of a prefab load */
		struct LoadReport
		{
			bool succeeded = false;
			ELoadError error = ELoadError::NONE;
			std::vector<std::string> errors;
			std::vector<std::string> warnings;
		};

		/**
		* Creates an empty prefab
		*/
		PrefabAsset() = default;

		/**
		* Loads a prefab from disk. Returns nullptr on failure (See p_report for details).
		* @param p_path
		* @param p_report (Optional)
		*/
		static std::unique_ptr<PrefabAsset> Load(const std::filesystem::path& p_path, LoadReport* p_report = nullptr);

		/**
		* Saves the prefab at the given path
		* @param p_path
		*/
		bool Save(const std::filesystem::path& p_path);

		/**
		* Saves the prefab at its source path
		*/
		bool Save();

		/**
		* Returns the node identified by the given GUID (Or nullptr on failure)
		* @param p_guid
		*/
		const PrefabNode* FindNode(uint64_t p_guid) const;

		/**
		* Returns a mutable node identified by the given GUID (Or nullptr on failure)
		* @param p_guid
		*/
		PrefabNode* FindNode(uint64_t p_guid);

		/**
		* Returns every node of the prefab, in file order
		*/
		const std::vector<PrefabNode>& GetNodes() const;

		/**
		* Adds a node to the prefab (Used when building prefabs from a live hierarchy)
		* @param p_node
		*/
		void AddNode(PrefabNode p_node);

		/**
		* Returns the root node of the prefab (Or nullptr if the prefab is empty)
		*/
		const PrefabNode* GetRootNode() const;

		/**
		* Returns the GUID of the root node (Or 0 if the prefab is empty)
		*/
		uint64_t GetRootGUID() const;

		/**
		* Returns the prefab file path
		*/
		const std::filesystem::path& GetSourcePath() const;

		/**
		* Defines the prefab file path
		* @param p_sourcePath
		*/
		void SetSourcePath(const std::filesystem::path& p_sourcePath);

		/**
		* Returns the name of the prefab
		*/
		std::string GetName() const;

		/**
		* Defines the name of the prefab
		* @param p_name
		*/
		void SetName(const std::string& p_name);

		/**
		* Returns the version of the file the prefab was loaded from
		*/
		uint32_t GetVersion() const;

		/**
		* Returns every prefab source referenced by a nested prefab node (Unique)
		*/
		std::vector<std::string> GetNestedPrefabSources() const;

		/**
		* Returns a snapshot of the given node (Or a snapshot with a zero GUID on failure)
		* @param p_nodeGUID
		*/
		PrefabNodeSnapshot MakeSnapshot(uint64_t p_nodeGUID) const;

		/**
		* Returns true if the prefab has no node
		*/
		bool IsEmpty() const;

		/**
		* Verifies the structure of the prefab (Missing parents, cycles, dead nodes...)
		* @param p_errors
		* @param p_warnings
		*/
		bool Validate(std::vector<std::string>& p_errors, std::vector<std::string>& p_warnings) const;

		/**
		* Rebuilds the child lists and node index from the parent GUIDs
		*/
		void RebuildHierarchy();

	private:
		void RebuildIndex();

	private:
		std::vector<PrefabNode> m_nodes;
		std::unordered_map<uint64_t, size_t> m_index;
		std::filesystem::path m_sourcePath;
		std::string m_name;
		uint32_t m_version = kFormatVersion;
		uint64_t m_rootGUID = 0;
	};
}
