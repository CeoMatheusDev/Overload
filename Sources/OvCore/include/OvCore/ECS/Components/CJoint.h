/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <memory>

#include <OvMaths/FVector3.h>

#include <OvPhysics/Settings/JointSettings.h>

#include "OvCore/ECS/Components/AComponent.h"

namespace OvPhysics::Entities { class Joint; class PhysicalObject; }

namespace OvCore::ECS { class Actor; }

namespace OvCore::ECS::Components
{
	/**
	* Joint between the physical object of the owner and the physical object of another actor.
	* The other actor is referenced by its GUID, so the joint survives a scene serialization and
	* can be resolved lazily (And recreated when one of the two bodies is recreated).
	* The supported types and their limits are defined by OvPhysics::Settings::JointSettings.
	*/
	class CJoint : public AComponent
	{
	public:
		/**
		* Constructor
		* @param p_owner
		*/
		CJoint(ECS::Actor& p_owner);

		/**
		* Destructor
		*/
		~CJoint();

		/**
		* Returns the name of the component
		*/
		virtual std::string GetName() override;

		/**
		* Returns the type name of the component
		*/
		virtual std::string GetTypeName() override;

		/**
		* Returns the type of the joint
		*/
		OvPhysics::Settings::EJointType GetType() const;

		/**
		* Defines the type of the joint (The joint is recreated)
		* @param p_type
		*/
		void SetType(OvPhysics::Settings::EJointType p_type);

		/**
		* Returns the GUID of the actor linked to the owner
		*/
		std::uint64_t GetConnectedActorGUID() const;

		/**
		* Defines the actor linked to the owner (The joint is recreated)
		* @param p_guid
		*/
		void SetConnectedActorGUID(std::uint64_t p_guid);

		/**
		* Returns the actor linked to the owner (nullptr if it does not exist anymore)
		*/
		ECS::Actor* GetConnectedActor() const;

		/**
		* Returns true if both ends of the joint have a physical object
		*/
		bool IsConnected() const;

		/* Anchors and axis */
		OvMaths::FVector3 GetLocalAnchor() const;
		OvMaths::FVector3 GetConnectedLocalAnchor() const;
		OvMaths::FVector3 GetAxis() const;

		void SetLocalAnchor(const OvMaths::FVector3& p_anchor);
		void SetConnectedLocalAnchor(const OvMaths::FVector3& p_anchor);
		void SetAxis(const OvMaths::FVector3& p_axis);

		/* Limits */
		float GetMinLimit() const;
		float GetMaxLimit() const;
		bool IsLimitEnabled() const;
		bool AreCollisionsEnabled() const;

		void SetMinLimit(float p_limit);
		void SetMaxLimit(float p_limit);
		void SetLimitEnabled(bool p_enabled);
		void SetCollisionsEnabled(bool p_enabled);

		/**
		* Returns the world position of the anchor on the owner
		*/
		OvMaths::FVector3 GetWorldAnchor() const;

		/**
		* Returns the world position of the anchor on the connected actor
		*/
		OvMaths::FVector3 GetConnectedWorldAnchor() const;

		/**
		* Called every physics frame (Creates the joint when both ends are available)
		* @param p_deltaTime
		*/
		virtual void OnFixedUpdate(float p_deltaTime) override;

		/**
		* Serialize the component
		* @param p_doc
		* @param p_node
		*/
		virtual void OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;

		/**
		* Deserialize the component
		* @param p_doc
		* @param p_node
		*/
		virtual void OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;

		/**
		* Defines how the component should be drawn in the inspector
		* @param p_root
		*/
		virtual void OnInspector(OvUI::Internal::WidgetContainer& p_root) override;

	private:
		OvPhysics::Settings::JointSettings BuildSettings() const;
		OvPhysics::Entities::PhysicalObject* GetOwnerPhysicalObject() const;
		OvPhysics::Entities::PhysicalObject* GetConnectedPhysicalObject() const;
		void UpdateJoint();
		void RebuildJoint();
		void DrawActorSelection(OvUI::Internal::WidgetContainer& p_root);

	private:
		std::unique_ptr<OvPhysics::Entities::Joint> m_joint;
		OvPhysics::Entities::PhysicalObject* m_jointObjects[2] = { nullptr, nullptr };

		std::uint64_t m_connectedActorGUID = 0;

		OvPhysics::Settings::EJointType m_type = OvPhysics::Settings::EJointType::DISTANCE;
		OvMaths::FVector3 m_localAnchor = OvMaths::FVector3::Zero;
		OvMaths::FVector3 m_connectedLocalAnchor = OvMaths::FVector3::Zero;
		OvMaths::FVector3 m_axis = OvMaths::FVector3{ 0.0f, 1.0f, 0.0f };
		float m_minLimit = 0.0f;
		float m_maxLimit = 1.0f;
		bool m_limitEnabled = false;
		bool m_collisionsEnabled = false;
	};

	template<>
	struct ComponentTraits<OvCore::ECS::Components::CJoint>
	{
		static constexpr std::string_view Name = "class OvCore::ECS::Components::CJoint";
	};
}
