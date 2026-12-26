/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvPhysics/Tools/Conversion.h>

physx::PxTransform OvPhysics::Tools::Conversion::ToPxTransform(const OvMaths::FTransform& p_transform)
{
	/* PhysX stores the position first, then the rotation */
	return physx::PxTransform(ToPxVector3(p_transform.GetWorldPosition()), ToPxQuaternion(p_transform.GetWorldRotation()));
}

physx::PxVec3 OvPhysics::Tools::Conversion::ToPxVector3(const OvMaths::FVector3& p_vector)
{
	return physx::PxVec3(p_vector.x, p_vector.y, p_vector.z);
}

physx::PxQuat OvPhysics::Tools::Conversion::ToPxQuaternion(const OvMaths::FQuaternion& p_quaternion)
{
	return physx::PxQuat(p_quaternion.x, p_quaternion.y, p_quaternion.z, p_quaternion.w);
}

OvMaths::FTransform OvPhysics::Tools::Conversion::ToOvTransform(const physx::PxTransform& p_transform)
{
	OvMaths::FQuaternion q = ToOvQuaternion(p_transform.q);
	OvMaths::FVector3  v = ToOvVector3(p_transform.p);
	return OvMaths::FTransform(v, q);
}

OvMaths::FVector3 OvPhysics::Tools::Conversion::ToOvVector3(const physx::PxVec3& p_vector)
{
	return OvMaths::FVector3(p_vector.x, p_vector.y, p_vector.z);
}

OvMaths::FQuaternion OvPhysics::Tools::Conversion::ToOvQuaternion(const physx::PxQuat& p_quaternion)
{
	return OvMaths::FQuaternion(p_quaternion.x, p_quaternion.y, p_quaternion.z, p_quaternion.w);
}
