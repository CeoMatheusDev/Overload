/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <vector>

#include "OvPhysics/Entities/PhysicalObject.h"

namespace physx { class PxConvexMesh; }

namespace OvPhysics::Entities
{
	/**
	* PhysicalObject with a convex mesh shape (The convex hull of the given points is cooked).
	* Unlike triangle meshes, convex meshes can be simulated as dynamic bodies.
	*/
	class PhysicalConvex : public PhysicalObject
	{
	public:
		/**
		* PhysicalConvex constructor (Internal transform management)
		* @param p_vertices
		*/
		PhysicalConvex(const std::vector<OvMaths::FVector3>& p_vertices);

		/**
		* PhysicalConvex constructor without geometry (External transform management).
		* The collider exists as a shape-less body until SetVertices is called.
		* @param p_transform
		*/
		explicit PhysicalConvex(OvMaths::FTransform& p_transform);

		/**
		* PhysicalConvex constructor (External transform management)
		* @param p_transform
		* @param p_vertices
		*/
		PhysicalConvex(OvMaths::FTransform& p_transform, const std::vector<OvMaths::FVector3>& p_vertices);

		/**
		* Destructor (Releases the cooked mesh)
		*/
		~PhysicalConvex();

		/**
		* Defines the points used to cook the convex hull of the collider
		* @param p_vertices
		*/
		void SetVertices(const std::vector<OvMaths::FVector3>& p_vertices);

		/**
		* Returns true if the collider has a valid cooked mesh
		*/
		bool HasMesh() const;

		/**
		* Returns the triangle list (3 vertices per triangle) of the cooked convex hull,
		* expressed in the local space of the collider
		*/
		std::vector<OvMaths::FVector3> GetHullTriangles() const;

	protected:
		virtual void CreateShape() override;
		virtual void UpdateShapeGeometry() override;

	private:
		void AttachShape();

	private:
		physx::PxConvexMesh* m_convexMesh = nullptr;
	};
}
