/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <OvMaths/FVector3.h>

namespace OvPhysics::Entities
{
	/**
	* Information about a contact between two physical objects.
	* Every value is expressed in world space, and is relative to the object receiving the contact.
	*/
	struct ContactInfo
	{
		/**
		* World position of the contact point
		*/
		OvMaths::FVector3 position = OvMaths::FVector3::Zero;

		/**
		* World contact normal, pointing from the other object toward the object receiving this contact
		*/
		OvMaths::FVector3 normal = OvMaths::FVector3{ 0.0f, 1.0f, 0.0f };

		/**
		* World contact impulse applied on the object receiving this contact
		*/
		OvMaths::FVector3 impulse = OvMaths::FVector3::Zero;

		/**
		* Separation of the shapes at the contact point (A negative value denotes a penetration)
		*/
		float separation = 0.0f;
	};
}
