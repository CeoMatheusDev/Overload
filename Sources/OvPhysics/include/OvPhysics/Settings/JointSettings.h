/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <OvMaths/FVector3.h>

namespace OvPhysics::Settings
{
	/**
	* Types of joints supported by OvPhysics
	*/
	enum class EJointType
	{
		FIXED = 0,
		DISTANCE = 1,
		REVOLUTE = 2,
		PRISMATIC = 3,
		SPHERICAL = 4
	};

	/**
	* Data structure used to create a joint between two physical objects
	*/
	struct JointSettings
	{
		/**
		* Type of the joint
		*/
		EJointType type = EJointType::DISTANCE;

		/**
		* Anchor of the joint, in the local space of the first object
		*/
		OvMaths::FVector3 localAnchor = OvMaths::FVector3::Zero;

		/**
		* Anchor of the joint, in the local space of the second object
		*/
		OvMaths::FVector3 connectedLocalAnchor = OvMaths::FVector3::Zero;

		/**
		* Axis of the joint (Revolute and prismatic joints), in the local space of the first object
		*/
		OvMaths::FVector3 axis = OvMaths::FVector3{ 0.0f, 1.0f, 0.0f };

		/**
		* Lower limit of the joint (Distance or angle in degrees, depending on the joint type)
		*/
		float minLimit = 0.0f;

		/**
		* Upper limit of the joint (Distance or angle in degrees, depending on the joint type)
		*/
		float maxLimit = 1.0f;

		/**
		* Defines whether the limits of the joint are applied
		*/
		bool limitEnabled = false;

		/**
		* Defines whether the two jointed objects can collide with each other
		*/
		bool collisionsEnabled = false;
	};
}
