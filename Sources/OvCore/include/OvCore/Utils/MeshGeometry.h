/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <vector>

#include <OvMaths/FVector3.h>

namespace OvRendering::Resources { class Model; class Mesh; }

namespace OvCore::Utils
{
	/**
	* CPU geometry extracted from a model, used to cook mesh and convex colliders
	*/
	struct MeshGeometry
	{
		std::vector<OvMaths::FVector3> positions;
		std::vector<std::uint32_t> indices;

		/**
		* Returns true if the geometry holds no usable triangle
		*/
		bool IsEmpty() const;

		/**
		* Returns the number of triangles of the geometry
		*/
		std::uint32_t GetTriangleCount() const;

		/**
		* Appends the geometry of a mesh to this geometry
		* @param p_mesh
		*/
		void Append(const OvRendering::Resources::Mesh& p_mesh);

		/**
		* Extracts the CPU geometry of a model
		* @param p_model
		* @param p_meshIndex Index of the mesh to extract, or -1 to merge every mesh of the model
		*/
		static MeshGeometry FromModel(const OvRendering::Resources::Model& p_model, int p_meshIndex);
	};
}
