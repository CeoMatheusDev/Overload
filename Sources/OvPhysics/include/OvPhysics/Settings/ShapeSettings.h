/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <OvMaths/FQuaternion.h>
#include <OvMaths/FVector3.h>

namespace OvPhysics::Settings
{
	/**
	* Types of shapes that can be added to a physical object
	*/
	enum class EShapeType
	{
		BOX = 0,
		SPHERE = 1,
		CAPSULE = 2
	};

	/**
	* Data structure describing an additional shape of a physical object.
	* Adding shapes to a physical object allows compound colliders (A single body driven by
	* several shapes) instead of being limited to a single shape per object.
	*/
	struct ShapeSettings
	{
		/**
		* Type of the shape
		*/
		EShapeType type = EShapeType::BOX;

		/**
		* Local position of the shape, relative to the physical object
		*/
		OvMaths::FVector3 position = OvMaths::FVector3::Zero;

		/**
		* Local rotation of the shape, relative to the physical object
		*/
		OvMaths::FQuaternion rotation = OvMaths::FQuaternion::Identity;

		/**
		* Half extents of a box shape
		*/
		OvMaths::FVector3 size = OvMaths::FVector3{ 0.5f, 0.5f, 0.5f };

		/**
		* Radius of a sphere or of a capsule shape
		*/
		float radius = 0.5f;

		/**
		* Distance between the two sphere centers of a capsule shape
		*/
		float height = 1.0f;
	};
}
