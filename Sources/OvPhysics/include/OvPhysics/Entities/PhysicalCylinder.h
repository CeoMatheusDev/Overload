/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include "OvPhysics/Entities/PhysicalObject.h"

namespace OvPhysics::Entities
{
	/**
	* PhysicalObject with a cylinder shape (axis along Y)
	*/
	class PhysicalCylinder : public PhysicalObject
	{
	public:
		/**
		* PhysicalCylinder constructor (Internal transform management)
		* @param p_radius
		* @param p_height Total height of the cylinder along Y
		*/
		PhysicalCylinder(float p_radius = 0.5f, float p_height = 1.f);

		/**
		* PhysicalCylinder constructor (External transform management)
		* @param p_transform
		* @param p_radius
		* @param p_height Total height of the cylinder along Y
		*/
		PhysicalCylinder(OvMaths::FTransform& p_transform, float p_radius = 0.5f, float p_height = 1.f);

		/**
		* Defines a new radius for the cylinder
		* @param p_radius
		*/
		void SetRadius(float p_radius);

		/**
		* Defines a new height for the cylinder
		* @param p_height Total height of the cylinder along Y
		*/
		void SetHeight(float p_height);

		/**
		* Returns the actual radius of the cylinder
		*/
		float GetRadius() const;

		/**
		* Returns the actual height of the cylinder
		*/
		float GetHeight() const;

	private:
		void CreateCollisionShape(float p_radius, float p_height);
		void RecreateCollisionShape(float p_radius, float p_height);
		virtual void SetLocalScaling(const OvMaths::FVector3& p_scaling) override;

	private:
		float m_radius;
		float m_height;
	};
}
