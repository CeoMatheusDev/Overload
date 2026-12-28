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
	* PhysicalObject with an infinite static plane shape (normal = local +Y).
	* The plane is always immovable, regardless of the requested mass: it is
	* the standard ground-plane collider. Rotating/moving its transform
	* re-orients the plane accordingly.
	*/
	class PhysicalPlane : public PhysicalObject
	{
	public:
		/**
		* PhysicalPlane constructor (Internal transform management)
		*/
		PhysicalPlane();

		/**
		* PhysicalPlane constructor (External transform management)
		* @param p_transform
		*/
		PhysicalPlane(OvMaths::FTransform& p_transform);

	private:
		void CreateCollisionShape();
		virtual void SetLocalScaling(const OvMaths::FVector3& p_scaling) override;
	};
}
