/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <OvPhysics/Settings/JointSettings.h>

namespace physx
{
	class PxJoint;
}

namespace OvPhysics::Entities
{
	class PhysicalObject;

	/**
	* Joint between two physical objects (Fixed, distance, revolute, prismatic or spherical).
	* The joint is created as soon as both physical objects have a body, and is automatically
	* invalidated (And recreated) when one of the bodies is recreated or destroyed.
	*/
	class Joint
	{
	public:
		/**
		* Constructor (The joint is created immediately if both objects have a body)
		* @param p_object
		* @param p_connectedObject
		* @param p_settings
		*/
		Joint(PhysicalObject& p_object, PhysicalObject& p_connectedObject, const Settings::JointSettings& p_settings);

		/**
		* Destructor (Releases the PhysX joint)
		*/
		~Joint();

		Joint(const Joint&) = delete;
		Joint& operator=(const Joint&) = delete;

		/**
		* Creates the joint if both objects have a body, and if it is not created yet
		* Returns true if the joint exists after the call
		*/
		bool Update();

		/**
		* Destroys the joint (It is recreated by the next Update call)
		*/
		void Invalidate();

		/**
		* Called by a physical object when it is destroyed, so that the joint does not keep a
		* dangling reference to it (Internal)
		* @param p_object
		*/
		void OnObjectDestroyed(PhysicalObject& p_object);

		/**
		* Returns true if the PhysX joint exists
		*/
		bool IsValid() const;

		/**
		* Returns the first object of the joint
		*/
		PhysicalObject& GetObject() const;

		/**
		* Returns the second object of the joint
		*/
		PhysicalObject& GetConnectedObject() const;

		/**
		* Returns the settings of the joint
		*/
		const Settings::JointSettings& GetSettings() const;

		/**
		* Defines the settings of the joint (Recreates the joint)
		* @param p_settings
		*/
		void SetSettings(const Settings::JointSettings& p_settings);

		/**
		* Defines the limits of the joint (Recreates the joint)
		* @param p_minLimit
		* @param p_maxLimit
		*/
		void SetLimits(float p_minLimit, float p_maxLimit);

		/**
		* Defines whether the limits of the joint are applied
		* @param p_enabled
		*/
		void SetLimitEnabled(bool p_enabled);

		/**
		* Defines whether the two jointed objects can collide with each other
		* @param p_enabled
		*/
		void SetCollisionsEnabled(bool p_enabled);

		/**
		* Returns the world position of the anchor on the first object
		*/
		OvMaths::FVector3 GetWorldAnchor() const;

		/**
		* Returns the world position of the anchor on the second object
		*/
		OvMaths::FVector3 GetConnectedWorldAnchor() const;

	private:
		bool Create();
		void Release();

	private:
		PhysicalObject* m_object;
		PhysicalObject* m_connectedObject;
		Settings::JointSettings m_settings;
		physx::PxJoint* m_joint = nullptr;
	};
}
