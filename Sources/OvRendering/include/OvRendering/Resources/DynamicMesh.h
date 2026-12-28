/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>

#include <baregl/Buffer.h>
#include <baregl/VertexArray.h>
#include <OvRendering/Geometry/BoundingSphere.h>
#include <OvRendering/Resources/IMesh.h>

namespace OvRendering::Resources
{
	/**
	* Indexed mesh whose geometry is rewritten every frame (e.g. batched runtime UI).
	* Buffers use DYNAMIC_DRAW and only grow: once the capacity covers the largest frame, uploads
	* reuse the same GPU memory and no reallocation happens. The vertex layout is fixed at construction.
	* Dynamic meshes are not frustum-culled, so their bounding sphere is left empty.
	*/
	class DynamicMesh : public IMesh
	{
	public:
		/**
		* Constructor
		* @param p_layout Vertex attribute layout of the vertex type uploaded to this mesh
		* @param p_vertexStride Size in bytes of one vertex, matching p_layout (e.g. sizeof(MyVertex))
		*/
		DynamicMesh(baregl::data::VertexAttributeLayout p_layout, uint32_t p_vertexStride);

		/**
		* Uploads vertices and indices, growing the GPU buffers if needed
		* @param p_vertices Raw vertex data: p_vertexCount vertices of the layout passed at construction
		* @param p_vertexCount
		* @param p_indices
		* @param p_indexCount
		*/
		void Upload(const void* p_vertices, uint32_t p_vertexCount, const uint32_t* p_indices, uint32_t p_indexCount);

		/**
		* Bind the mesh (Actually bind its VAO)
		*/
		virtual void Bind() const override;

		/**
		* Unbind the mesh
		*/
		virtual void Unbind() const override;

		/**
		* Returns the number of vertices uploaded in the last Upload call
		*/
		virtual uint32_t GetVertexCount() const override;

		/**
		* Returns the number of indices uploaded in the last Upload call
		*/
		virtual uint32_t GetIndexCount() const override;

		/**
		* Returns an empty bounding sphere (dynamic meshes are not culled)
		*/
		virtual const Geometry::BoundingSphere& GetBoundingSphere() const override;

	private:
		baregl::Buffer m_vertexBuffer;
		baregl::Buffer m_indexBuffer;
		baregl::VertexArray m_vertexArray;
		uint32_t m_vertexStride = 0;
		uint64_t m_vertexCapacityBytes = 0;
		uint64_t m_indexCapacityBytes = 0;
		uint32_t m_vertexCount = 0;
		uint32_t m_indexCount = 0;
		Geometry::BoundingSphere m_boundingSphere{};
	};
}
