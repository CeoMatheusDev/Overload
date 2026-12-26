/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <OvRendering/Geometry/BoundingSphere.h>
#include <OvRendering/Graphics/VertexArray.h>

namespace OvRendering::Resources
{
	/**
	* Interface for any mesh
	*/
	class IMesh
	{
	public:
		virtual void Bind() const = 0;
		virtual void Unbind() const = 0;
		virtual uint32_t GetVertexCount() const = 0;
		virtual uint32_t GetIndexCount() const = 0;
		virtual const OvRendering::Geometry::BoundingSphere& GetBoundingSphere() const = 0;

		/**
		* Returns the vertex array used to draw this mesh (nullptr if not supported)
		*/
		virtual const OvRendering::Graphics::VertexArray* GetVertexArray() const
		{
			return nullptr;
		}
	};
}
