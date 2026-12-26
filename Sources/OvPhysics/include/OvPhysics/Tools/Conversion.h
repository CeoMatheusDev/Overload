/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <OvMaths/FTransform.h>
#include <OvMaths/FVector3.h>
#include <OvMaths/FQuaternion.h>

#include <foundation/PxTransform.h>
#include <foundation/PxVec3.h>
#include <foundation/PxQuat.h>

namespace OvPhysics::Tools
{
	/**
	* Conversion helper to convert OvMaths types to PhysX maths types (and the other way around)
	*/
	class Conversion
	{
	public:
		Conversion() = delete;

		/**
		* Convert a FTransform to PxTransform
		* @param p_transform
		*/
		static physx::PxTransform ToPxTransform(const OvMaths::FTransform& p_transform);

		/**
		* Convert a FVector3 to PxVec3
		* @param p_vector
		*/
		static physx::PxVec3 ToPxVector3(const OvMaths::FVector3& p_vector);

		/**
		* Convert a FQuaternion to PxQuat
		* @param p_quaternion
		*/
		static physx::PxQuat ToPxQuaternion(const OvMaths::FQuaternion& p_quaternion);

		/**
		* Convert a PxTransform to FTransform
		* @param p_transform
		*/
		static OvMaths::FTransform ToOvTransform(const physx::PxTransform& p_transform);

		/**
		* Convert a PxVec3 to FVector3
		* @param p_vector
		*/
		static OvMaths::FVector3 ToOvVector3(const physx::PxVec3& p_vector);

		/**
		* Convert a PxQuat to FQuaternion
		* @param p_quaternion
		*/
		static OvMaths::FQuaternion ToOvQuaternion(const physx::PxQuat& p_quaternion);
	};
}
